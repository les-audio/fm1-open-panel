/* SPDX-License-Identifier: MIT OR MPL-2.0
 * Copyright (c) 2026 Bitbazooka LLC
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
 * persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
 * and this permission notice shall be included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 * (Or, at your option, the Mozilla Public License 2.0, https://mozilla.org/MPL/2.0/.)
 *
 * Open Panel for the FM-1, protocol 2: the scan side (module v5). The protocol is an open spec (Open Panel's SPEC.md)
 * that any app may read or implement. Include BEFORE fm1_input.h: this file fills the HAL's two input
 * hooks (FM1_INPUT_EDGE, FM1_INPUT_STEP). Without it those hooks are empty and the HAL compiles exactly as before.
 *
 * While a computer is listening (panelmsg_on, set by panelmsg.c when a HELLO arrives) the scan ISR queues, in the order
 * the scan reported them and each with the count of the FM-1's 24 MHz crystal timer (TIMER4) when it did, every
 * debounced press and release of a button (ids 0..13) or key (14..40) and every encoder's detents in one scan (encoders
 * 0..6). A stamp is the scan that reported a debounced change, not the moment of the physical press: how many scans
 * after the contact that is depends on the HAL's debounce, which the module doesn't see. panelmsg.c turns those counts
 * into the FM-1's own audio frames. Nobody listening: one byte read per edge or detent (hook mode), nothing else.
 * What the module keeps, in RAM only: the queue, and its session's state (number, clock, sequence count, each
 * encoder's running total, the held snapshot, the last frame it built). A sent or lost entry isn't cleared: its bytes
 * stay in the queue until a later entry is written over them. After a stop all of it stays as it was, unused, until a
 * HELLO starts a new session, or the FM-1 is switched off. It writes no flash and keeps no log.
 * Requirements (an integration must keep them): the hooks run in ONE interrupt on the same core as the main loop that
 * calls panelmsg_poll(), and that main loop's fm1__lock() masks that interrupt.
 * Tick mode, for a HAL kept exactly as its maker wrote it: #define PANELMSG_TICK before this file, and the scan ISR calls
 * panelmsg_tick() (panelmsg.c) where it called fm1_input_tick(). Then this file fills no hook, may come before or after
 * fm1_input.h, and the same requirements hold for that ISR. Nobody listening, tick mode reads panelmsg_on twice a tick
 * (before and after the HAL's tick: two byte reads, two branches). A scan ISR that must not call out of its own section (one
 * that runs from RAM) defines PANELMSG_TICK_ATTR BEFORE this file, for example as __attribute__((always_inline)) inline:
 * the scan side below (panelmsg_isr_edge, panelmsg_isr_step and the two they call) and the code in panelmsg.c that runs
 * only while an app listens then take the same attribute, so none of it is a call out of the ISR. (panelmsg.c refuses
 * a PANELMSG_TICK_ATTR defined after this file. In hook mode, the same holds for a HAL's ISR that runs from RAM.)
 * The clock: PANELMSG_NOW(), the HAL's fm1_ticks() (TIMER4, fm1_time.h) unless defined first, read where the HAL calls a
 * hook (tick mode: once a tick), and only while someone listens. */
#pragma once
#include <stdint.h>
#if defined(FM1_INPUT_EDGE) && !defined(PANELMSG_TICK)
#error "panelmsg.h goes BEFORE fm1_input.h (the HAL's empty hook defaults are already defined here, so the module would hear nothing). A HAL kept as its maker wrote it: #define PANELMSG_TICK first (tick mode)."
#endif
#define PANELMSG_ON 1                           /* panelmsg.c builds its half only with this one */

#ifndef PANELMSG_RING
#define PANELMSG_RING 64u                       /* entries between two sends: a power of two (6 bytes each) */
#endif
#define PANELMSG_NENC 7u
#define PANELMSG_K_PRESS 1u
#define PANELMSG_K_RELEASE 2u
#define PANELMSG_K_TURN 3u
#define PANELMSG_ENC_ID 48u                          /* a turn's id: 48 + encoder */

/* The module's variables live in two structures (this file's and panelmsg.c's), each marked PANELMSG_VAR. `used` keeps
 * them out of the compiler's merging of a unit's statics into shared blocks, so the firmware's own variables keep the
 * places they have without the module; one structure each keeps the module's own code as short as a merged block would.
 * The usual names (panelmsg_on and the rest) stand for those structures' fields. */
#ifndef PANELMSG_VAR
#define PANELMSG_VAR __attribute__((used))
#endif
#ifdef PANELMSG_TICK_ATTR                       /* the scan ISR runs from RAM: the scan side takes its attribute (above) */
#define PANELMSG__ISR PANELMSG_TICK_ATTR
#define PANELMSG__ISR_ATTR 1
#else
#define PANELMSG__ISR inline
#endif
PANELMSG_VAR static struct {                    /* (on first: the one byte every scan reads, at offset 0, which a byte
                                                 * load reaches without an extra instruction; past the ring it wouldn't) */
    volatile uint8_t on;                        /* a computer said HELLO within the last PANELMSG_ALIVE_MS */
    volatile uint16_t lost;                     /* entries the module couldn't send: always reported, never hidden */
    volatile uint32_t ev_w, ev_r;               /* producer: the scan ISR; consumer: the main loop, under fm1__lock */
    volatile uint32_t ev_seal;                  /* entries before this one are sealed (a HELD snapshot follows them) */
    volatile uint16_t kt[PANELMSG_NENC];        /* each encoder's detents this session, every one the scan reported
                                                 * (sent or not), wrapping: HELD carries them */
    volatile uint32_t et[PANELMSG_RING];        /* one entry's time: PANELMSG_NOW() when the scan saw it */
    volatile uint16_t ev[PANELMSG_RING];        /* and what it was: id (7 bits) | value (7) << 7 | kind (2) << 14; a
                                                 * turn's value is 64 + detents (1..127). Written once, never changed */
} panelmsg__isr;
#define panelmsg_on (panelmsg__isr.on)
#define panelmsg_ev (panelmsg__isr.ev)
#define panelmsg_et (panelmsg__isr.et)
#define panelmsg_ev_w (panelmsg__isr.ev_w)
#define panelmsg_ev_r (panelmsg__isr.ev_r)
#define panelmsg_ev_seal (panelmsg__isr.ev_seal)
#define panelmsg_lost (panelmsg__isr.lost)
#define panelmsg_kt (panelmsg__isr.kt)
_Static_assert(PANELMSG_RING >= 16u && (PANELMSG_RING & (PANELMSG_RING - 1u)) == 0u, "PANELMSG_RING: a power of two, at least 16");

static PANELMSG__ISR void panelmsg__lose(uint32_t k)    /* k more entries lost: counted, held at 16383 ("at least") */
{
    uint32_t l = panelmsg_lost + k;
    panelmsg_lost = (uint16_t)(l < 0x3FFFu ? l : 0x3FFFu);
}
static PANELMSG__ISR void panelmsg__put(uint32_t v, uint32_t tk)
{
    if (panelmsg_ev_w - panelmsg_ev_r < PANELMSG_RING) {
        panelmsg_et[panelmsg_ev_w % PANELMSG_RING] = tk;
        panelmsg_ev[panelmsg_ev_w % PANELMSG_RING] = (uint16_t)v;
        panelmsg_ev_w++;
    } else {
        panelmsg__lose(1u);
    }
}
/* tk: PANELMSG_NOW() when the scan reported it */
static PANELMSG__ISR void panelmsg_isr_edge(uint32_t id, uint32_t down, uint32_t tk)
{
    if (panelmsg_on)
        panelmsg__put((id & 0x7Fu) | (down ? PANELMSG_K_PRESS : PANELMSG_K_RELEASE) << 14, tk);
}
/* n: the detents one scan reported on encoder e (the HALs report 1 or 2 a scan; fm1-base's glue, what the main loop
 * read since its last pass), one entry with that time; over 63 at once, entries of 63, the same time. Detents of another
 * scan are another entry, with their own time. The encoder's running total counts all n first, whatever happens to
 * the entries. Once the queue is full no more entries are made: the rest of n is counted in lost as the entries it
 * would have made, without a loop over them, so the time this takes doesn't grow with n (at most one entry per free
 * place in the queue, PANELMSG_RING, then one count) */
static PANELMSG__ISR void panelmsg_isr_step(uint32_t e, int32_t n, uint32_t tk)
{
    if (!panelmsg_on || e >= PANELMSG_NENC)
        return;
    panelmsg_kt[e] = (uint16_t)(panelmsg_kt[e] + (uint32_t)n);
    while (n) {
        int32_t d = n > 63 ? 63 : n < -63 ? -63 : n;
        if (panelmsg_ev_w - panelmsg_ev_r >= PANELMSG_RING) {   /* full: n's entries, (|n| + 62) / 63, are lost */
            panelmsg__lose(((n < 0 ? 0u - (uint32_t)n : (uint32_t)n) + 62u) / 63u);
            return;
        }
        panelmsg__put((PANELMSG_ENC_ID + e) | (uint32_t)(64 + d) << 7 | PANELMSG_K_TURN << 14, tk);
        n -= d;
    }
}

#ifndef PANELMSG_NOW
#define PANELMSG_NOW() fm1_ticks()              /* TIMER4: 24 counts a microsecond, from the crystal the audio runs on */
#endif
#ifndef PANELMSG_TICK
#define FM1_INPUT_EDGE(id, down) (panelmsg_on ? panelmsg_isr_edge((id), (down), PANELMSG_NOW()) : (void)0)
#define FM1_INPUT_STEP(e, n) (panelmsg_on ? panelmsg_isr_step((e), (n), PANELMSG_NOW()) : (void)0)
#define FM1_INPUT_HOOKED 1                      /* a HAL that must test for a change first does so only if hooked */
#endif

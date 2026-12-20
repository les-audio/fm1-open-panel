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
 * Open Panel for the FM-1, protocol 2: the main-loop side (module v6: module v5, and QUIET for a firmware that has the
 * hook, below). The protocol is an open spec (Open Panel's
 * SPEC.md) that any app may read or implement. Include once, after usb.c and ota.c (it uses their SysEx plumbing:
 * ota_frame_get / ota_frame_done / ota_wire_send and the SysEx out ring), and call panelmsg_poll() from the main loop
 * just BEFORE ota_service(): the updater drops every SysEx message it doesn't know, HELLO included. Never from the USB
 * rescue, never inside the update session. And call panelmsg_update() where the main loop enters the update session,
 * before it clears the request:
 *     if (usb.ota_req) {
 *         panelmsg_update();                   (the module stops here, before the request is cleared)
 *         usb.ota_req = 0;
 * (With the module switched off, panelmsg_update() is empty: the line stays.)
 * Without that line the poll still stops when it sees the request (usb.ota_req), but a request that comes after the
 * poll and is cleared by the main loop in the same pass gets past it: the session runs with the module still marked
 * listening. Nothing is sent while the session runs (the poll isn't called); at most one frame of this protocol, sent
 * before the request, may still be in the SysEx out ring. If the session gives up and returns within PANELMSG_ALIVE_MS
 * of the last HELLO, the module goes on from where it was (the events played meanwhile, each with its own time, and a
 * HELD if the queue overflowed); later than that it has stopped, and only a new HELLO starts it again.
 * Before the include, the firmware names itself (required, no fallback):
 *   #define PANELMSG_FW_NAME     its own name macro, or "Its Name"   (up to 23 ASCII characters are sent)
 *   #define PANELMSG_FW_VERSION  its own version macro, the one its release build sets   (up to 15)
 * and may set PANELMSG_ALLOWED() to its own switch (a menu setting): 0 = never listen, answer HELLO with "switched off".
 * That switch is a run-time one: the module is still built in (its code and RAM, and the scan's one-byte checks), it
 * answers HELLO, and nothing else happens. Building a firmware without the module (its build switch leaves panelmsg.h
 * out, so panelmsg.c is the empty half below) is what gives the firmware's own bytes.
 * QUIET (module v6). A firmware that can quiet its own output (its speaker and headphones) after its USB audio tap
 * defines, before the include, PANELMSG_QUIET(ms). The module calls it from the main loop only (panelmsg_poll, and
 * panelmsg_stop through a BYE or panelmsg_update): with PANELMSG_QUIET_MAX_MS (4500) at every QUIET 1 it reads in a
 * session, in the pass that reads it, and with 0 at every stop of the session, at QUIET 0, and when the lease lapses
 * (PANELMSG_QUIET_MS after the pass that read the last QUIET 1). ms > 0: quiet now, for at most ms milliseconds from
 * this call unless it is called again. The firmware ends quiet on its own once they have passed, where its audio is
 * rendered (an interrupt), whatever its main loop is doing (a menu or a flash write that holds it), and never quiets
 * again without a new call: so quiet never outlasts the last QUIET 1 the module read by more than 4.5 s. The hook
 * must return at once: the firmware ramps its own output to 0 and back (no click) where its audio is rendered,
 * after the USB audio tap, so the USB audio is the same sample for sample. Only with it does IDENTITY carry flag 4
 * (this firmware takes QUIET) and is QUIET acted on. Without it, the module builds exactly as module v5 does: the same
 * code, no flag 4, and QUIET taken and ignored as any command it doesn't know. Quiet lives in RAM only, is never
 * saved, and every start of the firmware is not quiet; the module tells the hook 0 at every stop, quiet or not.
 * A firmware with another sender that writes one SysEx message in parts across main-loop passes (its F0 out, the ring
 * empties, more follows, then its F7) defines PANELMSG_WIRE_BUSY() as 1 while such a message is open: the module then
 * sends nothing, so none of its frames lands inside that message. An empty ring alone doesn't show that a message has
 * ended. (Default 0: every other sender writes each message whole. It applies with PANELMSG_WIRE_SUPPLIED too.) The
 * session goes on while it is 1. Not PANELMSG_USB_UP() for this: that one must mean only that the USB is up, and at 0
 * the module ends the session (an app would have to HELLO again after every such message). While it is 1 the module
 * also leaves an open message alone (below: it never ends a message in parts).
 * A message another sender gave up on (usb.c's ota_wire_send gives up after 200 or 500 ms when the computer stops
 * reading, with its F0 and part of the message sent and its F7 not) stays open on the wire. Before it sends into the
 * empty ring, the module looks at the last packet written to it: a SysEx start or continuation (CIN 4) means a message
 * is open, and the module ends it with an F7 alone (CIN 5), then sends its own frame at a later pass. A usb.c that ends
 * its own cut message at its next send (Dinghy's sx_open) does it at the module's call, so the F7 is never sent twice.
 * Only a message the module can take as open on this USB connection is ended: a bus reset empties the ring and leaves
 * its packets in place, and the USB set down (SET_CONFIGURATION 0) stops the ring going out, so a last packet that
 * went out (left the ring), or was emptied, before either is an old connection's, and the module neither ends it nor
 * makes that call (panelmsg__conn, below, says how it tells them apart, and the cases known where it can't, where it
 * ends the message). The look, the end and the module's frame each run in one step under the module's lock
 * (panelmsg_send), so a bus reset never puts part of one on the next connection, where the integration holds what
 * the wiring needs (the lock masks usb.c's interrupt, and nothing in the step unmasks it).
 * PANELMSG_WIRE_OPEN() is the look at the last packet (1 = a message is open); a firmware may define it.
 * Only a firmware whose I2S doesn't run on the FM-1's stock clock (the ALNK's 192 MHz / 17, 256 clocks a frame) sets
 *   #define PANELMSG_FRAME_TICKS unit, den   one audio frame in ticks of the 24 MHz crystal, as a fraction (the stock
 *                       clock: 544, 1; the ALNK's other source, 160 MHz / 13: 2496, 5)
 *
 * Wire format: SysEx F0 <id1 id2 id3> 50 4D <cmd> <args> F7. The ID is a registered three-byte MIDI manufacturer ID.
 *   computer -> FM-1 (cmd 1..15)
 *     HELLO 1 <proto>   listen for PANELMSG_ALIVE_MS (send again every ~2 s); proto = the newest the computer speaks.
 *                       It listens to a HELLO of protocol 2 or newer; to protocol 1 (module v4's, before the times) it
 *                       answers IDENTITY with flags bit 1 and doesn't listen. A HELLO without a protocol, or 0, is ignored
 *     BYE   2           stop now
 *     QUIET 3 <on>      (module v6, only with PANELMSG_QUIET, above) on 1: the firmware's own output quiet, the USB
 *                       audio as ever; on 0: back now. Acted on only while listening (in a session), and only with
 *                       <on> 0 or 1: otherwise taken and ignored. A lease: quiet ends at the first pass more than
 *                       PANELMSG_QUIET_MS (4 s) after the pass that read the last QUIET 1 (an app sends it every second
 *                       while it plays the FM-1's sound through the computer, never 3 s apart), and at once when the
 *                       session stops (BYE, a lost or new USB connection, an update, the switch, a map taught, no HELLO
 *                       for 5 s). A second app's HELLO keeps the session, not the quiet. Never more than
 *                       PANELMSG_QUIET_MAX_MS (4.5 s) after the last QUIET 1 read, even while the main loop is held:
 *                       the firmware's own ceiling (above).
 *   The session is the device's, one at a time, not an app's: any app's HELLO starts it or keeps it going, a second
 *   app's HELLO joins the running one (its IDENTITY names that session; no HELD of seq 0 is sent for it), and any app's
 *   BYE ends it for every app. A HELLO more than PANELMSG_ALIVE_MS after the last one, on a new USB connection, after
 *   a stop (BYE, an update, the firmware's switch), or after the firmware's panel map was taught (HARDWARE CALIBRATION,
 *   below), starts a new session.
 *   session: every session has a number, 1..16383 (two bytes), carried in every IDENTITY, HELD and EVENTS of it: the
 *     next session's number is this one's + 1 (16383 is followed by 1), so it never equals the session before it while
 *     the FM-1 stays powered, and repeats only after 16383 sessions; the first after power-on takes its number from
 *     TIMER4 at its HELLO (a power-on, or a reset, is always a new USB connection too), so a session after a reboot
 *     the reader didn't see can have the same number as the one before it (no chance of that is promised: TIMER4 at
 *     a HELLO is not a random number). IDENTITY carries 0 when no session is
 *     running. A reader's state belongs to one MIDI input connection and the session running on it: it starts over
 *     when its port is closed, lost or opened again, and at a frame with another number (seq from 0, knob totals from
 *     0, held state unknown until a HELD), even when that session's first frames were lost on the way; seq at 0 is
 *     never a sign of one (it wraps)
 *   FM-1 -> computer (cmd 16..31; the FM-1 never acts on these, so its own output looped back to it does nothing)
 *     EVENTS   19 <session2> <seq2> <t5> then 1 to PANELMSG_PER_FRAME (8) x (<kind> <id> <value> <age3>), in the order
 *                 the scan reported them: kind 1 press, 2 release (id 0..13 button, 14..40 key; value 0); kind 3 turn
 *                 (id 48 + encoder 0..6; value 64 + the detents one scan reported, 1..127). It was reported at t - age
 *     HELD     17 <session2> <seq2> <t5> <lost2> <buttons2> <keys4> <knob2> x 7   what was held at t, and each encoder's
 *                 running total; first in every listening session, and after anything was dropped (then lost > 0).
 *                 Besides, one is scheduled every PANELMSG_BEAT_MS (500 ms) after the last, with nothing pressed too
 *                 (the clock's anchor): scheduled, not delivered, in that time. It goes out once the events before it
 *                 have, into an empty ring, so a computer that doesn't read, or a busy ring, delays it. One snapshot
 *                 at a time: while one waits to go out none is taken, so the HELDs come further apart
 *     IDENTITY 18 <proto=2> <flags> <session2> <unit2> <den> <name> 0 <version> 0 <platform> 0   the answer to the HELLO
 *                 that starts a session, and after that to at most one HELLO a second (HELLOs closer together share one
 *                 answer). Owed, not certain: it goes out when the wire is free, and a stop before then drops it, so a
 *                 reader copes without one. No seq and no time: it isn't counted in seq. flags, for the latest HELLO: 1 = it is
 *                 listening and will send EVENTS / HELD; 2 = that HELLO asked for an older protocol than this one, and
 *                 changed nothing (ask again with this one); 0 = this firmware has the protocol switched off; 4, only
 *                 with 1 and only in a firmware built with PANELMSG_QUIET = it takes QUIET (so 5, listening and able).
 *                 session: the running session's number, 0 = none. unit / den: the time unit, in ticks of the FM-1's
 *                 24 MHz crystal (below)
 *     (16 was protocol 1's EVENTS, without times. Protocol 2 never sends it.)
 *   Numbers are 7 bits a byte, low first: two bytes 0..16383, three 0..2097151; a time is five bytes, all 32 bits.
 *   The time unit: one of the FM-1's audio frames (one sample of each channel, the I2S's frame; "frame" alone, in this
 *     file, is a SysEx message), which is unit / den
 *     ticks of its 24 MHz crystal: 544 / 1 on an FM-1 as it comes, whose audio runs at 24,000,000 / 544 = 44,117.647
 *     frames a second (not 44,100). The chain, from the clock setup every FM-1 firmware shares: the I2S's master clock
 *     is the audio PLL's 192 MHz divided by 17, a frame is 256 of those, and that PLL makes its 192 MHz as 8 times the
 *     crystal; the timer the module counts (TIMER4) runs on the same crystal. So the count follows the audio exactly,
 *     at a fixed offset of under one frame (frame 0 is the session's start, not a frame of the I2S), and the computer's
 *     own clock drifts against both: the HELDs at least once a second are there to follow that drift. A firmware that
 *     runs its I2S from another clock says so with PANELMSG_FRAME_TICKS (unit, den), below.
 *   The clock: audio frames since the HELLO that started this session, 32 bits (back to 0 after 2^32, 27 hours at 44,117.6 a
 *     second: compare two times by their difference, mod 2^32). Continuous through the session; a new session starts it
 *     at 0 again.
 *   A stamp is the scan that reported the change: the panel is scanned at 10 kHz, and an event's time is the audio
 *     frame in which the scan that reported a debounced change ran (the HAL's hook, or the tick in tick mode), exact to
 *     that scan (100 us, about 4.4 audio frames). It is not the moment of the physical press or release: the HAL reports
 *     a change only once its debounce has settled, some scans after the contact, and the module doesn't see how many.
 *     (In an fm1-base app a press's time is the 1 kHz app tick that saw the scan's state change, within 1 ms (about 44
 *     audio frames) of that scan; a turn's is the main-loop pass that read it.)
 *   t, in EVENTS: when the frame was built, its events taken from the queue: nothing in it was reported after t, and
 *     everything reported after t comes in a later frame.
 *   age: how many audio frames before t the event was reported (0..PANELMSG_AGE_MAX, 47.5 s at 44,117.6; less at
 *     some other clocks). An event that has waited longer than that in the queue (checked every listening pass, and
 *     as its frame is built) is dropped and counted in lost, however much else went out meanwhile. Events go out in the order reported.
 *   t, in HELD: when its snapshot was taken: every event before HELD in the stream was reported at or before t, every
 *     event after it at or after t. So the times of the stream's events and HELDs never go back; an EVENTS frame's
 *     own t may be later than the HELD after it (that HELD's snapshot was taken before the frame was built).
 *   seq: frames sent this session (HELD and EVENTS share it; IDENTITY has none), 14 bits, wrapping (0 again after
 *     16383), so a frame lost on the wire shows as a gap (mod 16384; a lost last frame shows when the next one comes).
 *   lost: entries this module itself couldn't send, since the snapshot before this HELD's: its queue was full, the USB
 *     refused their frame, or they were too old to say when. A loss while a HELD waits to go out is in the HELD
 *     after it. A turn's entry counts once, however many detents it held. 16383 means at least that many. It
 *     doesn't count what is lost after the USB took a frame (in the computer's driver or the app): a reader sees that
 *     as a gap in seq.
 *   knob: encoder 0's total first (id 48), then 1..6 (ids 49..54): the net detents (clockwise less anticlockwise) of
 *     every turn the scan reported on it this session up to t, sent or lost, mod 16384 (14 bits, two's complement: 0 at
 *     the session's start). Every turn event before this HELD in the stream is in it, none after. So the total less
 *     the turns a reader has received (mod 16384, read as -8192..8191) is the net detents it lost, mod 16384: it puts
 *     its copy's count right without guessing, at each HELD it reads. (Only a net loss of 8192 detents or more on one
 *     encoder between two HELDs it reads is ambiguous: one knob spun at 100 detents a second for over 80 s, all lost.)
 *     A reader that joins late gets the totals mod 16384 from its first HELD, and no more: 20000 net detents before
 *     it arrive as 3616.
 *     A total counts net detents. It is not a record of the motion (the turns' order, speed and times are only in the
 *     EVENTS), not a press, and never a parameter's value, and a reader must not take it, or the detents it puts right,
 *     as one: a firmware may stop a parameter at its limit, or move it further for a fast turn (acceleration), so
 *     where a parameter ends after lost turns depends on their order and speed, which no message carries. A total
 *     repairs the count of detents, mod 16384; it does not repair a clamped or accelerated parameter.
 * Rules: sends nothing until a HELLO; never waits and never competes: a frame goes out only into an EMPTY SysEx out
 * ring (never while PANELMSG_WIRE_BUSY(), and never into a message left open: it ends that one first, a pass before),
 * so every other sender finds all of the ring free but one frame (not
 * always enough for a sender that gives up when its message doesn't fit: see PANELMSG_RESERVE); yields a pass whenever
 * another frame is waiting, after it has checked whether it must stop; stops at a new USB connection, at the update's
 * entry, the moment an update is asked for, when the computer goes quiet, and when the firmware's panel map changes
 * (each checked once a main-loop pass, and a change acted on at the next pass; a new USB connection between a pass's
 * check and its send is checked for again at the send, under the lock: that pass sends nothing, and the session stops
 * at the next one); acts on a HELLO only when the low byte of usb.c's count of new connections, read as the HELLO is
 * taken, is the one read just before the last look that found the receive slot empty (panelmsg_frame, below: a HELLO
 * that waited there across a bus reset is dropped; one is answered across SET_CONFIGURATION 0 and 1 with no reset, and
 * after an exact nonzero multiple of 256 new connections in between: Open Panel's SPEC.md); never writes flash.
 * After a stop it keeps its RAM as it was, unused, until a HELLO starts a new session.
 * A platform with its own SysEx plumbing (an fm1-base app: openpanel/op.c) defines, before this file:
 *   PANELMSG_WIRE_SUPPLIED   it supplies panelmsg_wire_idle() (1 = the USB is up and its SysEx out is empty) and
 *                       panelmsg_wire_send(p, n) (one whole F0..F7 frame, only if idle; 0 = sent): the module reads no ring.
 *                       A message another sender left open is then the platform's: its panelmsg_wire_idle() reads 0
 *                       until it is ended, or it defines PANELMSG_WIRE_OPEN() (1 = open) and its panelmsg_wire_send()
 *                       takes n = 0 (nothing to send, or its own end of a cut message) and an F7 alone (n = 1, CIN 5).
 *                       A HELLO that waited across a new USB connection is then the platform's too: its receive path
 *                       decides (the module checks none)
 *   PANELMSG_FRAMES_ROUTED   (only with PANELMSG_WIRE_SUPPLIED: without it the build stops) its main loop hands each
 *                       received SysEx to panelmsg_frame(p, n) (1 = this protocol's, handled) beside its other
 *                       readers, before its updater's; panelmsg_poll() then takes no frame and only sends. Which
 *                       HELLO it hands over is its receive path's call, as above (the module checks none)
 * and an app that sees its platform only through an interface (fm1-base's plat.h) also defines:
 *   PANELMSG_USB_UP()    1 = a computer has set the FM-1 up (instead of usb.config). It must mean only that the USB is
 *                       up: whenever it reads 0 the module ends the session (panelmsg_poll). To hold sending while
 *                       another sender's message is open, use PANELMSG_WIRE_BUSY() (above), which ends nothing
 *   PANELMSG_USB_SESSION()   a number that changes at every new USB connection (instead of usb.resets, which usb.c
 *                       counts up at every bus reset: a cable out and in, or the computer starting the USB again)
 *   PANELMSG_ROOM_CHECKED   its panelmsg_wire_idle() checks at run time that one frame and PANELMSG_RESERVE packets
 *                       fit the empty SysEx out ring (instead of the check against usb.c's SXQ when this is built)
 * Without them, the Felucca layout above.
 * Tick mode (PANELMSG_TICK, panelmsg.h): this file also gives panelmsg_tick(), which the scan ISR calls in place of
 * fm1_input_tick(); without panelmsg.h (the module switched off) it is fm1_input_tick() itself, the same code.
 * A firmware with Felucca's HARDWARE CALIBRATION (its app/panel.c: panel and PANEL_DEFAULT) defines
 * PANELMSG_FELUCCA_PANEL and includes this file after panel.c: a unit taught another map reports its printed labels,
 * clockwise +, as an untaught one does (the protocol's ids are Felucca's wiring). The counts come from the map itself,
 * so a firmware may use the names NB and NE for its own things. A map taught while an app listens (the menu's
 * HARDWARE CALIBRATION, or settings an editor restores) ends the session at the next pass, so nothing of one session
 * is read with two maps: what was queued and not yet sent is dropped with the session, and the computer's next HELLO
 * starts a new one on the new map (a new session number, seq 0, every knob total 0). The module compares the map's
 * buttons, encoders and directions with a copy it took at the session's HELLO, once a pass (only while listening; the
 * map is written by the main loop only), so a map changed and changed back between two passes is not seen. */
#ifndef PANELMSG_ON
static void panelmsg_poll(void) {}                  /* a board without panelmsg.h (another HAL, or switched off): nothing */
static inline void panelmsg_update(void) {}
#ifdef PANELMSG_TICK
#define panelmsg_tick() fm1_input_tick()            /* switched off in tick mode: the HAL's own tick, nothing around it */
#endif
#else
#if defined(PANELMSG_TICK_ATTR) && !defined(PANELMSG__ISR_ATTR)
#error "panelmsg.c: PANELMSG_TICK_ATTR goes BEFORE panelmsg.h, so the scan side there takes it too (a scan ISR in RAM must not call out of it)"
#endif
#if !defined(PANELMSG_FW_NAME) || !defined(PANELMSG_FW_VERSION)
#error "panelmsg.c: define PANELMSG_FW_NAME and PANELMSG_FW_VERSION before it (this firmware's own name, and the version macro its release build sets)"
#endif
#if defined(PANELMSG_FRAMES_ROUTED) && !defined(PANELMSG_WIRE_SUPPLIED)
#error "panelmsg.c: PANELMSG_FRAMES_ROUTED needs PANELMSG_WIRE_SUPPLIED (routing is for a platform with its own SysEx wire, as fm1-base's op.c); on usb.c's wire, leave it undefined and panelmsg_poll() takes the frames"
#endif
#ifndef PANELMSG_PLATFORM
#define PANELMSG_PLATFORM "felucca-hal"
#endif
/* the low 16 bits of u read as two's complement, -32768..32767, in C's own terms (no conversion to a signed type of a
 * value it can't hold, which C leaves to the compiler) */
#define PANELMSG__S16(u) ((int32_t)(((uint32_t)(u) & 0xFFFFu) ^ 0x8000u) - 0x8000)
#ifndef PANELMSG_SYSEX_ID
/* The MIDI manufacturer ID 00H 03H 0CH, issued by the MIDI Association to Bitbazooka LLC on 2026-11-06. */
#define PANELMSG_SYSEX_ID 0x00u, 0x03u, 0x0Cu
#endif
static const uint8_t panelmsg_id[] = { PANELMSG_SYSEX_ID };
#define PANELMSG_IDN 3u
_Static_assert(sizeof panelmsg_id == PANELMSG_IDN, "a registered MIDI manufacturer ID is three bytes (00 xx yy)");
#ifndef PANELMSG_ALLOWED
#define PANELMSG_ALLOWED() 1                         /* the firmware's own switch, if it has one: 0 = never listen */
#endif
#ifdef PANELMSG_FELUCCA_PANEL
#define PANELMSG__NB ((uint32_t)(sizeof panel.btn / sizeof panel.btn[0]))   /* the map's buttons */
#define PANELMSG__NE ((uint32_t)(sizeof panel.enc / sizeof panel.enc[0]))   /* and encoders */
static uint32_t panelmsg__buttons(uint32_t raw)     /* the matrix's buttons held: the protocol's bits */
{
    uint32_t out = 0, i;
    for (i = 0; i < PANELMSG__NB; i++)
        if ((raw >> panel.btn[i]) & 1u)
            out |= 1u << PANEL_DEFAULT.btn[i];
    return out;
}
static void panelmsg__labels(uint8_t *e, uint32_t n)   /* n events (kind id value age3) as queued: matrix ids -> the protocol's */
{
    uint32_t i;
    for (; n; n--, e += 6) {
        if (e[0] == PANELMSG_K_TURN) {
            for (i = 0; i < PANELMSG__NE; i++)
                if (PANELMSG_ENC_ID + panel.enc[i] == e[1]) {
                    e[1] = (uint8_t)(PANELMSG_ENC_ID + PANEL_DEFAULT.enc[i]);
                    if (panel.dir[i] < 0)
                        e[2] = (uint8_t)(128u - e[2]);   /* 64 + d becomes 64 - d */
                    break;
                }
        } else if (e[1] < PANELMSG__NB) {
            for (i = 0; i < PANELMSG__NB; i++)
                if (panel.btn[i] == e[1]) {
                    e[1] = PANEL_DEFAULT.btn[i];
                    break;
                }
        }
    }
}
#define PANELMSG_HELD_BUTTONS() panelmsg__buttons(fm1_in.buttons)
static int32_t panelmsg__knob(const uint16_t *kt, uint32_t id)   /* the protocol's encoder id's total, from the matrix's,
                                                                  * by the map the events take (panelmsg__labels) */
{
    uint32_t m, i, to;
    int32_t sum = 0, v;
    for (m = 0; m < PANELMSG_NENC; m++) {
        to = m; v = PANELMSG__S16(kt[m]);
        for (i = 0; i < PANELMSG__NE; i++)
            if (panel.enc[i] == m) {
                to = PANEL_DEFAULT.enc[i];
                if (panel.dir[i] < 0)
                    v = -v;
                break;
            }
        if (to == id)
            sum += v;
    }
    return sum;
}
#define PANELMSG_KNOB(kt, e) panelmsg__knob((kt), (e))
/* The map a session reads its ids with is the one it started with. A map taught while an app listens (HARDWARE
 * CALIBRATION from the menu, or settings an editor restores) ends the session at the next pass, before anything is
 * read with it: so no event's id, no held button and no knob total is ever read with two maps, and a total never moves
 * from one id to another. The computer's next HELLO starts a new session on the new map. */
#define PANELMSG__MAP_BYTES ((uint32_t)(sizeof panel.btn + sizeof panel.enc + sizeof panel.dir))
static uint32_t panelmsg__same(uint8_t *keep, const void *now, uint32_t n, uint32_t take)   /* 1 = keep holds now's n
                                                                                             * bytes (take: then it does) */
{
    const uint8_t *p = (const uint8_t *)now;
    uint32_t i, d = 0;
    for (i = 0; i < n; i++) {
        d |= (uint32_t)(keep[i] ^ p[i]);
        if (take)
            keep[i] = p[i];
    }
    return d == 0u;
}
static uint32_t panelmsg__map(uint8_t *keep, uint32_t take)   /* 1 = the map is the one in keep */
{
    uint32_t same = panelmsg__same(keep, panel.btn, sizeof panel.btn, take);
    same &= panelmsg__same(keep + sizeof panel.btn, panel.enc, sizeof panel.enc, take);
    same &= panelmsg__same(keep + sizeof panel.btn + sizeof panel.enc, panel.dir, sizeof panel.dir, take);
    return same;
}
#define PANELMSG_MAP_SAME() panelmsg__map(panelmsg__main.map, 0u)   /* (the structure is below) */
#define PANELMSG_MAP_TAKE() ((void)panelmsg__map(panelmsg__main.map, 1u))
#endif
#ifndef PANELMSG_MAP_SAME
#define PANELMSG_MAP_SAME() 1                        /* no map: the queue's ids are the protocol's, always */
#define PANELMSG_MAP_TAKE() ((void)0)
#endif
#ifndef PANELMSG_KNOB
#define PANELMSG_KNOB(kt, e) ((kt)[e])              /* the queue's encoder ids are the protocol's */
#endif
#ifndef PANELMSG_HELD_BUTTONS
#define PANELMSG_HELD_BUTTONS() (fm1_in.buttons)     /* the HAL's debounced state, bit = id */
#endif
#ifndef PANELMSG_HELD_KEYS
#define PANELMSG_HELD_KEYS() (fm1_in.notes)          /* bit = id - 14 */
#endif
#ifndef PANELMSG_UPDATE_ASKED
#define PANELMSG_UPDATE_ASKED() (usb.ota_req)        /* the updater's "upgrade" command arrived */
#endif

#define PANELMSG_H2 0x50u
#define PANELMSG_H3 0x4Du
#define PANELMSG_PROTO 2u
#define PANELMSG_HELLO 1u                            /* computer -> FM-1 */
#define PANELMSG_BYE 2u
#define PANELMSG_EVENTS 19u                          /* FM-1 -> computer (16 was protocol 1's EVENTS) */
#define PANELMSG_HELD 17u
#define PANELMSG_IDENTITY 18u
#define PANELMSG_ALIVE_MS 5000u /* ends at the first poll to find more than this since the poll that read a HELLO */
#define PANELMSG_ID_MS 1000u                         /* after a session's first, at most one IDENTITY a second */
#define PANELMSG_MIN_MS 8u                           /* at most 125 frames a second, always */
#define PANELMSG_BEAT_MS 500u                        /* a HELD at least this often while listening: the clock's anchor */
#define PANELMSG_PER_FRAME 8u
/* the time unit: one audio frame, in TIMER4 ticks (24 MHz, the crystal), as unit / den */
#ifndef PANELMSG_FRAME_TICKS
#define PANELMSG_FRAME_TICKS 544u, 1u                /* the stock clock: 24 MHz x 8 / 17 / 256 */
#endif
#define PANELMSG__1ST(a, b) (a)
#define PANELMSG__2ND(a, b) (b)
#define PANELMSG__OF(m, ...) m(__VA_ARGS__)
#define PANELMSG_UNIT PANELMSG__OF(PANELMSG__1ST, PANELMSG_FRAME_TICKS)
#define PANELMSG_DEN PANELMSG__OF(PANELMSG__2ND, PANELMSG_FRAME_TICKS)
_Static_assert(PANELMSG_UNIT >= 1u && PANELMSG_UNIT <= 16383u && PANELMSG_DEN >= 1u && PANELMSG_DEN <= 127u && PANELMSG_DEN <= PANELMSG_UNIT,
               "PANELMSG_FRAME_TICKS: unit 1..16383 ticks, den 1..127, a frame at least one tick");
/* the oldest age (three bytes, and within 2^31 - 2^28 ticks, so the count reads every queued time unambiguously with a
 * pass's slack): an event older than this when its frame is built is dropped and counted. The stock clock: 2097151 audio
 * frames, 47.5 s */
#define PANELMSG__AGE_FIT (1879048192u / PANELMSG_UNIT * PANELMSG_DEN - 1u)
#define PANELMSG_AGE_MAX (PANELMSG__AGE_FIT < 0x1FFFFFu ? PANELMSG__AGE_FIT : 0x1FFFFFu)
_Static_assert(PANELMSG_AGE_MAX < 0x80000000u, "an age of 2^31 or more reads as below zero (panelmsg__old)");
#define PANELMSG__STEP (1u << 24)                     /* the count's base moves on every 0.7 s (in whole units) */
/* PANELMSG_RESERVE: the longest message, in packets, of any other sender that gives up when the SysEx out ring lacks
 * room for it (a screen reader that never waits, like DUB-1's ann_wire_send). A frame of this protocol goes only into
 * an empty ring, so such a sender always finds RESERVE packets free behind it. A sender that waits for room
 * (usb.c's ota_wire_send waits up to 200 or 500 ms while the USB interrupt empties the ring) needs none: a frame of
 * this protocol (23 packets at most) only delays it while the computer reads those packets, and its message may be
 * longer than the ring itself (GR!MM's editor reply: about 103 packets through a ring of 64). Count every message a
 * sender that gives up sends back to back (a burst), not only its longest. Leave the default when every other sender
 * waits. */
#ifndef PANELMSG_RESERVE
#define PANELMSG_RESERVE 24u                         /* (Dinghy's longest other message: 17) */
#endif
#define PANELMSG_FLAG_LISTENING 1u
#define PANELMSG_FLAG_OLDER 2u
#ifdef PANELMSG_QUIET                                 /* (module v6: the firmware has the hook, above) */
#define PANELMSG_QUIET_CMD 3u                        /* computer -> FM-1: QUIET <on>, 1 = own output quiet, 0 = back */
#define PANELMSG_FLAG_CAN_QUIET 4u                   /* IDENTITY, only with PANELMSG_FLAG_LISTENING: it takes QUIET */
#define PANELMSG_QUIET_MS 4000u /* the lease: ends at the first poll to find more than this since the poll that read a QUIET 1 */
#define PANELMSG_QUIET_MAX_MS 4500u /* the hook's ms at every QUIET 1 read: the firmware's own ceiling, kept where it
                                     * renders its audio; the lease and 500 ms, so a main loop that runs ends it first */
_Static_assert(PANELMSG_QUIET_MAX_MS > PANELMSG_QUIET_MS, "PANELMSG_QUIET_MAX_MS: the firmware's ceiling, past the lease");
#define PANELMSG__LISTENING (PANELMSG_FLAG_LISTENING | PANELMSG_FLAG_CAN_QUIET)
#else
#define PANELMSG__LISTENING PANELMSG_FLAG_LISTENING  /* (no hook: module v5's flags, exactly) */
#endif
#define PANELMSG_NAME_MAX 23u
#define PANELMSG_VER_MAX 15u
#define PANELMSG_PLAT_MAX 11u
/* A longer name or version is cut when sent. The build says so with a warning on the line below (its value "changes
 * from 256 to 0") and still builds, unless it treats warnings as errors (-Werror), which stops it there: shorten the
 * string, or accept the cut in a build without -Werror. (A name that isn't a string literal is not checked.) */
__attribute__((unused)) static const uint8_t panelmsg_name_or_version_is_cut =
    256 * !(sizeof(PANELMSG_FW_NAME) - 1u <= PANELMSG_NAME_MAX && sizeof(PANELMSG_FW_VERSION) - 1u <= PANELMSG_VER_MAX);
_Static_assert(sizeof(PANELMSG_PLATFORM) - 1u <= PANELMSG_PLAT_MAX, "PANELMSG_PLATFORM: at most 11 characters");
#define PANELMSG_HEAD (1u + PANELMSG_IDN + 2u)            /* F0 id 50 4D */
#define PANELMSG_EV_BYTES (PANELMSG_HEAD + 10u + 6u * PANELMSG_PER_FRAME + 1u)   /* cmd session2 seq2 t5, 6 per event, F7: 65 */
#define PANELMSG_ID_BYTES (PANELMSG_HEAD + 8u + (PANELMSG_NAME_MAX + 1u) + (PANELMSG_VER_MAX + 1u) + (PANELMSG_PLAT_MAX + 1u) + 1u)
                                                      /* cmd proto flags session2 unit2 den, 3 strings, F7: 67 */
#define PANELMSG_HELD_BYTES (PANELMSG_HEAD + 18u + 2u * PANELMSG_NENC + 1u)   /* cmd session2 seq2 t5 lost2 buttons2 keys4, 7 knobs, F7: 39 */
#define PANELMSG__MAX2(a, b) ((a) > (b) ? (a) : (b))
#define PANELMSG_MAX_BYTES PANELMSG__MAX2(PANELMSG_ID_BYTES, PANELMSG__MAX2(PANELMSG_EV_BYTES, PANELMSG_HELD_BYTES))
_Static_assert(PANELMSG_MAX_BYTES <= 67u, "a frame of this protocol is at most 67 bytes (23 packets): the reserve rule counts on it");
#ifndef PANELMSG_USB_UP                         /* 1 = the USB is up, and only that: at 0 the session ends (panelmsg_poll). To
                                                 * hold sending while another message is open: PANELMSG_WIRE_BUSY() */
#define PANELMSG_USB_UP() (*(volatile uint8_t *)&usb.config)
#endif
#ifndef PANELMSG_USB_SESSION
#define PANELMSG_USB_SESSION() (*(volatile uint32_t *)&usb.resets)
#endif
#ifndef PANELMSG_ROOM_CHECKED
_Static_assert((PANELMSG_MAX_BYTES + 2u) / 3u + 1u + PANELMSG_RESERVE <= SXQ, "one frame of this protocol + PANELMSG_RESERVE (the longest message of a sender that never waits) must fit");
#endif

/* PANELMSG_TEST_COUNTS: the module's own tests define it, never a firmware: two counts the tests read (closed, stale).
 * Nothing the module does depends on them, and the tests run with it and without it and compare every byte sent. */
PANELMSG_VAR static struct {                    /* the main loop's side (panelmsg.h says why one structure) */
    uint32_t heard, sent_ms, seq, held_lost, held_b, held_k, held_f, sess, id_ms, beat;
    uint32_t base_tk, base_f;                   /* the session's clock: frame base_f began at TIMER4 count base_tk */
#ifndef PANELMSG_WIRE_SUPPLIED
    uint32_t seen_w;                            /* panelmsg__conn: the ring's write count (so_w) at the last look */
#endif
    uint16_t held_kt[PANELMSG_NENC];            /* the encoders' totals at the snapshot */
    uint16_t sid;                               /* the session's number, 1..16383 (0: none since power-on) */
#ifdef PANELMSG_TEST_COUNTS
    uint16_t closed;                            /* messages of another sender this module ended (an F7 alone; wraps) */
#endif
    uint8_t id_owed, id_sent, held_owed, asked;
#ifndef PANELMSG_WIRE_SUPPLIED
    uint8_t seen_s, pre_reset;                  /* panelmsg__conn: the reset count's low byte at the last look; 1 = the
                                                 * ring's last packet is from before a reset or a SET_CONFIGURATION 0 */
    uint8_t rx_s;                               /* panelmsg__rx: the reset count's low byte read just before the last
                                                 * look that found usb.c's receive slot empty (a HELLO's check) */
#ifdef PANELMSG_TEST_COUNTS
    uint8_t stale;                              /* messages left open there, which the module doesn't end (wraps) */
#endif
#endif
    uint8_t out[PANELMSG_MAX_BYTES];
#ifdef PANELMSG_FELUCCA_PANEL
    uint8_t map[PANELMSG__MAP_BYTES];           /* the panel map this session reads its ids with (taken at its HELLO) */
#endif
#ifdef PANELMSG_QUIET
    uint32_t quiet_ms;                          /* QUIET: the poll that read the last QUIET 1 (the lease counts from it) */
    uint8_t quiet, quiet_req;                   /* 1 = the hook was told 1 (quiet); 1 = a QUIET 1 read, for this poll */
#endif
} panelmsg__main;
#define panelmsg_heard (panelmsg__main.heard)
#define panelmsg_sent_ms (panelmsg__main.sent_ms)
#define panelmsg_seq (panelmsg__main.seq)
#define panelmsg_held_lost (panelmsg__main.held_lost)
#define panelmsg_held_b (panelmsg__main.held_b)
#define panelmsg_held_k (panelmsg__main.held_k)
#define panelmsg_held_f (panelmsg__main.held_f)
#define panelmsg_beat (panelmsg__main.beat)
#define panelmsg_base_tk (panelmsg__main.base_tk)
#define panelmsg_base_f (panelmsg__main.base_f)
#define panelmsg_held_kt (panelmsg__main.held_kt)
#define panelmsg_sess (panelmsg__main.sess)
#define panelmsg_id_ms (panelmsg__main.id_ms)
#define panelmsg_id_owed (panelmsg__main.id_owed)
#define panelmsg_id_sent (panelmsg__main.id_sent)
#define panelmsg_held_owed (panelmsg__main.held_owed)
#define panelmsg_asked (panelmsg__main.asked)
#define panelmsg_sid (panelmsg__main.sid)
#define panelmsg_closed (panelmsg__main.closed)
#define panelmsg_seen_s (panelmsg__main.seen_s)
#define panelmsg_rx_s (panelmsg__main.rx_s)
#define panelmsg_pre_reset (panelmsg__main.pre_reset)
#define panelmsg_stale (panelmsg__main.stale)
#define panelmsg_seen_w (panelmsg__main.seen_w)
#define panelmsg_out (panelmsg__main.out)
#ifdef PANELMSG_QUIET
#define panelmsg_quiet_ms (panelmsg__main.quiet_ms)
#define panelmsg_quiet (panelmsg__main.quiet)
#define panelmsg_quiet_req (panelmsg__main.quiet_req)
#endif

#ifndef PANELMSG_WIRE_SUPPLIED
static int panelmsg_wire_idle(void)                  /* USB up and the SysEx out ring empty (only the USB interrupt drains it) */
{
    return PANELMSG_USB_UP() && so_w == so_r;
}
static int panelmsg_wire_send(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
#ifndef PANELMSG_WIRE_OPEN
#define PANELMSG_WIRE_OPEN() ((sx_out_q[(uint32_t)(so_w - 1u) % SXQ] & 0x0Fu) == 4u)   /* the last packet written to the
                                                 * ring: its CIN (low four bits) 4 = a SysEx started or went on, no end */
#endif
/* Which USB connection the ring's last packet went out on. usb.c's bus reset (a cable out and in, the computer starting
 * the USB again) counts itself in usb.resets, sets the USB down and empties the ring with so_r = so_w, leaving the
 * packets where they are: a message cut before the reset is open on the old connection, not on this one, and an F7
 * alone here would end nothing (the computer sees an F7 with no F0). The computer setting the USB down
 * (SET_CONFIGURATION 0) counts nothing and empties nothing, but usb.c sends the ring only while the USB is up
 * (usb_poll: if (usb.config) ep1_tx()). So a ring found empty while the USB is down sent its last packet before that,
 * on a configuration that has ended, or never sent it (a reset emptied it). Every main-loop pass, and again just before
 * it ends a message (under the lock: panelmsg_send), the module looks: the reset count, then the ring's write count,
 * then whether the ring is empty, then whether the USB is down (in that order: only the main loop writes the ring, so
 * nothing is written between the reads; a reset after the count's read is seen in the later reads or at the next look;
 * the ring read before the USB, so a SET_CONFIGURATION 1 between them, which sends what the ring holds on the new
 * configuration, never makes that read as old). The last packet is the old connection's (old, until anything is written:
 * nothing is ended or called) when
 *  - the ring is empty and the USB down, written since the last look or not;
 *  - or nothing was written since the last look, and the reset count moved since it.
 * Otherwise it is taken as this connection's, and an open message is ended. That is right with no reset and no
 * SET_CONFIGURATION 0 since the last look, and for packets still in the ring while the USB was down (usb.c keeps them
 * and sends them on the new configuration). Where no look can see it, it ends the message, because a frame inside a
 * message open on this connection is worse than an F7 alone. These are the cases known where an F7 of the module's
 * ends nothing on the connection it reaches (Open Panel's SPEC.md, which also lists the others where the computer sees
 * something other than whole messages; each is tested over the makers' own usb.c, tests/usb). The list is what that
 * code was read and tested to do, not a promise that there are no others:
 *  - a reset or SET_CONFIGURATION 0, and anything written to the ring (by any sender; notes go to another ring),
 *    between the same two looks (a cut in the same pass as the reset), unless the later look finds the ring empty with
 *    the USB down;
 *  - SET_CONFIGURATION 0, then 1, both between two looks, after the cut message's last packet left the ring (nothing
 *    counted, the ring as it was);
 *  - the reset count moved by an exact nonzero multiple of 256 between two looks, nothing written, and the USB up
 *    again by the second (the count is compared in its low byte);
 *  - SET_CONFIGURATION 0, then 1, while the module's F7 is still in the ring: usb.c keeps it and sends it on the new
 *    configuration;
 *  - SET_CONFIGURATION 0, then 1, while the ring holds only the cut message's continuations (its F0 out on the old
 *    configuration, or lost in EP1 as the new one was set up): they go out on the new configuration with no F0, and
 *    the module ends them there.
 * Two kinds of usb.c decide for themselves: the Dinghy family's (its sx_open), and a supplied wire's.
 * Returns 1 when the ring's last packet is an old connection's. */
static int panelmsg__conn(void)
{
    uint8_t s = (uint8_t)PANELMSG_USB_SESSION();
    uint32_t w;
    __asm__ volatile("" ::: "memory");          /* (the count is read before the ring's write count, never after) */
    w = (uint32_t)so_w;
    if (w != panelmsg_seen_w)
        panelmsg_pre_reset = 0;                 /* written since the last look */
    if (!panelmsg_pre_reset && ((w == panelmsg_seen_w && s != panelmsg_seen_s) || (w == so_r && !PANELMSG_USB_UP()))) {
        panelmsg_pre_reset = 1;                 /* the ring empty with the USB down, or a reset since it with nothing
                                                 * written: the last packet is an old connection's */
#ifdef PANELMSG_TEST_COUNTS
        panelmsg_stale += PANELMSG_WIRE_OPEN(); /* (counted once, however many resets follow) */
#endif
    }
    panelmsg_seen_w = w;
    panelmsg_seen_s = s;
    return panelmsg_pre_reset;
}
/* The receive slot's look: the reset count's low byte, then usb.c's receive slot (ota_frame_get, which takes
 * nothing). Found empty, that count is the one a HELLO is checked against (panelmsg_frame): a frame the slot holds
 * later came after this look, and this look read the count before it saw the slot empty, so a reset since that read
 * changes the count (its low byte too, unless the resets number an exact multiple of 256). A frame left in the slot
 * (someone else's) keeps the count where it was. 1 = a frame is in the slot (p, n). */
static int panelmsg__rx(const uint8_t **p, uint32_t *n)
{
    uint8_t s = (uint8_t)PANELMSG_USB_SESSION();
    __asm__ volatile("" ::: "memory");          /* (the count is read before the slot, never after) */
    if (ota_frame_get(p, n))
        return 1;
    panelmsg_rx_s = s;
    return 0;
}
#else
static inline void panelmsg__conn(void) {}
#define panelmsg__rx(p, n) ota_frame_get(p, n)  /* (a supplied wire: no count kept here; its receive path decides) */
#endif
#ifndef PANELMSG_WIRE_OPEN
#define PANELMSG_WIRE_OPEN() 0                       /* (a platform's own SysEx out: its panelmsg_wire_idle() says) */
#endif
#ifndef PANELMSG_WIRE_BUSY
#define PANELMSG_WIRE_BUSY() 0                       /* 1 while another sender's SysEx message is open (F0 out, F7 not yet) */
#endif
/* A frame may go out now: the ring idle, no sender busy with a message in parts, and no message left open. One another
 * sender gave up on (its F0 out, its F7 not) is ended here with an F7 alone, and the frame goes at a later pass, into
 * an empty ring again. ota_wire_send is asked first with nothing to send: a usb.c that ends its own cut message at its
 * next send (the Dinghy family's sx_open) ends it then, so the module never sends a second F7. Never while
 * PANELMSG_WIRE_BUSY(): a message a sender writes in parts is that sender's to end. */
static void panelmsg__close(void)
{
    static const uint8_t f7[1] = { 0xF7u };
    (void)panelmsg_wire_send(f7, 0u);
    if (PANELMSG_WIRE_OPEN())
        (void)panelmsg_wire_send(f7, 1u);   /* F7 alone: CIN 5, "SysEx ends with one byte" */
#ifdef PANELMSG_TEST_COUNTS
    if (!PANELMSG_WIRE_OPEN())
        panelmsg_closed++;
#endif
}
/* A frame's send is ONE step under the module's lock (fm1__lock), which masks the USB interrupt (usb_poll, where usb.c's
 * bus reset and SET_CONFIGURATION run): the look that decides whether a message left open is this connection's, the
 * close when one is owed, and the frame. Nothing of usb.c's runs inside it, so what the step writes is whole in the
 * ring before any later reset, which empties the ring: none of it reaches the next connection. The busy hook comes
 * first, outside the lock. The ring idle (the USB up, the ring empty) and the session's connection (the reset count its
 * HELLO came with) are read inside the step, under the lock: after a reset nothing is sent, the USB down or up again,
 * and the session stops at the next pass; after a SET_CONFIGURATION 0 with the USB still down, nothing; with the USB
 * up again and no reset, the frame goes whole on that configuration. A frame already whole in the ring when the USB is
 * set down and up again with no reset, both between two looks, stays there and goes out on the new configuration,
 * before any HELLO there (a known case, Open Panel's SPEC.md). After a close the frame goes at a later pass,
 * into an empty ring again. Into an empty ring a whole frame (23 packets at most), with the Dinghy family's own F7 in
 * front of it, never waits for room (the _Static_assert above), and the close writes at most two packets. A usb.c
 * whose send unmasks interrupts itself (MC-1's) ends the step where it does. A
 * platform that supplies its own wire takes no lock here: its hooks say which connection a message is open on. p == 0:
 * the check and the close alone, nothing sent (EVENTS, before it takes entries). 0 = sent (with p == 0: a frame may go
 * now). */
static int panelmsg_send(const uint8_t *p, uint32_t n)   /* whole frame or nothing; never waits, never queues behind */
{
#ifdef PANELMSG_WIRE_SUPPLIED
    if (n > PANELMSG_MAX_BYTES || PANELMSG_WIRE_BUSY() || !panelmsg_wire_idle())   /* (it fits: the _Static_assert) */
        return -1;
    if (PANELMSG_WIRE_OPEN()) {
        panelmsg__close();                      /* (the platform's own hooks say which connection it is open on) */
        return -1;
    }
    return p ? panelmsg_wire_send(p, n) : 0;
#else
    uint32_t k;
    int r = -1;
    if (n > PANELMSG_MAX_BYTES || PANELMSG_WIRE_BUSY())   /* (it fits: the _Static_assert) */
        return -1;
    k = fm1__lock();
    if (panelmsg_wire_idle() && PANELMSG_USB_SESSION() == panelmsg_sess) {   /* (a close owed waits with the frame) */
        if (PANELMSG_WIRE_OPEN() && !panelmsg__conn())
            panelmsg__close();                  /* open on this connection: ended; the frame at a later pass */
        else
            r = p ? panelmsg_wire_send(p, n) : 0;   /* (open on an old connection, before a bus reset or a
                                                 * SET_CONFIGURATION 0: nothing to end on this one, and no call with
                                                 * nothing to send. Dinghy's sx_open survives both: its next send, this
                                                 * frame or any other, starts with that F7. That is usb.c's own.) */
    }
    fm1__unlock(k);
    return r;
#endif
}
/* One of IDENTITY's three strings: at most max characters (cut here, when the firmware runs, so a name or version given
 * as a pointer is cut too), then its 00. ASCII: a byte above 7F (part of a UTF-8 character, say) is sent as '?', never
 * as its low 7 bits, which could be 00 (a UTF-8 en dash is E2 80 93) and end the string early. */
static uint32_t panelmsg_str(uint8_t *o, uint32_t i, uint32_t max, const char *s)
{
    uint32_t k;
    for (k = 0; s[k] && k < max; k++)
        o[i++] = (uint8_t)s[k] < 0x80u ? (uint8_t)s[k] : (uint8_t)'?';
    o[i++] = 0;
    return i;
}
static uint32_t panelmsg_prefix(uint8_t *o, uint32_t cmd)   /* F0 <id> 50 4D <cmd> */
{
    uint32_t i = 0, k;
    o[i++] = 0xF0;
    for (k = 0; k < PANELMSG_IDN; k++)
        o[i++] = panelmsg_id[k];
    o[i++] = PANELMSG_H2;
    o[i++] = PANELMSG_H3;
    o[i++] = (uint8_t)cmd;
    return i;
}
static uint32_t panelmsg_put14(uint8_t *o, uint32_t i, uint32_t v)   /* a two-byte number: 7 bits each, low first */
{
    o[i++] = (uint8_t)(v & 0x7Fu);
    o[i++] = (uint8_t)((v >> 7) & 0x7Fu);
    return i;
}
static uint32_t panelmsg_put21(uint8_t *o, uint32_t i, uint32_t v)   /* a three-byte number */
{
    i = panelmsg_put14(o, i, v);
    o[i++] = (uint8_t)((v >> 14) & 0x7Fu);
    return i;
}
static uint32_t panelmsg_put32(uint8_t *o, uint32_t i, uint32_t v)   /* a time: five bytes, 7 bits each, low first */
{
    i = panelmsg_put14(o, i, v);
    i = panelmsg_put14(o, i, v >> 14);
    o[i++] = (uint8_t)(v >> 28);
    return i;
}
static int panelmsg_identity(void)
{
    uint32_t i = panelmsg_prefix(panelmsg_out, PANELMSG_IDENTITY);
    panelmsg_out[i++] = PANELMSG_PROTO;
    panelmsg_out[i++] = panelmsg_asked < PANELMSG_PROTO ? PANELMSG_FLAG_OLDER : panelmsg_on ? PANELMSG__LISTENING : 0u;
    i = panelmsg_put14(panelmsg_out, i, panelmsg_on ? panelmsg_sid : 0u);   /* the running session, 0 = none */
    i = panelmsg_put14(panelmsg_out, i, PANELMSG_UNIT);   /* the time unit: unit / den ticks of the 24 MHz crystal */
    panelmsg_out[i++] = (uint8_t)PANELMSG_DEN;
    i = panelmsg_str(panelmsg_out, i, PANELMSG_NAME_MAX, PANELMSG_FW_NAME);
    i = panelmsg_str(panelmsg_out, i, PANELMSG_VER_MAX, PANELMSG_FW_VERSION);
    i = panelmsg_str(panelmsg_out, i, PANELMSG_PLAT_MAX, PANELMSG_PLATFORM);
    panelmsg_out[i++] = 0xF7;
    return panelmsg_send(panelmsg_out, i);
}
/* The session's clock, in audio frames. Audio frame f began at TIMER4 count base_tk + (f - base_f) x unit / den: a
 * count is read as the audio frame it falls in (rounded down), exactly, within 2^31 ticks (89 s) either side of the base; the base moves on in whole
 * units (unit ticks, den frames), so no frame's start moves. TIMER4 wraps every 179 s; differences never notice. */
static uint32_t panelmsg__frames(uint32_t tk)
{
    uint32_t d = tk - panelmsg_base_tk;
    if (d < 0x80000000u)                        /* (a count at or after the base) */
        return panelmsg_base_f + d / PANELMSG_UNIT * PANELMSG_DEN + d % PANELMSG_UNIT * PANELMSG_DEN / PANELMSG_UNIT;
    d = 0u - d;                                 /* (a count before the base: a queued event older than its last move) */
    return panelmsg_base_f - d / PANELMSG_UNIT * PANELMSG_DEN - (d % PANELMSG_UNIT * PANELMSG_DEN + PANELMSG_UNIT - 1u) / PANELMSG_UNIT;
}
static uint32_t panelmsg__clock(void)           /* every listening pass: the frame now, the base kept within 0.7 s of it */
{
    uint32_t tk = PANELMSG_NOW(), q;
    if ((uint32_t)(tk - panelmsg_base_tk) >= PANELMSG__STEP) {
        q = (uint32_t)(tk - panelmsg_base_tk) / PANELMSG_UNIT;
        panelmsg_base_tk += q * PANELMSG_UNIT;
        panelmsg_base_f += q * PANELMSG_DEN;
    }
    return panelmsg__frames(tk);
}
/* "what is held right now", placed exactly where it belongs in the stream: every entry queued before this moment goes
 * out first, then the HELD frame, then what came after. Under the lock, so the snapshot, its time, the seal and the
 * loss count agree. dropped = entries this side lost itself (a frame the USB swallowed). */
static void panelmsg_mark(uint32_t dropped)
{
    uint32_t k = fm1__lock(), tk, e;
    panelmsg_held_lost += dropped + panelmsg_lost;
    panelmsg_lost = 0;
    panelmsg_ev_seal = panelmsg_ev_w;
    panelmsg_held_b = (uint32_t)PANELMSG_HELD_BUTTONS();
    panelmsg_held_k = (uint32_t)PANELMSG_HELD_KEYS();
    for (e = 0; e < PANELMSG_NENC; e++)
        panelmsg_held_kt[e] = panelmsg_kt[e];   /* (with the seal: the totals hold the turns before it, none after) */
    tk = PANELMSG_NOW();
    fm1__unlock(k);
    panelmsg_held_f = panelmsg__frames(tk);
    panelmsg_beat = fm1_ms;
    panelmsg_held_owed = 1;
}
#ifdef PANELMSG_QUIET
/* QUIET ends: at every stop, at QUIET 0, and when the lease lapses. The hook is told 0 every time, quiet or not, so the
 * firmware's output is never left quiet by a stop, whatever it was told before. */
static void panelmsg__unquiet(void)
{
    panelmsg_quiet = 0;
    panelmsg_quiet_req = 0;
    PANELMSG_QUIET(0);
}
/* every listening poll, after the checks that end the session: a QUIET 1 read starts the lease again here (quiet from
 * this poll on), and the firmware's own ceiling with it (the hook told PANELMSG_QUIET_MAX_MS at every one, so its
 * interrupt ends quiet even if no poll comes again); none for more than PANELMSG_QUIET_MS ends it (the app that asked
 * has gone, or stopped asking) */
static void panelmsg__quiet_pass(uint32_t now)
{
    if (panelmsg_quiet_req) {
        panelmsg_quiet_req = 0;
        panelmsg_quiet_ms = now;
        panelmsg_quiet = 1;
        PANELMSG_QUIET(PANELMSG_QUIET_MAX_MS);
    } else if (panelmsg_quiet && (uint32_t)(now - panelmsg_quiet_ms) > PANELMSG_QUIET_MS) {
        panelmsg__unquiet();
    }
}
#endif
static void panelmsg_stop(void)
{
    panelmsg_on = 0;
    panelmsg_id_owed = panelmsg_held_owed = panelmsg_id_sent = 0;
#ifdef PANELMSG_QUIET
    panelmsg__unquiet();                        /* (a session that stops takes its quiet with it) */
#endif
}
/* The update session is starting (one line where the main loop enters it, before it clears the request): stop at once.
 * Only a new HELLO starts the module again, as a new session (seq 0, HELD first). */
static inline void panelmsg_update(void)
{
    panelmsg_stop();
}
/* a received SysEx (the bytes between F0 and F7): 1 if it carries this protocol's header (handled; the caller releases
 * it). Only HELLO and BYE are acted on: anything else with the header (another FM-1's frames, or this one's own output
 * looped back by a MIDI route) is taken and ignored. A HELLO is acted on only when the reset count's low byte, read as
 * it is taken, is the one read just before the last look that found usb.c's receive slot empty (panelmsg__rx). The HELLO
 * came after that look, so, apart from the known cases below, one that waited in the slot across a bus reset came on an
 * old connection: it is taken and dropped, and nothing answers it; so is one that came after a reset but before any look
 * found the slot empty; and after a reset, the first HELLO acted on is one that arrives after a look has found the slot
 * empty, with no reset since the count read just before that look (the app's next HELLO; none while other frames fill
 * the slot at every look). The known cases, where the count can't tell (Open Panel's SPEC.md): SET_CONFIGURATION 0, then
 * 1, with no reset, while the HELLO waits (answered on the new configuration), and an exact nonzero multiple of 256 new
 * connections between the count read just before the last look that found the slot empty and the count as the HELLO is
 * taken (say 255 while someone else's frame waits, then the HELLO, then one more). A supplied wire's receive path owns
 * this: the module checks none there, and only there may the main loop route the frames (PANELMSG_FRAMES_ROUTED). */
static int panelmsg_frame(const uint8_t *p, uint32_t n)
{
    uint32_t cmd, k, now, s, e;
    if (n < PANELMSG_IDN + 3u || p[PANELMSG_IDN] != PANELMSG_H2 || p[PANELMSG_IDN + 1u] != PANELMSG_H3)
        return 0;
    for (k = 0; k < PANELMSG_IDN; k++)
        if (p[k] != panelmsg_id[k])
            return 0;
    cmd = p[PANELMSG_IDN + 2u];
    if (cmd == PANELMSG_HELLO && (n < PANELMSG_IDN + 4u || p[PANELMSG_IDN + 3u] < 1u))
        cmd = 0;                                /* a HELLO without a version: ignored (everything read from p here) */
    if (cmd == PANELMSG_HELLO) {
        now = fm1_ms;
#ifndef PANELMSG_WIRE_SUPPLIED
        __asm__ volatile("" ::: "memory");      /* (the slot seen holding it before the count is read, never after) */
#endif
        s = PANELMSG_USB_SESSION();
#ifndef PANELMSG_WIRE_SUPPLIED
        if ((uint8_t)s != panelmsg_rx_s)
            return 1;                           /* a reset since the count read before the last empty look: dropped */
#endif
        if (panelmsg_on && (s != panelmsg_sess || (uint32_t)(now - panelmsg_heard) > PANELMSG_ALIVE_MS || !PANELMSG_MAP_SAME()))
            panelmsg_stop();                    /* a HELLO on a new connection, after the computer went quiet, or after
                                                 * a panel map was taught: a new session, never the old one's */
        if (s != panelmsg_sess)
            panelmsg_id_sent = 0;
        panelmsg_sess = s;
        panelmsg_asked = p[PANELMSG_IDN + 3u];
        if (panelmsg_asked >= PANELMSG_PROTO) {   /* (a HELLO of an older protocol is answered and changes nothing else) */
            if (!panelmsg_on && PANELMSG_ALLOWED()) {   /* a new session, in ONE locked step: nothing stale, held state first */
                PANELMSG_MAP_TAKE();            /* (the map this session's ids are read with; only the main loop writes it) */
                k = fm1__lock();
                panelmsg_ev_r = panelmsg_ev_w;
                panelmsg_ev_seal = panelmsg_ev_w;
                panelmsg_lost = 0;
                panelmsg_held_b = (uint32_t)PANELMSG_HELD_BUTTONS();
                panelmsg_held_k = (uint32_t)PANELMSG_HELD_KEYS();
                for (e = 0; e < PANELMSG_NENC; e++)
                    panelmsg_kt[e] = panelmsg_held_kt[e] = 0;   /* the knobs' totals start again */
                panelmsg_base_tk = PANELMSG_NOW();   /* frame 0: the clock starts here, with the snapshot */
                panelmsg_on = 1;
                fm1__unlock(k);
                /* the session's number: the last one's + 1 in 1..16383, never the same as it; the first since
                 * power-on from TIMER4 at this HELLO (only this main loop reads or writes it) */
                panelmsg_sid = (uint16_t)((panelmsg_sid ? (uint32_t)panelmsg_sid : panelmsg_base_tk) % 16383u + 1u);
                panelmsg_base_f = 0;
                panelmsg_held_f = 0;
                panelmsg_beat = now;
                panelmsg_seq = 0;
                panelmsg_held_lost = 0;
                panelmsg_held_owed = 1;
                panelmsg_id_sent = 0;
            }
            if (panelmsg_on)
                panelmsg_heard = now;
        }
        if (!panelmsg_id_sent || (uint32_t)(now - panelmsg_id_ms) >= PANELMSG_ID_MS)
            panelmsg_id_owed = 1;               /* IDENTITY answers, listening or not; HELLOs closer than a second share one */
    } else if (cmd == PANELMSG_BYE) {
        panelmsg_stop();
#ifdef PANELMSG_QUIET
    } else if (cmd == PANELMSG_QUIET_CMD && n >= PANELMSG_IDN + 4u && p[PANELMSG_IDN + 3u] <= 1u) {
        if (!p[PANELMSG_IDN + 3u])
            panelmsg__unquiet();                /* QUIET 0: back now, in a session or not */
        else if (panelmsg_on)
            panelmsg_quiet_req = 1;             /* QUIET 1, in a session: applied by this poll, after its checks */
#endif
    }
    return 1;
}
#ifndef PANELMSG_FRAMES_ROUTED
/* 1 = a frame is waiting that is not ours (left alone for the updater and the editor) */
static int panelmsg_take_frame(void)
{
    const uint8_t *p;
    uint32_t n;
    if (!panelmsg__rx(&p, &n))
        return 0;
    if (!panelmsg_frame(p, n))
        return 1;
    ota_frame_done();
    return 0;
}
#endif
/* events over PANELMSG_AGE_MAX audio frames old (47.5 s in this queue at the stock clock): dropped from the front and counted,
 * so every age sent is exact and every queued time stays where the clock reads it unambiguously. The queue's times only
 * go forward, so the old ones are always at its front. (Entries between ev_r and ev_w are never written again.)
 * f is the frame the poll read before it locked the scan out, so the scan may have queued an entry after it: its age at
 * f is below zero. Ages are differences mod 2^32, as every time here, and one of 2^31 or more is below zero, so such an
 * entry is never old: nothing newer than f - PANELMSG_AGE_MAX is ever dropped here. */
static int panelmsg__old(uint32_t f)
{
    uint32_t age;
    if (panelmsg_ev_r == panelmsg_ev_w)
        return 0;
    age = f - panelmsg__frames(panelmsg_et[panelmsg_ev_r % PANELMSG_RING]);
    return age > PANELMSG_AGE_MAX && age < 0x80000000u;   /* (PANELMSG_AGE_MAX is below 2^31) */
}
static void panelmsg__expire(uint32_t f)          /* at most PANELMSG_PER_FRAME entries a pass under the lock; the next
                                                   * pass drops the rest */
{
    uint32_t k = fm1__lock(), m;
    for (m = 0; m < PANELMSG_PER_FRAME && panelmsg__old(f); m++) {
        if (panelmsg_ev_r == panelmsg_ev_seal)
            panelmsg_ev_seal++;                 /* (a sealed entry dropped: the HELD owed still follows what is left before it) */
        panelmsg_ev_r++;
        panelmsg__lose(1u);
    }
    fm1__unlock(k);
}
static uint32_t panelmsg__knobs(uint8_t *o, uint32_t i)   /* HELD's seven totals, encoder 0 first: 14 bits each */
{
    uint32_t e;
    for (e = 0; e < PANELMSG_NENC; e++)
        i = panelmsg_put14(o, i, (uint32_t)PANELMSG_KNOB(panelmsg_held_kt, e));
    return i;
}
static void panelmsg_poll(void)
{
    uint32_t now, f, i, k, n, m, end, t;
#ifndef PANELMSG_FRAMES_ROUTED
    int foreign;
#endif
    panelmsg__conn();                           /* (every pass, listening or not, before anything is read or sent) */
#ifndef PANELMSG_FRAMES_ROUTED
    foreign = panelmsg_take_frame();            /* this protocol's frames are taken here (HELLO, BYE); another's is left */
#endif
    if (!panelmsg_on && !panelmsg_id_owed)
        return;
    now = fm1_ms;                               /* (read once: the session's housekeeping runs on milliseconds) */
    if (PANELMSG_UPDATE_ASKED() || !PANELMSG_USB_UP() || PANELMSG_USB_SESSION() != panelmsg_sess ||
        (panelmsg_on && (!PANELMSG_ALLOWED() || (uint32_t)(now - panelmsg_heard) > PANELMSG_ALIVE_MS || !PANELMSG_MAP_SAME()))) {
        panelmsg_stop();                        /* an update, a lost or new USB connection, switched off, a computer
                                                 * that went away, or a panel map taught since the session began:
                                                 * checked on every pass, someone else's frame or not, before anything
                                                 * of this pass is read with the map */
        return;
    }
    if (panelmsg_on) {                          /* (every listening pass, someone else's frame or not: nothing sent) */
        f = panelmsg__clock();
        if (panelmsg__old(f))
            panelmsg__expire(f);
        if (!panelmsg_held_owed && (panelmsg_lost || (uint32_t)(now - panelmsg_beat) >= PANELMSG_BEAT_MS))
            panelmsg_mark(0);                   /* the queue overflowed: say what is held after it, never guess; or half a
                                                 * second since the last HELD: the clock's anchor, pressed or not. One
                                                 * HELD at a time: a seal moved on every pass would hold it back for as
                                                 * long as an overflow lasts */
#ifdef PANELMSG_QUIET
        panelmsg__quiet_pass(now);              /* QUIET: a QUIET 1 read this pass starts it or renews it; none for
                                                 * PANELMSG_QUIET_MS ends it (someone else's frame or not) */
#endif
    }
#ifndef PANELMSG_FRAMES_ROUTED
    if (foreign)
        return;                                 /* someone else's frame first: send nothing this pass */
#endif
    if ((uint32_t)(now - panelmsg_sent_ms) < PANELMSG_MIN_MS)
        return;                                 /* at most 125 frames a second, IDENTITY answers included */
    if (panelmsg_id_owed) {
        if (panelmsg_identity())
            return;                             /* the ring is busy: next poll */
        panelmsg_id_owed = 0;
        panelmsg_id_sent = 1;
        panelmsg_id_ms = now;
        panelmsg_sent_ms = now;
        return;
    }
    if (!panelmsg_on)
        return;
    if (panelmsg_held_owed && panelmsg_ev_r == panelmsg_ev_seal) {
        i = panelmsg_prefix(panelmsg_out, PANELMSG_HELD);
        i = panelmsg_put14(panelmsg_out, i, panelmsg_sid);
        i = panelmsg_put14(panelmsg_out, i, panelmsg_seq);
        i = panelmsg_put32(panelmsg_out, i, panelmsg_held_f);
        i = panelmsg_put14(panelmsg_out, i, panelmsg_held_lost > 0x3FFFu ? 0x3FFFu : panelmsg_held_lost);   /* (16383 means "at least") */
        i = panelmsg_put14(panelmsg_out, i, panelmsg_held_b);
        i = panelmsg_put14(panelmsg_out, i, panelmsg_held_k);
        i = panelmsg_put14(panelmsg_out, i, panelmsg_held_k >> 14);
        i = panelmsg__knobs(panelmsg_out, i);
        panelmsg_out[i++] = 0xF7;
        if (panelmsg_send(panelmsg_out, i))
            return;                             /* no room: the snapshot stays valid, the queue waits behind it */
        panelmsg_held_owed = 0;
        panelmsg_held_lost = 0;
        panelmsg_seq++;
        panelmsg_sent_ms = now;
        return;
    }
    if (panelmsg_ev_w == panelmsg_ev_r)
        return;
    if (panelmsg_send(0, 0u))
        return;                                 /* wait for an empty ring before taking anything: the ISR keeps queueing */
    i = panelmsg_prefix(panelmsg_out, PANELMSG_EVENTS);
    i = panelmsg_put14(panelmsg_out, i, panelmsg_sid);
    i = panelmsg_put14(panelmsg_out, i, panelmsg_seq);
    i += 5u;                                    /* (t: written once the events are taken) */
    k = fm1__lock();
    t = panelmsg__frames(PANELMSG_NOW());       /* under the lock: nothing the scan reports after this is in the frame */
    end = panelmsg_held_owed ? panelmsg_ev_seal : panelmsg_ev_w;   /* a HELD frame owed: only what came before it */
    for (n = 0, m = 0; panelmsg_ev_r != end && m < PANELMSG_PER_FRAME; m++) {   /* (at most 8 entries a pass, under the
                                                 * lock, sent or too old: the next pass takes the rest) */
        uint32_t v = panelmsg_ev[panelmsg_ev_r % PANELMSG_RING];
        uint32_t age = t - panelmsg__frames(panelmsg_et[panelmsg_ev_r % PANELMSG_RING]);   /* (every entry here was
                                                 * queued before the lock, so at or before t: never below zero) */
        panelmsg_ev_r++;
        if (age > PANELMSG_AGE_MAX) {           /* too old to say when: counted, never sent with a wrong time */
            panelmsg__lose(1u);
            continue;
        }
        panelmsg_out[i++] = (uint8_t)((v >> 14) & 3u);
        panelmsg_out[i++] = (uint8_t)(v & 0x7Fu);
        panelmsg_out[i++] = (uint8_t)((v >> 7) & 0x7Fu);
        i = panelmsg_put21(panelmsg_out, i, age);
        n++;
    }
    fm1__unlock(k);
    if (!n)
        return;
    panelmsg_put32(panelmsg_out, PANELMSG_HEAD + 5u, t);   /* (after cmd, session2, seq2) */
#ifdef PANELMSG_FELUCCA_PANEL
    panelmsg__labels(panelmsg_out + i - 6u * n, n);   /* (outside the lock: the scan keeps its rhythm) */
#endif
    panelmsg_out[i++] = 0xF7;
    if (panelmsg_send(panelmsg_out, i)) {                 /* (the USB went away between the check and here) */
        panelmsg_mark(n);                            /* what this frame held is counted, never hidden */
        return;
    }
    panelmsg_seq++;
    panelmsg_sent_ms = now;
}
#ifdef PANELMSG_TICK
/* Tick mode: what this one tick changed (the debounced buttons and keys, the encoders' steps) is read around the HAL's
 * own tick, in the interrupt the hooks would run in. One tick ends at most one scan frame, so its changes were seen in
 * the same scan: they are queued buttons, then keys, then encoders, with that one time (read once, after the tick). (The main loop takes
 * steps under the lock, never inside this, and doesn't run while this does, so panelmsg_on can't change in between.)
 * Nobody listening: two byte reads and two branches around the HAL's tick. The tick is called in one place only, so
 * the compiler can inline it into the ISR as it does without the module. What runs only while an app listens is in two
 * functions of its own, outside the ISR's code, so the ISR keeps its size, and a maker's own check of the ISR's code
 * counts what it counted before. A scan ISR that sets PANELMSG_TICK_ATTR (one that runs from RAM) gets those two under
 * the same attribute. */
#ifdef PANELMSG_TICK_ATTR
#define PANELMSG__LISTEN PANELMSG_TICK_ATTR
#else
#define PANELMSG_TICK_ATTR
#define PANELMSG__LISTEN __attribute__((noinline))
#endif
struct panelmsg__before {                       /* what the tick starts from (on the ISR's stack, written only while listening) */
    uint32_t b, k;
    int16_t st[FM1_NENC];
};
static PANELMSG__LISTEN void panelmsg__take(struct panelmsg__before *s)
{
    uint32_t i;
    s->b = fm1_in.buttons;
    s->k = fm1_in.notes;
    for (i = 0; i < FM1_NENC; i++)
        s->st[i] = fm1_in.enc_steps[i];
}
static PANELMSG__LISTEN void panelmsg__changed(const struct panelmsg__before *s)
{
    uint32_t d, i, tk = PANELMSG_NOW();
    for (d = s->b ^ fm1_in.buttons, i = 0; d; d >>= 1, i++)
        if (d & 1u)
            panelmsg_isr_edge(i, (fm1_in.buttons >> i) & 1u, tk);
    for (d = s->k ^ fm1_in.notes, i = 0; d; d >>= 1, i++)
        if (d & 1u)
            panelmsg_isr_edge(14u + i, (fm1_in.notes >> i) & 1u, tk);
    for (i = 0; i < FM1_NENC; i++)
        if (fm1_in.enc_steps[i] != s->st[i])
            panelmsg_isr_step(i, PANELMSG__S16(fm1_in.enc_steps[i] - s->st[i]), tk);
}
static PANELMSG_TICK_ATTR void panelmsg_tick(void)
{
    struct panelmsg__before s;
    if (panelmsg_on)
        panelmsg__take(&s);
    fm1_input_tick();
    if (panelmsg_on)                            /* (read again, though it can't have changed: so the compiler keeps one */
        panelmsg__changed(&s);                  /* call of the tick and doesn't copy it into both branches) */
}
#endif
#endif

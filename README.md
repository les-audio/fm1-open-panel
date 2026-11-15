# Open Panel for the FM-1

Open Panel is a small C module for FM-1 firmwares. When an app on the computer asks over USB MIDI, the firmware tells
it which firmware it is and what is being played on the panel: each button and key pressed and released, and each
knob turned, with the time it happened. Any app may read it. Les's FM-1 jam (https://les.audio/jam) reads it.

This repository holds the module as it ships, and the change that adds it to three firmwares, as in the jam builds:
SLOOP 2.8.5, Skiff 2.6 and Carnac OS 0.9.6.

| Path | What it is |
|---|---|
| `src/panelmsg.c`, `src/panelmsg.h` | The module, byte for byte the files in all three builds |
| `firmwares/<firmware>/` | A patch against the maker's release tag, the build's `MODIFIED.md`, and a README naming the tag and commit |

| File | sha256 |
|---|---|
| `src/panelmsg.c` | `db989bff8f349bf1087cd042ad03868393935305359d63ec5d72f5efa33b3368` |
| `src/panelmsg.h` | `62612ea4bceb697bc060a52f8c4b37449ae81de3bfe8dea1da144da1678797f4` |

## What it sends, and when

- **Nothing until an app says hello.** It answers only the computer the FM-1 is plugged into by USB, and only after
  that computer sends HELLO.
- **Then, as SysEx** (`F0 00 03 0C 50 4D <command> ... F7`):
  - IDENTITY: the firmware's name and version, as its build sets them, and the platform, `felucca-hal`;
  - EVENTS: each press and release of a button (ids 0 to 13) or key (14 to 40), and each knob turn (48 to 54), in the
    order the panel scan reported them, each with its time in the FM-1's audio frames (IDENTITY gives the unit:
    44,117.647 frames a second on an FM-1 as it comes), up to 8 a message;
  - HELD: what is held down and each knob's running total. It comes first in a session, is due every 500 ms after
    that, and follows anything the module had to drop, with the count of what it dropped. Every message carries a
    sequence number, so one lost on the way shows as a gap.
- **It never waits.** It sends only into an empty SysEx out queue, at most 125 messages a second.
- **It stops** 5 s after the app's last HELLO (an app repeats it about every 2 s), at BYE, on a new USB connection,
  when a firmware update starts, and when the panel is recalibrated (HARDWARE CALIBRATION).
- **It writes nothing to flash and keeps no log.** What it holds is in RAM only.
- **Idle cost.** With nobody listening, it adds two one-byte reads and two branches to each panel scan (10,000 a
  second), and once a main-loop pass it checks the USB connection and looks at the SysEx the computer sent for a
  HELLO.

## What it adds to a firmware

- The module's two files, and a build switch (below).
- In the panel scan interrupt, `panelmsg_tick()` in place of the HAL's `fm1_input_tick()`: it runs the HAL's tick and
  reads what it changed. Carnac OS reads the HAL's changes the same way in its own interrupt, so X0X's HAL is
  unchanged.
- In the main loop, `panelmsg_poll()` just before the updater's `ota_service()`, and `panelmsg_update()` where the
  update session starts.
- The firmware's name and version, which IDENTITY sends.
- The build script passes the switch, `BUILDING.md` lists it (SLOOP, Skiff), and `LICENSING.md` gets a row for Open
  Panel.
- Skiff only: while an app listens, `usb.c` keeps a USB MIDI packet the computer hasn't taken yet, where it would
  otherwise drop it after 20 ms. Without that, messages were dropped there without being counted. Its browser
  emulator gets one stand-in line.
- Carnac OS only: its installer page and `make_site.py` accept the version `0.9.6+`.

## What it costs

Each build with Open Panel, against the same source built with it switched off (which gives the maker's own file,
below). RAM is `.data` + `.bss` as the build reports it. All three have the FM-1's 581,564 B app slot.

| Firmware | App image | RAM | Slot left |
|---|---|---|---|
| SLOOP 2.8.5 | 574,744 B (+2,924) | 59,932 B of 98,304 (+592) | 6,820 B |
| Skiff 2.6 | 580,088 B (+3,068) | 86,808 B of 94,208 (+592) | 1,476 B |
| Carnac OS 0.9.6 | 567,212 B (+3,120) | 73,548 B of 98,304 (+576) | 14,352 B |

## Switching it on and off

Each firmware has a build switch. Switched off, the module is not compiled in. None of the three adds a menu setting:
built in, the module stays silent until an app says hello.

| Firmware | Switch | Default | What "off" gives |
|---|---|---|---|
| SLOOP 2.8.5 | `FELUCCA_OPEN_PANEL=0` or `1` in the build's environment (it needs `FELUCCA_OTA`, which is on) | on | The maker's `sloop-2.8.5.fwsc`, byte for byte (sha256 `b0446eff…`), with the compiler's date (`__DATE__`, shown on ABOUT) set to the maker's build day, Nov 4 2026 |
| Skiff 2.6 | `FELUCCA_OPEN_PANEL=0` or `1`, the FM-1 build only (an SMK-37 build leaves it out) | on | The maker's `skiff-2.6.fwsc`, byte for byte (sha256 `c5b97c5c…`), with the compiler's date set to the maker's build day, Nov 12 2026 |
| Carnac OS 0.9.6 | `--open-panel` to `build_fm1.py`, which then needs a version with a suffix (`0.9.6+`) | off | With `--release 0.9.6`, the maker's `carnac-0.9.6.fwsc`, byte for byte (sha256 `6d81a8d1…`) |

Each was measured by building the jam build's source with the switch off and comparing with the file in the maker's
GitHub release.

What each build sends as its name and version: SLOOP `SLOOP` and `SLOOP 2.8.5`; Skiff `Skiff` and `v2.6`; Carnac OS
`CARNAC OS` and `0.9.6+`.

## Building

All three build with the JieLi Linux toolchain and the JieLi AC79 SDK, set up as the maker's own build documentation
says. Each `MODIFIED.md` lists the environment its build used. In the commands below, `OP` is this repository's
folder.

SLOOP 2.8.5, to `build/felucca.fwsc`:

```sh
git clone https://github.com/isod89/sloop-fm1 && cd sloop-fm1
git checkout v2.8.5
git apply "$OP/firmwares/sloop-2.8.5/sloop-2.8.5-open-panel.patch"
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" firmware/src/
./build.sh
```

Skiff 2.6, to `build/skiff-2.6.fwsc`:

```sh
git clone https://github.com/illuminus5/skiff && cd skiff
git checkout v2.6
git apply "$OP/firmwares/skiff-2.6/skiff-2.6-open-panel.patch"
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" firmware/src/
./build.sh --release 2.6
```

Carnac OS 0.9.6, to `build/out/synth.fwsc` (X0X's tree needs LF line endings, as Carnac's README says):

```sh
git clone https://github.com/OwenKirby/carnac-os && cd carnac-os
git checkout v0.9.6 && git submodule update --init
git apply "$OP/firmwares/carnac-0.9.6/carnac-0.9.6-open-panel.patch"
mkdir -p src/hardware/openpanel
cp "$OP/src/panelmsg.c" "$OP/src/panelmsg.h" src/hardware/openpanel/
python3 src/hardware/build_fm1.py --x0x x0x-firmware --out build/out --release 0.9.6+ --open-panel
```

## The message format

The opening comment of `src/panelmsg.c` describes every message byte by byte, and the rules the module keeps. The
opening comment of `src/panelmsg.h` describes the scan side and how a firmware hooks it in. To add Open Panel to
another firmware, those two comments say what it needs, and the three patches are worked examples. (The comments also
mention a SPEC.md. It is not part of this repository.)

## Licences

- **The module** (`src/`) is MIT OR MPL-2.0, at your option, Copyright (c) 2026 Bitbazooka LLC: `LICENSE-MIT`,
  `LICENSE-MPL-2.0`.
- **`firmwares/`** changes GPL-3.0-only code, so it is GPL-3.0-only: `firmwares/LICENSE`. Each firmware stays under its
  maker's licence. Its `LICENSING.md` covers its own third-party parts, and the patch adds Open Panel's row there.

## Credits

- SLOOP by isod89, on Felucca by Hügelton Instruments: https://github.com/isod89/sloop-fm1
- Skiff by illuminus5, a fork of Felucca by Hügelton Instruments: https://github.com/illuminus5/skiff
- Carnac OS by OrbVorgis, https://github.com/OwenKirby/carnac-os, on X0X by Charles Vestal,
  https://github.com/charlesvestal/fm1-x0x

Questions about this repository: open an issue here.

# Modified version

Modified by Bitbazooka LLC on 2026-11-13: adds Open Panel (firmware/src/panelmsg.c, panelmsg.h; MIT OR MPL-2.0).

This is Skiff from https://github.com/illuminus5/skiff at commit 0ea36820a548dadcb67d9ed29e03e80b32cf6034 (v2.6), with that change. The maker's LICENSE is unchanged; LICENSING.md adds one row, for Open Panel.

## Files changed

- BUILDING.md (changed)
- LICENSING.md (changed)
- firmware/src/felucca.c (changed)
- firmware/src/main.c (changed)
- firmware/src/panelmsg.c (added)
- firmware/src/panelmsg.h (added)
- firmware/src/usb.c (changed)
- tools/build.py (changed)
- web/emu/felucca_web.c (changed)

## Build

```
./build.sh --release 2.6
```

The package is build/skiff-2.6.fwsc. Built with Debian 12 (Python 3.11.2, Pillow 12.3.0, fontTools 4.61.1, numpy 2.3.5), the JieLi Linux toolchain 20260730.1 and the JieLi AC79 SDK (BUILDING.md); the compiler's build date (__DATE__, on ABOUT) was Nov 13 2026.

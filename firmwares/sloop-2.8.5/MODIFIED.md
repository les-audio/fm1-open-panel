# Modified version

Modified by Bitbazooka LLC on 2026-11-13: adds Open Panel (firmware/src/panelmsg.c, panelmsg.h; MIT OR MPL-2.0).

This is SLOOP from https://github.com/isod89/sloop-fm1 at commit bac9c05ea7627449405aa10e48da21d75b6c8c56 (v2.8.5), with that change. The maker's LICENSE is unchanged; LICENSING.md adds one row, for Open Panel.

Not included here: assets/icons.png (Hügelton Instruments, all rights reserved, see LICENSING.md). Get it from SLOOP's repository at the same commit, https://github.com/isod89/sloop-fm1/raw/bac9c05ea7627449405aa10e48da21d75b6c8c56/assets/icons.png, and put it back at assets/icons.png before building (docs/panel.jpg, which LICENSING.md also names, is not in SLOOP's tree at that commit).

## Files changed

- BUILDING.md (changed)
- LICENSING.md (changed)
- firmware/src/felucca.c (changed)
- firmware/src/main.c (changed)
- firmware/src/panelmsg.c (added)
- firmware/src/panelmsg.h (added)
- tools/build.py (changed)

## Build

```
./build.sh
```

The package is build/felucca.fwsc. Built with Debian 12 (Python 3.11.2, Pillow 9.4.0, fontTools 4.38.0), the JieLi Linux toolchain 20260730.1 and the JieLi AC79 SDK (BUILDING.md); the compiler's build date (__DATE__, on ABOUT) was Nov 13 2026.

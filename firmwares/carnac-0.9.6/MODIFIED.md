# Modified version

Modified by Bitbazooka LLC on 2026-11-14: adds Open Panel (src/hardware/openpanel/panelmsg.c, panelmsg.h; MIT OR MPL-2.0).

This is Carnac OS by OrbVorgis, from https://github.com/OwenKirby/carnac-os at commit 55cf5b5391951c3393972c83b937e8af344c1ddd (v0.9.6), with that change. It runs on X0X by Charles Vestal, https://github.com/charlesvestal/fm1-x0x, in x0x-firmware/ at commit 5048230b86254581d991121916ede3de0d0c91f6, unchanged. X0X is a fork of Felucca by Leo Kuroshita, Hügelton Instruments, https://github.com/hugelton/Felucca. The makers' LICENSE files are unchanged; LICENSING.md adds one row, for Open Panel.

## Files changed

- LICENSING.md (changed)
- src/hardware/build_fm1.py (changed)
- src/hardware/openpanel/panelmsg.c (added)
- src/hardware/openpanel/panelmsg.h (added)
- src/hardware/synth_main_fm1.c (changed)
- web/site/installer.html (changed)
- web/site/make_site.py (changed)

Nothing in x0x-firmware/ is changed.

## Build

```
python3 src/hardware/build_fm1.py --x0x x0x-firmware --out build/out --release 0.9.6+ --open-panel
```

The package is build/out/synth.fwsc. Without --open-panel, and with --release 0.9.6, the same tree builds Carnac OS 0.9.6 as its maker published it, byte for byte (sha256 6d81a8d1186fecc8c4e8be082c163f5cc3d2a3286b70f66e42b4b941e604f1b2).

Built in a linux/amd64 Docker container, Debian 12 (Python 3.11.2), with the JieLi Linux toolchain 20260730.1 at /opt/jieli/toolchain and the JieLi AC79 SDK (tag AC79NN_SDK_V1.2.1_2023-12-13) at /opt/ac79, from the top of this tree, with JIELI_TOOLCHAIN=/opt/jieli/toolchain AC79_SDK=/opt/ac79 JIELI_DOCKER=0 SOURCE_DATE_EPOCH=1761868800.

The installer page for this package is made with web/site/make_site.py, as the maker makes theirs. The changes in web/site let it take the version 0.9.6+: make_site.py accepts a trailing "+", and installer.html's version compare reads 0.9.6+ as just after 0.9.6.

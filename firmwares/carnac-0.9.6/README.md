# Carnac OS 0.9.6 with Open Panel

This is the first build of this release with Open Panel (module v5), as first published here on 2026-11-15. Les's
current build of it carries later changes too: its source and note are linked from the table in the top README.

`carnac-0.9.6-open-panel.patch` applies to Carnac OS's tag `v0.9.6`, commit
`55cf5b5391951c3393972c83b937e8af344c1ddd`, in https://github.com/OwenKirby/carnac-os. Its `x0x-firmware` submodule
stays at X0X's commit `5048230b86254581d991121916ede3de0d0c91f6` (https://github.com/charlesvestal/fm1-x0x): the patch
changes nothing in it.

With the patch applied and `src/panelmsg.c` and `src/panelmsg.h` copied to `src/hardware/openpanel/`, the tree matches
the jam build's source tarball, `carnac-0.9.6-open-panel.tar.gz` (sha256
`10d2d881a118abac04dfa86ee34c5798ccdc70474c579aceea4df5f3ec55f926`), file for file.

`MODIFIED.md` is that tarball's notice of what changed. The patch adds it too.

`web/site/installer.html` has Windows line endings in Carnac's tree, and so do its lines in the patch: keep them as
they are (this repository's `.gitattributes` does).

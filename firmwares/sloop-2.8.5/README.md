# SLOOP 2.8.5 with Open Panel

This is the first build of this release with Open Panel (module v5), as first published here on 2026-11-15. Les's
current build of it carries later changes too: its source and note are linked from the table in the top README.

`sloop-2.8.5-open-panel.patch` applies to SLOOP's tag `v2.8.5`, commit `bac9c05ea7627449405aa10e48da21d75b6c8c56`,
in https://github.com/isod89/sloop-fm1.

With the patch applied and `src/panelmsg.c` and `src/panelmsg.h` copied to `firmware/src/`, the tree matches the jam
build's source tarball, `sloop-2.8.5-open-panel.tar.gz` (sha256
`f98019f04b1d1cc5b6107f6877d178f5feb5791f6820935bd6dafc7f47c6cd47`), file for file. That tarball leaves out
`assets/icons.png`, which a clone of SLOOP already has.

`MODIFIED.md` is that tarball's notice of what changed. The patch adds it too.

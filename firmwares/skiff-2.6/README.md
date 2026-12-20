# Skiff 2.6 with Open Panel

This is the first build of this release with Open Panel (module v5), as first published here on 2026-11-15. Les's
current build of it carries later changes too: its source and note are linked from the table in the top README.

`skiff-2.6-open-panel.patch` applies to Skiff's tag `v2.6`, commit `0ea36820a548dadcb67d9ed29e03e80b32cf6034`, in
https://github.com/illuminus5/skiff.

With the patch applied and `src/panelmsg.c` and `src/panelmsg.h` copied to `firmware/src/`, the tree matches the jam
build's source tarball, `skiff-2.6-open-panel.tar.gz` (sha256
`8bf4be18c9eee92020a250383cc1352d5cea840805293614236a87dd63ea8e5d`), file for file.

`MODIFIED.md` is that tarball's notice of what changed. The patch adds it too.

# Source sync status

## Current GitHub state

The `yhana` branch now includes the extracted Android project codebase. To avoid losing the existing source while direct binary transfer is unavailable, its starting tree is reused from `yhana-license-diagnostics` commit `1387de5a69b1924397fea9e0fea60fbc3b1bf57c`. The archive's `isLogin = true` setting has been incorporated.

The **user-uploaded** archive is `YHANA_Phase1-3_No_AI_Comments_Full.zip`, SHA-256 `cc3d8d547b554b8b12120b03fa4446a4c10fe3658f36a8943466d8a89fc6dd76`. It has 638 files rooted under `YHANA/`. Of 657 original baseline files, 593 blob contents have a matching Git blob in the archive by abbreviated SHA comparison, but this is **not an exact archive synchronization**.

## What remains

Import every directory and file from the user's uploaded ZIP into this branch (without retaining the `YHANA/` wrapper) and remove files absent from the ZIP, except intentionally preserved project-handoff documents and KESTREL source reference. Audit differences in original Phase 1–3 code before building.

The original uploaded archive and original KESTREL ZIP were not overwritten. The repository still carries the KESTREL archive alongside the extracted YHANA source.

## Required constraints

- Do not write any new source code comments.
- Do not rebrand SHAI or change its production panel.
- Retain `isLogin = true` as in the uploaded project archive.
- Android GLES UI with original KESTREL custom widget fidelity, no false measured-FPS claims.
- Check asset redistribution rights before public distribution.

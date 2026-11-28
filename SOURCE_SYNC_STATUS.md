# Verified YHANA source sync

## Status: source code synchronized

Source of truth: user-uploaded `YHANA_Phase1-3_No_AI_Comments_Full.zip`, SHA-256 `cc3d8d547b554b8b12120b03fa4446a4c10fe3658f36a8943466d8a89fc6dd76`.

- **638 original source files** extracted from the archive's `YHANA/` wrapper into the repository root.
- **39 changed files, 5 added files and 24 removed files** applied relative to the existing `feat/lite-sakuga-vfx` Git source baseline.
- Original source blob contents and all seven top-level directory trees verified with Git SHA values.
- Existing executable shell-script modes retained, and the added VFX test runner made executable.

| Source folder | Verified Git tree SHA |
|---|---|
| `artifacts/` | `3bcaf647a6683544f9e11df44751f8e7164c4c02` |
| `docs/` | `7eebe346533ef672d89a738fd38507c4f3ec0681` |
| `server/` | `e9df6eb34c28c24b7aeecfe662ebb04e7646762e` |
| `src/` | `44663d8884e11f8bd7c8d0cea21ba82fcc9b3985` |
| `tests/` | `686599c4f89471dc628e4598c5633679f5624794` |
| `third_party/` | `98ec52ebe9dcdec0927b80fd65d0064560044ead` |
| `tools/` | `41d7a01d254f6340d106588e9fd1b11fd98bd812` |

The initial source import preserved the following five additional repository files beyond the 638 uploaded YHANA source files:

- `@imguisource_bot.zip` — the user's original KESTREL source reference
- `README.md`, `PORTING_CONTEXT.md`, `SOURCE_IMPORT.md`, `SOURCE_SYNC_STATUS.md` — development handoff

The subsequent Android UI adaptation adds a separate `preview/` project. Its source and validation are described in `preview/README.md`.

`src/main/jni/Security/LicenseRuntime.h` is confirmed as `isLogin = true` (blob `a7c8f4f6197e1aea33cb1d03f920dc52e65e49de`).

This verification is about uploaded source fidelity, **not** Android runtime compilation or device FPS. No new source comments were added. SHAI branding and production authentication were not edited as part of the source import.

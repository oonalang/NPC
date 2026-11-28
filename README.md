# YHANA — KESTREL Native Android UI

This branch is the clean workspace for reusing the original KESTREL Dear ImGui menu in a standalone Android UI preview.

**Current state:** Handoff initialized. Original KESTREL files have not yet been imported into this branch, and no Android binary has been built. Do not treat this as a completed port.

Read [PORTING_CONTEXT.md](PORTING_CONTEXT.md) and [SOURCE_IMPORT.md](SOURCE_IMPORT.md) before changing code.

## Design contract

- Use the original KESTREL layout, custom widgets, navigation, animations, fonts, and visual structure. Do not replace them with approximate lookalikes.
- Android native platform backend plus OpenGL ES 3.x rendering backend. No Win32 runtime, DirectX emulation, or unnecessary intermediate renderer.
- Theme: YHANA branding, dark charcoal base, purple accent, restrained silent anime-style effects. Optimize for landscape touch devices.
- Retain original UI rendering behavior as far as supported. Adapt only platform-specific interfaces and inputs.
- No new source comments. Retain required third-party copyright/license notices.
- Standalone preview and local demonstrator controls only. Do not integrate game hooks or alter SHAI licensing/authentication.
- Profile on a physical Android device before claiming FPS or performance improvements.

## Source of truth

The uploaded archive is `@imguisource_bot.zip`, SHA-256 `0bd6f0f3320ad2c33bebeabfd80d9e7aabf3b051a79e43491fa8fd57c2ecd960`. It contains 447 files under `kestrel/`. The original Windows project is not an Android application.

The original branch used as the rollback/reference point is `yhana-license-diagnostics` at `1387de5a69b1924397fea9e0fea60fbc3b1bf57c`. Other branches were not modified.

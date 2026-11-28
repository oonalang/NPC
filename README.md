# YHANA

Android C++ / JNI + Dear ImGui project.

This branch contains the **extracted source directories and build files**, not just an archive. The committed source tree is restored from the existing `yhana-license-diagnostics` reference branch, with `Security/LicenseRuntime.h` updated to match the uploaded full archive's `isLogin = true`.

**Source fidelity:** The restored baseline is not yet an exact file-for-file import of the uploaded `YHANA_Phase1-3_No_AI_Comments_Full.zip`. Some Phase 1–3 UI files and comment cleanup in that ZIP differ from the reference branch. See `SOURCE_SYNC_STATUS.md`. Do not mark the imported files as a verified mirror of the uploaded archive.

## Layout

- `src/`: Android application, native ImGui renderer and C++ sources.
- `build.gradle`, `settings.gradle`, `gradle.properties`: Android build configuration.
- `docs/`, `tests/`, `tools/`: project notes, checks and scripts.
- `server/`: existing reference branch server materials. SHAI licensing service was not modified.
- `@imguisource_bot.zip`: original KESTREL reference archive, uploaded separately.
- `PORTING_CONTEXT.md`: compact YHANA x KESTREL porting handoff.

## Direction

Retain the original KESTREL Dear ImGui layout, widgets and animations for a native Android/OpenGL ES standalone UI preview. No live game-process integration in this port. Theme: dark charcoal / purple with silent lightweight VFX.

No newly written source comments. Preserve required third-party notices.

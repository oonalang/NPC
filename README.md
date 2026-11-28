# YHANA — Phase 1–3 source

This `yhana` branch contains the **extracted YHANA source code**, not an archive-only upload. Source directories are at repository root (the original `YHANA/` ZIP wrapper is removed).

## Source verified

Upload: `YHANA_Phase1-3_No_AI_Comments_Full.zip`  
SHA-256: `cc3d8d547b554b8b12120b03fa4446a4c10fe3658f36a8943466d8a89fc6dd76`  
Source files: **638**.

All seven top-level source directory Git tree hashes were verified against an independent local extraction of the ZIP. Root-level original source blobs also match. Existing executable shell-script modes are retained, including the new VFX test runner.

The branch also retains `@imguisource_bot.zip` as the **original KESTREL reference archive** and four short handoff documents: `README.md`, `PORTING_CONTEXT.md`, `SOURCE_IMPORT.md` and `SOURCE_SYNC_STATUS.md`. The KESTREL archive is not a substitute for the extracted YHANA source.

## Main project

- `src/` — Android app, JNI and ImGui C++ codebase
- `build.gradle` — Android Gradle build
- `third_party/`, `tests/`, `tools/` — dependencies, tests and tools
- `docs/`, `server/`, `artifacts/` — original supporting materials

## Confirmed build setting

`src/main/jni/Security/LicenseRuntime.h` has `inline constexpr bool isLogin = true;` as in the uploaded ZIP.

## Android UI preview

`preview/` contains the native Android KESTREL UI adaptation. It reuses the original ImGui GUI/widgets/layout/animation source with a small Java surface/input host, GLES3 rendering, YHANA's charcoal/violet palette and silent effects. Controls use local demonstration state.

Build with `gradle -p preview assembleDebug`. See [preview build and validation notes](preview/README.md) for the required SDK/NDK versions, rendering limits, controls, source notices and host tests.

Do not add source comments. Do not rebrand or modify SHAI's licensing panel or production authentication. Device FPS and Android interaction validation remain pending.

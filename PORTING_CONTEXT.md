# Compact context — YHANA x KESTREL Android UI

## Intent

The user wants the original **KESTREL Dear ImGui** visual/menu source reused directly in YHANA's standalone Android preview, not a screen-by-screen recreation. Target native Android + EGL/OpenGL ES 3.x; don't emulate DirectX or rewrite working ImGui widgets unnecessarily.

## Repository / branch

GitHub: `oonalang/NPC`, branch `yhana`.

Exact YHANA source imported from uploaded `YHANA_Phase1-3_No_AI_Comments_Full.zip`. Its SHA-256 is `cc3d8d547b554b8b12120b03fa4446a4c10fe3658f36a8943466d8a89fc6dd76`. The 638 source files are extracted at repository root. All seven source-directory Git trees match a separate local extraction; see `SOURCE_SYNC_STATUS.md`.

Original KESTREL archive: `@imguisource_bot.zip` in the repository root, separate from the live code tree. Preserve source architecture and licenses. `yhana-license-diagnostics` stays available as rollback context.

## Nonnegotiable user preferences

- **Zero newly written code comments.** Preserve required third-party license headers/notices only.
- Original KESTREL UI structure, custom widgets, rail/sidebar, tabs, cards, animations, fonts and sizes wherever platform-compatible; no screenshot approximation.
- Dark charcoal surfaces with violet/purple YHANA accents, silent VFX and touch-friendly responsive landscape scaling.
- Optimize for device FPS; avoid unnecessary effects, excessive FBOs, per-frame texture/font rebuilding, draw calls and allocations. Report only measured benchmarks.
- `isLogin = true` in `src/main/jni/Security/LicenseRuntime.h`; retain user's uploaded source setting.
- SHAI branding and production licensing service remain untouched. Do not bypass authentication.
- Current scope: **standalone local UI demonstration only**, not gameplay-process hook integration.
- Do not redistribute game/backdrop/model assets without reviewing `kestrel/assets/CREDITS.txt` and relevant licenses.

## KESTREL source map (inside archive)

- `kestrel/framework/app/gui.{h,cpp}` — original GUI flow
- `kestrel/framework/helpers/widgets.{h,cpp}` — original custom controls
- `kestrel/framework/helpers/rail.{h,cpp}` — sidebar navigation
- `kestrel/framework/helpers/dropdown.{h,cpp}` — dropdowns
- `kestrel/framework/helpers/color_picker.{h,cpp}` — picker
- `kestrel/framework/theme/{anim,layout,colors,config}.h` — theme, geometry and transitions
- `kestrel/framework/core/{device,window,texture,model_renderer}.cpp` — replace/adapt Win32/DirectX dependencies
- `kestrel/thirdparty/imgui/` — bundled Dear ImGui and backends
- `kestrel/framework/data/fonts/` — font assets and license notices

## Android conversion plan

1. Review KESTREL's licenses/assets; import redistributable original UI source preserving structure.
2. Isolate desktop renderer and platform functions, map graphics to EGL/OpenGL ES 3 via Android-compatible ImGui backends.
3. Implement Android lifecycle, touch, rotation, DPI/insets and GL context-loss handling.
4. Keep original KESTREL widget/layout logic, skin it violet, preserve silent lightweight transitions.
5. Connect only local demonstration state, not live game or licensing integrations.
6. Build arm64-v8a standalone Android UI and verify widget behavior on a device; profile real frame time and report grounded results.

## Current state

YHANA source import into Git is verified and complete. `preview/` now contains the standalone native KESTREL menu adaptation, with the original ImGui framework and matching GLES3 backend. See `preview/README.md` for build commands, resource budgets, local controls and validation. Android device interaction and low-end FPS measurements remain pending.

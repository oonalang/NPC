# YHANA x KESTREL — Porting Context

## User requirements

Original KESTREL Dear ImGui widget/layout/navigation system in a native Android standalone preview. Keep the KESTREL visual organization, replace only Win32/DirectX 11 dependencies needed for Android + EGL/OpenGL ES 3, recolor to YHANA purple/charcoal, touch input, responsive landscape sizing, and retain silent lightweight effects. Do not rewrite widgets into approximations. No new source comments. Do not change SHAI licensing panel or production authentication.

## Source and branches

Repository: `oonalang/NPC`
Working branch: `yhana`
Reference baseline: `yhana-license-diagnostics` at `1387de5a69b1924397fea9e0fea60fbc3b1bf57c`
Original KESTREL archive: `@imguisource_bot.zip` in repository root.
User's complete YHANA source ZIP: `YHANA_Phase1-3_No_AI_Comments_Full.zip`, SHA256 `cc3d8d547b554b8b12120b03fa4446a4c10fe3658f36a8943466d8a89fc6dd76` (not committed as ZIP).

## Source import status

The branch includes the Android codebase restored from the existing reference Git tree and a verified `isLogin = true` setting. This is **not yet a file-exact import** of the newly uploaded YHANA ZIP; see `SOURCE_SYNC_STATUS.md`.

## KESTREL map

- `kestrel/framework/app/gui.{h,cpp}`: original menu.
- `kestrel/framework/helpers/widgets.{h,cpp}`, `rail`, `dropdown`, `color_picker`: original widgets.
- `kestrel/framework/theme/{anim,layout,colors,config}.h`: theme, transitions and layout.
- `kestrel/framework/core/{device,window,texture,model_renderer}.cpp`: desktop-dependent integration.
- `kestrel/thirdparty/imgui/`: ImGui source/backends.
- `kestrel/framework/data/fonts/`: fonts with license notices.
- `kestrel/assets/CREDITS.txt`: rights/distribution restrictions.

## Plan

1. Fully synchronize source tree with the user-uploaded YHANA ZIP.
2. Extract and review the original KESTREL archive; do not include nonredistributable game assets in a public release.
3. Establish Android NDK/EGL/GLES renderer and ImGui Android backend with context-loss handling.
4. Bridge the original KESTREL GUI flow to the Android lifecycle and touch input.
5. Preserve original custom widgets and animations, recolor and adapt DPI/landscape.
6. Avoid unnecessary offscreen effects, per-frame allocation and texture loading.
7. Build arm64 Android preview and profile on real hardware; never claim tested FPS without measurements.

## Scope

Only UI preview and local demonstrator controls. No live game-process hooks or bypasses. SHAI remains untouched.

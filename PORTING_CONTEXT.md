# YHANA Android Port — Compact Handoff

## User intent

Replace the previous recreated YHANA/Kestrel preview with the **actual KESTREL ImGui UI**, minimizing rewriting to preserve visual fidelity and reduce rendering overhead. The previous Phase 4 UI recreation is no longer the desired foundation. The user explicitly dislikes source comments.

## Target

Repository: `oonalang/NPC`
Branch: `yhana`
Unmodified rollback reference: `yhana-license-diagnostics` at `1387de5a69b1924397fea9e0fea60fbc3b1bf57c`
Primary source: uploaded `@imguisource_bot.zip` (extracts to `kestrel/`).
Source ZIP SHA-256: `0bd6f0f3320ad2c33bebeabfd80d9e7aabf3b051a79e43491fa8fd57c2ecd960`

## Nonnegotiable requirements

1. Preserve original KESTREL UI structure, styling geometry, rail/sidebar, tabs, cards, interactive widgets and transitions instead of replicating them from screenshots.
2. Adapt desktop-only interfaces for native Android + OpenGL ES 3; landscape, touch-first, sensible DPI/scaling.
3. Rebrand UI as YHANA using dark charcoal and violet/purple accents. Keep effects silent and lightweight.
4. No newly written source comments. Required existing legal/license notices stay intact.
5. Do not modify SHAI's name, panel, or production licensing/authentication. Do not bypass authorization.
6. The target here is a **standalone demonstrator UI**, not live game-process integration. Keep control state local.
7. Exclude third-party game assets with nonredistribution notices from a public commit and release.
8. No FPS pass claims absent real-device measurements. Track frame time, draw calls, allocations and effects cost.

## Original source map — verified in archive

- `kestrel/framework/main.cpp`: Win32 + DirectX 11 host. Replace, not reuse unchanged.
- `kestrel/framework/app/gui.{h,cpp}`: original menu app and flow.
- `kestrel/framework/helpers/widgets.{h,cpp}`: custom controls.
- `kestrel/framework/helpers/rail.{h,cpp}`: original navigation rail.
- `kestrel/framework/helpers/dropdown.{h,cpp}`: original dropdowns.
- `kestrel/framework/helpers/color_picker.{h,cpp}`: original picker.
- `kestrel/framework/helpers/draw.{h,cpp}`, `text_field`, `toast`, `icons`, `fonts`: visual helpers.
- `kestrel/framework/theme/anim.h`, `layout.h`, `colors.h`, `config.h`: animation/layout/theme.
- `kestrel/framework/pages/`: original page structure; use local preview state only.
- `kestrel/framework/core/device.cpp`, `window.cpp`, `texture.cpp`, `model_renderer.cpp`: platform/rendering boundaries; some are DirectX-specific.
- `kestrel/thirdparty/imgui/`: bundled Dear ImGui and Win32/DX11 backends. Use compatible Android/OpenGL ES backends.
- `kestrel/framework/data/fonts/`: Inter and Space Grotesk, with OFL text included.
- `kestrel/assets/CREDITS.txt`: explicit asset redistribution warnings.

## Technical plan

1. Verify and import original UI and permissibly distributable support files, preserving their organization; do not copy Valve-owned CS2 skins, backdrop, agent model, model textures or weapon silhouettes into the public repo.
2. Identify functions tied to Direct3D types in `gui`, `texture`, `model_renderer` and pages. Introduce narrow renderer/platform abstractions rather than rewriting KESTREL widgets.
3. Establish Android NDK build with `android_native_app_glue` or a minimal Java activity, `EGL` and `OpenGL ES 3`, and a matching ImGui Android + OpenGL 3 backend. Keep all OpenGL objects on the rendering thread and handle context loss.
4. Adapt input to touch, back navigation, screen insets, DPI, orientation changes and lifecycle. Preserve original widgets wherever possible.
5. Replace DirectX texture loading with `stb_image` or Android asset loading and GLES texture upload; skip unlicensed demo/game assets.
6. Wire original `gui::render` flow to new frame/renderer; retain original hierarchy. Change KESTREL branding and accent constants for YHANA.
7. Gate or reduce expensive effects for low-end devices. Avoid unnecessary FBOs, per-frame texture uploads and font rebuilds.
8. Compile for arm64-v8a; perform frame/render/layout testing on an actual Android device and record measured results.

## Explicitly not done

- No native Android port or APK has been built.
- No device FPS tests have been run.
- The 447 source archive entries have **not been uploaded to this branch** via the GitHub connector.
- The handoff is a task specification, not evidence of completed functionality.

## Acceptance criteria

A standalone Android landscape application builds, opens, and displays original KESTREL-derived navigation and widgets with YHANA purple branding, correct touch interaction, no missing licensed assets, no added source comments, and recorded device performance. SHAI is untouched.

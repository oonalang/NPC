# Custom crosshairs on optimized/SHAICOM

Open **Trigger → Crosshair** and enable **Crosshair**. Its controls appear only while enabled. Triggerbot itself can remain off.

Choose **Dot**, **Cross**, **Circle**, **Circle + Cross** or **T-shape** from the style dropdown. The panel includes a live preview in the existing Comic visual style.

| Control | Range / behavior |
| --- | --- |
| Size | Dot radius 1–12 px; other styles 1–32 px |
| Gap | 0–24 px for cross arms |
| Thickness | 1–8 px for non-dot styles |
| Center dot | Optional on non-dot styles, with independent 1–8 px radius |
| Color | Crosshair RGB picker |
| Outline | 0–5 px, with its own RGB picker when enabled |
| Opacity | 10–100% |
| Horizontal / vertical offsets | −100 to +100 px; positive moves right/down |
| Recenter | Clear both offsets while retaining the selected style |
| Reset crosshair | Restore the default white dot, black outline and all default geometry/color settings; keep the enable switch on |

The gameplay overlay uses the exact center of the current EGL display dimensions plus the configured offsets. It no longer depends on the trigger driver's last viewport sample. Resizing/rotation uses the current dimensions on the next rendered frame. Offsets calibrate the visual overlay; they do not change game aiming or target selection. The preview shows the selected shape centered inside its own canvas.

## Branch and panel

This port targets `oonalang/NPC`, branch `optimized/SHAICOM`, based on `977003ab2fef94b0a02f2e4f7e02dc040c19627c`. The earlier crosshair commit `712a43c` was applied to the separate `SHAICOM` branch. Only its crosshair rendering, settings and controls are ported here.

The optimized branch retains ETHNIR: native license requests use `https://ethnir.x10.mx/connect.php`; Java release requests use `https://ethnir.x10.mx/online-release.php`. The plain `SHAICOM` branch instead contains `https://shaii.x10.mx/connect` for native login. A screenshot does not prove which binary or endpoint was running. The login UI displays the panel's rejection reason, including a device-limit response; changing the visual controls does not clear registered devices or change account limits.

## Persistence and compatibility

Use the existing Save/Load configuration controls to retain the crosshair. Minimizing or reopening the menu keeps the current settings.

JSON and INI formats retain the existing `TriggerDot` keys for compatibility. New fields store enable state, shape, gap, thickness, offsets, optional center dot/radius and outline color. Legacy dot files load as Dot with their stored radius, color, opacity and outline, and defaults for the new fields. A legacy file with no enable key retains the current crosshair toggle. Loading the enable key changes only crosshair visibility, preserving triggerbot's enable/mode settings.

Malformed shapes fall back to Dot. Numeric geometry, colors and opacity are normalized to bounded finite values. Null draw-list pointers, invalid display sizes and nonfinite centers are rejected by the renderer.

## Implementation

The five shape renderer and geometry settings are adapted from SHAIII/OPTIMIZED's existing implementation, extended with configurable outline color and center-dot radius. No game offsets, hooks, assets or external dependencies were added. The original dot rendering entrypoints remain available as compatibility wrappers.

| File | Change |
| --- | --- |
| `src/main/jni/Trigger/TriggerDotStyle.h` | Shape enum, geometry/color settings and bounded normalization |
| `src/main/jni/Trigger/TriggerOverlay.h` | Five shape renderer, colored outlines, optional center dot and deterministic centering |
| `src/main/jni/Lite/Menu.h` | Conditional controls, live preview, recenter/reset and Comic widgets |
| `src/main/jni/Main.cpp` | Draw the selected crosshair style through the shared renderer |
| `src/main/jni/System/Core/SaveConfig.h` | JSON round trip, enable state and legacy dot loading |
| `src/main/jni/System/Core/ConfigManager.h` | INI compatibility and bounded crosshair field parsing |
| `tests/trigger_dot_style_test.cpp` | Geometry/color/nonfinite normalization coverage |
| `tests/crosshair_config_test.cpp` | Real JSON round trip, legacy loading, malformed data and trigger independence |
| `tests/crosshair_render_test.cpp` | Actual ImGui draw geometry, centering, colors/opacity and invalid input checks |
| `tests/lite_ui_test.cpp` | Touch controls, conditional settings, offsets, recenter/reset and layout regression checks |
| `tests/run-crosshair-tests.sh` | Sanitized feature test runner |
| Existing pickup and hitbox test runners | Link the existing trigger runtime for config fixtures that now persist crosshair visibility |

## Verification

- `tests/run-crosshair-tests.sh`: passed under AddressSanitizer and UndefinedBehaviorSanitizer. This covers five distinct shapes, five display sizes, centered geometry and offsets, color/opacity, optional center dots, disabled rendering, invalid inputs, JSON round trips, legacy files and malformed fields.
- `tests/run-lite-ui-tests.sh`: passed under AddressSanitizer and UndefinedBehaviorSanitizer. Crosshair touch controls, conditional settings, dropdown selection, recenter/reset, four layouts and minimize/reopen retention passed. Existing login, startup, navigation, touch routing, keyboard, dragging and layout fixtures passed. The unchanged idle page recorded zero ImGui allocations over 600 warm host frames.
- NDK r22 `aarch64-linux-android21-clang++ -std=c++17 -DIMGUI_DEFINE_MATH_OPERATORS -fsyntax-only tests/crosshair_render_test.cpp`: passed. This checks ARM64 compilation of the renderer fixture; it is not a full production-library build.
- `git diff HEAD --check`: passed. Static comparisons verified unchanged native authentication, signing root, Java release configuration, native build setup, optimized rendering and cache files. No new runtime code comments or generated binaries are included.

No physical Android device, installed APK, live game session or authenticated panel request was tested. The panel device-limit response has not been resolved or bypassed. Rebuild and distribute the optimized branch to use this port; an already installed binary is unaffected by a source commit.

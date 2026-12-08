# Custom crosshairs on SHAICOM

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
| Existing pickup, hitbox and launcher test runners | Link the existing trigger runtime for config fixtures that now persist crosshair visibility |

## Verification

- `tests/run-crosshair-tests.sh`: passed under AddressSanitizer/UndefinedBehaviorSanitizer. All five render styles are distinct; centering and offsets pass across five display sizes. Center dots, color/outline/opacity, disabled rendering and invalid dimensions/centers pass. Config round trips, legacy dot files, numeric bounds, malformed fields and independent trigger enable pass.
- `tests/run-lite-ui-tests.sh`: passed. New touch checks cover style selection, size/gap/thickness, center-dot sizing, offsets, recenter/reset, conditional controls, four layouts and minimization. Existing routing, startup, dragging, resizing, CP keypad and Auto Track checks pass. The existing idle page retains zero warm ImGui allocations across 600 host frames.
- `tests/run-launcher-tracking-tests.sh` and `tests/run-pickup-tests.sh`: passed after updating the config fixture linkage.
- NDK r22 ARM64 production build: passed.
- Android API 28 import audit: passed, with no missing strong imports or text relocations.

No physical Android device or live game session was attached. Rendering checks use real host ImGui draw lists and UI input fixtures, not Android device captures. EGL, authentication, bypass initialization, cosmetics, CP and launcher behavior were preserved. No runtime comments or generated binaries were committed.

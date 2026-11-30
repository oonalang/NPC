# SHAICOMOPT: conservative UI performance pass

Base: d081dd9424c876ded0e96088447b6a0b9f2005b0 (SHAICOM).
Scope: presentation-layer work only. No gameplay feature implementations, offsets, hook targets, signatures, configuration defaults, access-control behavior, graphics quality, or animation limits are changed.

## Changes

- Prepare the menu layout once per render instead of recomputing it before and inside Draw. Existing placement and touch handling are kept in Draw.
- Reuse rendered text boundaries and avoid a second glyph-width pass when lettering fits without scaling. Scaled text still uses the original width calculation.
- Combine the effect-pool count and first-free-slot search without changing its cap, ordering, seed generation, or rendering.
- Reformat the displayed license expiry only when its timestamp changes.
- Optional fixed-capacity CPU timing for menu construction and frame intervals, disabled in normal builds. No new threads or per-sample heap allocations; summary sorting happens once per five-second logging interval.

## Verification

Run the following on the build machine:

```sh
c++ -std=c++17 -O2 tests/ui_frame_metrics_test.cpp -o /tmp/ui-frame-metrics && /tmp/ui-frame-metrics
sh tests/run-comic-widget-tests.sh
sh tests/run-lite-ui-tests.sh
```

For GPU visual regression, use the existing GPU test switches. Compare original and optimized UI screenshots with identical input, display size, animation time, and theme. Test resize, drag, minimized restoration, login transitions, and keyboard interactions.

To enable profiling, pass SHAICOM_UI_PROFILE=1 to ndk-build (not a normal release setting). Read the Android log tag SHAICOM_UI_PROFILE. The rolling 240-sample window reports mean, p95 and p99 frame interval and menu CPU build time in milliseconds. Frame interval includes the wider application workload; menu CPU time does not measure GPU execution. Compare like-for-like runs on the same device under controlled thermal conditions. Do not treat average FPS or a single run as proof of improvement.

No benchmark, native build, or device test was executed in the editing environment. GPU resource lifetime, framebuffer operations, background file IO, and adaptive quality behavior are deliberately unchanged pending measured evidence.

# SHAI / SHAICOM renderer captures

The page, login, loading, portrait and keyboard captures were rendered by the compiled C++ `lite_ui::Draw` implementation used by `Main.cpp`. The host test uses Mesa OpenGL ES 3.2 and session fixtures for FPS, plan, expiry and service callbacks. The striped surface behind the panels verifies visible separation. The captures use the embedded Inter and Bangers fonts and manga eye artwork.

The integrated test suite checks all seven pages at six display sizes and three zoom settings. It covers navigation, clipping, touch ownership, transparent gutter pixels, chamfered corner pass-through, group movement and sizing, scroll gestures, dropdowns, text input, minimize and restore. The final renderer also passed ASan/UBSan and graphics-state restoration checks. Idle output measured 13,752 vertices, six draw lists and zero warm ImGui allocations across 600 frames. The shared font/art atlas is 1024 × 512 RGBA, or 2 MiB.

Run the CPU suite with `sh tests/run-lite-ui-tests.sh`. Run the GLES capture suite with `LITE_GPU_TEST=1 sh tests/run-lite-ui-tests.sh /tmp/shai-frames`, providing `EGL_INCLUDE_DIR` when the EGL/GLES headers are outside the system include path. The independent widget suite is `sh tests/run-comic-widget-tests.sh`.

The ARM64 native target compiled and linked with Android NDK r22 using `tools/build-lite.sh`, and `tools/verify-lite-library.sh` verified its three SHAI windows and SHAICOM branding within the existing 5 MiB library budget. No Android device or emulator was available for this validation. Installation, Android lifecycle transitions and physical touchscreen/GPU behavior require device testing.

The SKIN tab and interaction captures exercise the shared native renderer with host skin-service fixtures. Search typing, short halftone dot pulses and minimize/restore transitions are covered by the updated widget and integration suites. On-device feedback still requires confirmation.

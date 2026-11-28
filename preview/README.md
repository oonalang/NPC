# YHANA Android UI preview

Native Android arm64 preview of the supplied KESTREL Dear ImGui source. The app uses the original GUI flow, six pages, custom controls, rail, dropdowns, color picker, fonts and transitions with YHANA's charcoal/violet palette. Controls operate on local demonstration state.

## Build

Open this `preview/` directory as an Android Gradle project, or run from the repository root with Gradle 8.7 and JDK 17 or 21.

```sh
gradle -p preview assembleDebug
```

The build uses Android SDK 35, Build Tools 35.0.0, NDK 26.3.11579264 and CMake 3.22.1. The APK is `preview/build/outputs/apk/debug/YhanaPreview-debug.apk`. The device requires Android 5.0/API21 or newer, arm64-v8a and OpenGL ES 3.

Tap the rail logo to expand page names. Select a rail icon to change pages. Android Back hides the menu or dismisses focused text entry. **Show YHANA** restores a hidden menu. Configuration fields use the Android keyboard and clipboard. Local menu/configuration state survives GL resource recreation within the process.

## Rendering cost

- A `GLSurfaceView` provides the Android surface and GLES3 context. The renderer uses a single window framebuffer.
- A Choreographer-driven loop caps interaction at 30 FPS and reduces idle display updates to 10 FPS. Rendering stops after hiding the menu and while the Activity is paused. Touching the restore control schedules rendering again.
- Fonts upload once per GL context into one 512×512 R8 texture, 262,144 bytes. The original font roles and sizes use 1× oversampling. CPU atlas pixels are released after upload.
- Embedded icons and generic item artwork share one 128×128 RGBA atlas, 65,536 bytes. Both atlases total 327,680 bytes of GPU texture payload.
- The supplied shadow uses bounded outer rings. Original widget animations retain their ImGui state storage and settle without continued heap growth.
- The original 920×600 logical layout scales together with pointer coordinates to fit the available Android surface, including changes in size and keyboard insets.

The CS2 backdrop, model, skin renders and weapon silhouettes identified in the original asset credits are excluded from this preview. Generic item artwork and a local model-preview placeholder occupy their original layout slots. The app requests no Android permissions.

The texture figures describe payload size. Driver allocations, framebuffers and total application memory require separate measurement. Host rendering measurements and build checks do not establish Android gameplay FPS, thermals or battery use.

## Verification

```sh
sh preview/tests/run.sh
YHANA_GPU_TEST=1 GLES_INCLUDE_DIR=/path/to/graphics/headers sh preview/tests/run.sh /tmp/yhana-frames
gradle -p preview assembleDebug lintDebug
```

The host tests exercise all six pages at six viewport sizes, touch navigation/cancellation, hide/reopen, valid geometry, warm ImGui allocations and resource recreation. The GLES fixture renders the same UI and emits page captures. Host tests require CMake 3.22.1 and a C++17 compiler. The GPU fixture additionally requires EGL/GLES3 headers, Mesa's surfaceless EGL support and the GL/EGL runtime libraries.

Android keyboard/clipboard behavior, Activity background/resume, display cutouts and actual low-end-device frame times require phone validation.

## Source and licenses

The reference ZIP is `@imguisource_bot.zip`, SHA-256 `0bd6f0f3320ad2c33bebeabfd80d9e7aabf3b051a79e43491fa8fd57c2ecd960`. `kestrel/framework` retains the original source structure. Platform-bound texture/model implementations and Android touch behavior are adapted for this preview. The original ImGui 1.91.9b core is paired with the matching upstream OpenGL3 backend. The backend uploads the monochrome atlas as GLES3 R8 with alpha swizzling.

The original author credits, Dear ImGui MIT license, stb notices, and Inter/Space Grotesk SIL OFL notices accompany the source. APK assets include the font licenses, ImGui license and source attribution. The original asset restrictions remain recorded in `kestrel/assets/CREDITS.txt`.

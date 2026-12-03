# SHAIHUB Graphics Check

A standalone ARM64 diagnostic app using Android's standard `GLSurfaceView` and
the SHAIHUB production ImGui GLES3 renderer. Android 10 is the minimum version.
The app requests no permissions and sends no data over the network.

Install `SHAIHUB-Graphics-Check.apk`, open it, look for the orange panel, and tap
**Copy report**. Run again repeats the resource creation and pixel check. The
surface renders only when requested. This is a separate app and does not change
the game or its installed menu.

The report includes the device model, OS build, ABIs, process bitness, runtime
page size, visible CODM Garena/Global package versions, EGL/GLES driver,
shader/font setup, and an orange pixel readback. An app inside a virtual
environment may not be visible from an app installed outside that environment.
A passing result proves this app can use the renderer. It does not establish
which graphics API the game uses, whether the game loaded SHAIHUB, or whether
the game's render callback ran. Native crashes or EGL surface-creation failures
can prevent the check from finishing, so keep the game logs for startup issues.

Build with a JDK, Android SDK platform 36, Build Tools with 16 KiB `zipalign`
support, and an Android NDK. The script accepts explicit tool paths:

```sh
python3 tools/android-graphics-check/build.py /tmp/shaihub-graphics-check \
  --ndk /path/to/ndk --build-tools /path/to/sdk/build-tools/36.0.0 \
  --android-jar /path/to/sdk/platforms/android-36/android.jar
```

Build outputs and the local test-signing key stay outside the source tree.
Both ELF load segments and the uncompressed APK library are aligned for 16 KiB.
The package is `app.shaihub.graphicscheck`, signed with a local test key. The
artifact's Android-device verification status is recorded in `result.json`.

Host verification uses Mesa GLES3 and checks missing contexts, invalid surface
sizes, repeated creation/cleanup, preservation of a caller's ImGui context, and
the rendered pixel. It cannot replace a run on the affected Android device:

```sh
python3 tests/run-renderer-startup-tests.py
```

The SHAIHUB game library also logs bounded startup checkpoints under its existing
`MWD-ASTRAL` log tag: library mapped, JNI entry/completion, Unity wait/metadata,
first EGL callback, and renderer ready. With ADB available, capture them after
launch with `adb logcat -d -s MWD-ASTRAL:I AndroidRuntime:E DEBUG:E`. The standalone
app cannot read another app's logs.

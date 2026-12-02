# Android launcher and native startup compatibility

The Android 13 crash was reported before the picker opened. The Android 16
crash was reported after edition selection. The launcher and native changes
address those separate stages of startup.

## Launcher entry on Android 10–16

Preserve the exported `MAIN`/`LAUNCHER` entry and
`@android:style/Theme.Material.NoActionBar` theme for
`com.android.support.MainActivity` in the merged APK. The activity starts with
a fresh platform theme to clear inherited settings such as `windowNoDisplay`,
which can crash the app before the picker opens. The initial screen uses a
system font and a static background. Catalog launchers can play the panel's
optional video while the window is visible. Standalone Lite waits for a launch
tap before downloading its release.

After selection, the verified native release can load once per process.
Restart the app before switching editions or starting a newly published binary.

## Changes

- All editions link native LOAD segments with at least 16 KiB alignment. Lite,
  Lite-Cleaned and feature/ethnir-lite previously produced 4 KiB-only libraries.
  The native release verifier now rejects that output.
- PLT and ARM64 hook protection uses the actual runtime page size and an exact,
  overflow-checked page span. The NDK r22 `sys/user.h` defines `PAGE_SIZE` as
  4096, which previously defeated xhook's conditional sysconf fallback.
- ARM64 trampoline allocation stops if executable-pool protection fails.
  Null/misaligned hook targets cannot publish a callable trampoline.
- Library loading retains a reference to the UnityPlayer class. It reads the
  static activity field when capture support needs it. Game activity resolution
  loads classes without initializing them and Android starts the selected
  activity through an explicit component intent.
- Selecting an edition no longer opens the unrelated overlay-permission Settings
  screen. This menu draws inside the game's EGL surface.
- Before `System.load`, the launcher checks ARM64/64-bit process compatibility,
  ELF header bounds and LOAD alignment for the environment's page size. Signature
  and digest checks still run first. Incompatible virtual containers and old
  4 KiB binaries receive an error rather than being passed to the native loader.
- Rendering forwards frames with no current EGL context, a different current
  display, failed surface queries or zero dimensions. The PLT hook no longer
  changes permissions on an unrelated resolved EGL function.

## Panel connection

The launcher reads the signed catalog at
`https://ethnir.x10.mx/online-release.php?action=catalog`. The native client
uses `https://ethnir.x10.mx/connect.php` for license sessions. The standalone
Lite launchers select the signed Lite entry from the same catalog. The
catalog launchers read the optional background video and category labels from
the panel, including SHAISIM when its release manifest verifies.

## Verification

```sh
python3 tests/run-android-startup-tests.py
python3 tests/run-release-verifier-tests.py
NDK_BUILD=/path/to/android-ndk-r22/ndk-build sh tools/build-native.sh
```

The host suite runs both ARM64 hook implementations with simulated 4/16 KiB
page sizes, including pre-defined 4 KiB NDK macros, cross-page spans and denied
protection. It compiles the production JNI bootstrap and EGL entry guards,
checks non-initializing activity resolution, and verifies Java ELF/ABI rejection
with valid and malformed fixtures. It does not execute ARM64 hook instructions
on the host or replace Android 16 device testing.

The launcher entry test opens the Activity with an inherited no-display theme
on APIs 29–36. To run it, use JDK 21, an Android SDK `android.jar` (API 29 or
newer), JUnit 4.13.2, and Robolectric 4.16.1 with its full dependency classpath
(including `classes.jar` extracted from its AndroidX AARs).

```sh
bash tests/run-launcher-entry-tests.sh "$ANDROID_JAR" "$ROBOLECTRIC_CLASSPATH"
```

Set `ROBOLECTRIC_SDK_DIR` to a directory containing the instrumented platform
jars to run offline. The test exercises first-screen startup with network work
held in a test queue. Use a device to verify the merged APK and native startup.

## Delivering the fix

Rebuild and install the merged APK to apply the launcher changes. Publish
native editions built with 16 KiB LOAD segment alignment through the signed
release process. The ARM64 editions require a compatible 64-bit process.

For a remaining failure, collect the first fatal log and the nearby startup
markers (`adb logcat -b crash -d` and `adb logcat -d -s EthnirLauncher`).
`EthnirLauncher` logs the SDK on entering the Activity and the page size,
bitness and ABI before native load. `MWD-ASTRAL` logs native entry, swap-hook
status and render initialization. Include the phone or container model,
Android version, and whether the picker was visible before the crash.

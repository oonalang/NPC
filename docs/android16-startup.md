# Android 16 startup compatibility

The reported failure affects every edition immediately after launcher selection.
The shared startup path contains reproducible compatibility defects. No device
crash log was supplied, so these fixes do not establish the sole cause of every
reported crash.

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
SHAICOMOPT launcher reads the optional category and video settings alongside
the catalog. Display metadata applies to entries with verified downloads.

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

## Delivering the fix

Rebuild the merged launcher APK and each native edition, then publish the new
libraries through the existing signed release process. Replacing launcher theme
assets alone does not apply these changes. Updating GitHub source does not update
the hosted release catalog or installed APKs. The ARM64 editions require a
compatible 64-bit process; this change does not add 32-bit or x86 native builds.

For a remaining failure, collect the first fatal log and the nearby startup
markers. The `EthnirLauncher` tag records SDK, page size, process bitness and ABI
before loading. `MWD-ASTRAL` records native entry, swap-hook status and render
initialization. Include the phone/container model, Android version and selected
edition. Loader success, a native build and host tests alone do not confirm an
Android 16 gameplay run.

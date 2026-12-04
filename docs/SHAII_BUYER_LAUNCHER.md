# SHAII buyer launcher

Branch: `buyer`, based on `optimized/feature/ethnir-lite`.

The launcher reads `https://shaii.x10.mx/loader/catalog` and the panel's signed `/libraries/<filename>/manifest` releases. Publish ARM64 libraries through **Online LIB** and add their managed download URLs to **Loader Catalog**. The launcher supports up to 32 entries and checks signatures, hashes, current status and Android compatibility before loading.

## Panel setup

1. Extract `shaii-panel-update.zip` over the supplied CodeIgniter panel root. It adds `/launcher/connect` for signed NPC sessions using the existing keys, expiry, maintenance and device-limit checks. Existing `/connect` clients retain their endpoint.
2. Place `shaii-signing-private.pem` outside both the panel root and hosting document root, readable by PHP with mode 0600. Set its actual path in the existing `.env`:

   ```ini
   onlineLib.signingKeyPath = '/home/YOUR_ACCOUNT/shaii-signing-private.pem'
   ```

3. Upload `SHAICOM.so` through **Online LIB** with version `1.0.0-buyer`. The live catalog entry uses `/libraries/SHAICOM.so/download`, `ARCH=64bit`, and `TYPE=CODMGR`. Libraries signed by another key must be republished under the matching buyer key.
4. Integrate the launcher with the target game APK. Its game activity and native library must run in the same process. Restart the process before switching loaded libraries. The review APK uses a debug certificate; use the buyer's release signing identity for distribution.

The private key is delivered separately. It is excluded from Git and the panel patch. No live server files or keys database are changed by preparing these files.

## Build

```sh
NDK_BUILD=/path/to/android-ndk-r22/ndk-build sh tools/build-lite.sh
ANDROID_SDK_ROOT=/path/to/android-sdk bash tools/build-launcher.sh
python3 tools/prepare-buyer-panel.py --source-panel /private/paneil.zip --out /private/shaii-panel-update.zip
```

The native output is `src/main/libs/arm64-v8a/libnets.so`; publish it as `SHAICOM.so`. The launcher build uses platform 29 and build tools 35.0.0 by default. Override `ANDROID_JAR` or `ANDROID_BUILD_TOOLS` for other installed paths. Supply `SIGNING_KEYSTORE` and `SHAILAUNCHER_STOREPASS` to sign it.

## Checks

Use `tests/run-launcher-entry-tests.sh` with an Android JAR and Robolectric classpath, `tests/run-lite-ui-tests.sh`, `tests/run-fixed-combat-tests.sh`, `tests/run-native-validation-tests.sh`, `tests/run-pickup-tests.sh`, and `tests/run-license-security-tests.sh`. The buyer panel suite requires PHP with OpenSSL. Device gameplay still needs verification in the intended game version.

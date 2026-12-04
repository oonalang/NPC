# SHAII buyer launcher

Codebase: `oonalang/NPC`, based on `optimized/feature/ethnir-lite` at `a65cf43cd1d9b91beb1d06ecbec07cb513252e97`.

## Client behavior

The Android entry screen is a static, minimal library list. It reads the buyer panel's actual Base64(JSON) catalog at `https://shaii.x10.mx/loader/catalog`, fetches each ARM64 library's signed Online LIB manifest, and shows its name, version, size and maintenance state. There is no background video or video metadata consumption.

Libraries use the panel's `.so` filename rules, rather than four hardcoded editions. Catalog download links must point to this panel's `/libraries/<name>/download` or its exact signed release-specific URL. Each manifest must verify under the compiled buyer public key. Redirects, other hosts, unsigned static downloads, incompatible ELF files, oversized downloads and modified hashes are rejected. Each library has its own private cache. A replacement or maintenance change during download prevents installation. Returning to a verified cache still checks current publication status. A process must restart before loading a different native library.

The catalog's public `URL` field remains `/connect`, as supplied by the existing panel. NPC's native signed authentication uses `/launcher/connect`. The native adapter issues a 180-second signed lease after the existing `/connect` implementation has accepted the key, game, expiry, device count and maintenance state. The original endpoint remains available to existing clients. Active buyer keys receive the paid edition's capabilities; no new keys database is introduced.

## Feature changes

- Triggerbot and its initialization/firing callbacks are excluded from the Android native build. The independent dot crosshair is retained under Aim.
- Hitbox is a simple toggle using ZUCHIZZ-SRC-MOD's `SingleLineCheckPhysics` logic. The adjustable geometry implementation is excluded from the build and scale settings are ignored.
- Red wallhack retains ZUCHIZZ's fixed visibility behavior and 50-unit distance. There is no adjustment control.
- No Slide Fatigue, No Sprint To Fire Delay, and blueprint tier filtering are removed from the active UI/runtime/configuration paths. Fire Rate no longer changes sprint-to-fire delay.
- Blueprint unlock/equip remains available for all tiers. The identity catalog still prevents applying unknown items.

Reference: `oonalang/ZUCHIZZ-SRC-MOD` at `e3b715cbd088378a101a6f1d243bbdfdfe0650a8`. NPC's existing license guards wrap the restored hooks.

Historical adjustable/trigger modules and their research notes remain in the repository, but are not used by this edition. The release verifier rejects their removed UI labels in a built library.

## Deploy to the buyer panel

The supplied `paneil.zip` contains the CodeIgniter panel, not NPC's older standalone `server/license` application. Use this adapter; do not copy the standalone PHP files onto it.

1. Extract `shaii-panel-update.zip` over the existing panel root. It updates Routes and Filters and adds `LauncherConnect` and `BuyerSession`. Existing `Connect`, database settings, users, keys, uploads, and public catalog management are retained. The new native POST route is exempted from browser CSRF/session authentication and authenticates through the existing license checks.
2. Put `shaii-signing-private.pem` in a private account directory outside BOTH the panel root and hosting document root, for example `/home/YOUR_ACCOUNT/shaii-signing-private.pem`, readable by PHP with mode 0600. Set this absolute path in the existing panel `.env`:

   ```ini
   onlineLib.signingKeyPath = '/home/YOUR_ACCOUNT/shaii-signing-private.pem'
   ```

   The delivered native library and launcher contain only the matching public root. The private key is delivered separately and is not in Git or the panel update ZIP. This buyer signing root differs from the old Ethnir root and the currently observed live manifest root. Keep a backup and use it for future releases; libraries signed by another key must be republished for this launcher.
3. In the panel's **Online LIB** page (`/lib`), upload the delivered `SHAICOM.so` with version `1.0.0-buyer`. Publishing through this page creates the signed manifest and download route. The live catalog observed on 2026-12-04 already points at `/libraries/SHAICOM.so/download` with `ARCH=64bit` and `TYPE=CODMGR`.
4. In **Loader Catalog** (`/admin/loader-catalog`), confirm that entry is Active and its filename matches exactly, including case. Add further libraries the same way: upload them through Online LIB, then add their same-host managed download URL to Loader Catalog. This launcher accepts up to 32 entries. External or legacy static links need migrating to Online LIB first.
5. Use the rebuilt launcher in the merged game APK and test with a buyer test key. A standalone launcher APK can display the catalog; launching requires the target game activity and native runtime in the same process, as in the original NPC integration. Switching editions requires restarting that process. Confirm native sign-in, expiry/device-limit rejection, toggles and game behavior on the intended phone.

No live server deployment, database migration, valid-key device registration, or phone gameplay test is performed by source preparation. The read-only live catalog check does not validate signed login. The update ZIP does not include the source archive's `.env`, database credentials, sessions, logs or uploaded binaries.

## Builds and verification

Build the native library with Android NDK r22:

```sh
NDK_BUILD=/path/to/android-ndk-r22/ndk-build sh tools/build-lite.sh
python3 tools/verify-native-hardening.py src/main/libs/arm64-v8a/libnets.so
```

Upload that output as `SHAICOM.so`. Build the download-only launcher with `tools/build-launcher.sh`, or use the existing AIDE project integration. It does not need the native library packaged in the launcher itself.

```sh
ANDROID_SDK_ROOT=/path/to/android-sdk bash tools/build-launcher.sh
```

The script defaults to Android platform 29 and build tools 35.0.0; `ANDROID_JAR` and `ANDROID_BUILD_TOOLS` can select their installed paths. It produces an unsigned APK unless `SIGNING_KEYSTORE` and `SHAILAUNCHER_STOREPASS` are supplied. The delivered review APK uses a debug certificate. Sign the distributed buyer APK with the buyer's release identity after merging it with the target game.

Checks cover Android launcher entry on API 29–36; catalog selection, unavailable/empty/error states, retry and lifecycle cancellation; exact panel catalog parsing and signed manifests; separate cache reuse, corruption rejection and maintenance changes during download; fixed hooks and license revocation; ignored legacy config knobs; all-tier blueprint equipment; native UI/touch layouts; and buyer PHP/native signed-lease compatibility. Captured Android views use signed local fixtures, not the live panel's content.

Prepare a reproducible panel overlay from the supplied archive:

```sh
python3 tools/prepare-buyer-panel.py --source-panel /private/paneil.zip --out /private/shaii-panel-update.zip
```

No private key or original archive contents are needed in the source repository.

## Validation on 2026-12-04

- Native NDK r22 ARM64 build: 3,895,768 bytes; SHA-256 `accb3b0f75ca1f919f15993bf760f678e67fc974c82611db0851cf07f7a1e8e1`. Hardening and 16 KiB page checks passed.
- Android launcher/catalog/download suite: 18 tests passed, including entry on APIs 29–36 and fixture portrait/landscape captures.
- Fixed combat/config/blueprint, native Memory UI and six-page Lite UI sanitizer suites passed.
- Buyer adapter: 14 assertions passed. Its real PHP signature was accepted by the production C++ lease verifier. The supplied panel's OnlineLibraryStore signed the real ARM64 library and the production Java verifier accepted that exact manifest and binary.
- Existing native/session/runtime and standalone license-panel security suites passed. These are regression checks of retained infrastructure; they are not a live MySQL test of the buyer panel.
- Supplied panel catalog formatter, source regression and Online LIB publish/replace/corruption/delete smoke checks passed. The deployment overlay's PHP files passed syntax checks.
- Launcher APK compiled against Android 29, dexed for API 21, aligned and verified with APK signature schemes v1/v2/v3.

No valid live buyer key was submitted and no server files were uploaded. Phone execution of the restored hooks remains to be tested in the intended game version.

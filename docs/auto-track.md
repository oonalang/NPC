# Auto Track on SHAICOM

Open **Aim → Aimbot** and enable **Auto Track**, beside Bullet Track. Auto Track is an independent setting; Bullet Track does not need to be enabled.

When enabled, the existing Comic menu shows:

- **Auto Track targets:** Players, Vehicles, or Players and vehicles.
- **Auto Track FOV:** screen-space radius from 0 to 500 pixels. The default is 120 pixels. Zero removes the radius limit for otherwise eligible targets in front of the camera.

The setting guides locally owned rockets through the existing SMRS/RPG and FHJ projectile paths. Selection supports MP and BR player contexts and eligible vehicles from the match vehicle list. Dead players, invalid objects, friendly vehicles, vehicles occupied by the local player or teammates, and out-of-FOV targets are excluded. Projectile speed is retained while steering its direction; no teleport or damage multiplier is added.

## Implementation

The runtime is ported from SHAIII/OPTIMIZED commit `3addc22ee8dfae0a435c45244f80c402770e3922`. No offsets or signatures were invented. It retains the recorded ARM64 1.6.59 profile and build ID `056d6390cc712865`.

| Existing native entrypoint | RVA |
| --- | --- |
| RPG target acquisition | `0xD562BE8` |
| FHJ target acquisition | `0xC2DAAE0` |
| RPG flight simulation | `0x8B5D5D4` |
| Projectile destruction | `0x6EBFCD0` |

All required entrypoints, including the camera, transform, vehicle and context getters, are checked before installation. Encoded method prefixes wait for the existing loader. Incompatible builds keep native behavior. Partial hook installations can retry without reinstalling successful hooks.

Installation runs in a dedicated bounded worker, requested only when enabled with feature access. It does not block authentication or licensed initialization. Settings are published atomically. Original callbacks and method metadata are retained, with local projectile ownership and class checks before guidance. Disabled, unauthorized, unsupported and unrelated projectiles retain their native paths.

Target selection uses guarded list snapshots, bounded player/vehicle/seat counts and a context-sensitive 16 ms acquisition cache. Changing match, local player, target mode or FOV invalidates that cache. Per-projectile records are bounded and cleared for destruction, simulator reuse and owner changes. Native homing fields are restored after the original flight update. Copies reject overflow and inaccessible memory.

The new launcher queries live in `Trigger/LauncherQueries.cpp`. The existing trigger/world query implementation is unchanged. EGL, bypass initialization, cosmetics and the local CP implementation are unchanged.

## Configuration

Named JSON configurations save an `AutoTrack` object with `Enabled`, `Targets` and `Fov` keys. Existing INI configurations use `Aim.LauncherTracking`, `Aim.LauncherTargets` and `Aim.LauncherFov`. Old configurations default to disabled, Players and a 120-pixel radius. Invalid target modes fall back to Players; radius values are bounded, with nonfinite values using the default. Menu minimization preserves the current settings. There is no persistent status text beneath the dropdown; hover feedback reports runtime availability.

## Modified files

| Files | Purpose |
| --- | --- |
| `System/Hooks/LauncherTracking.{h,cpp}` | Launcher callbacks, atomic options, guarded guidance and installation |
| `Trigger/LauncherQueries.cpp`, `Trigger/TargetFov.h`, `Trigger/NativeQueries.h` | Player/vehicle selection, eligibility, position and FOV helpers |
| `Trigger/NativeProfile.cpp` | Preserve loader-readiness rules for the five encoded launcher dependencies |
| `Runtime/ManagedRead.h` | Add the bounded list snapshot helper used by launcher queries |
| `Hacks/Feature/Init_Hacks.h`, `Main.cpp` | Independent settings, publication, callbacks and background installation |
| `Lite/Menu.h` | Checkbox, target dropdown and conditional FOV slider |
| `System/Core/SaveConfig.h`, `System/Core/ConfigManager.h` | JSON/INI persistence and legacy defaults |
| `Android.mk` | Compile the launcher runtime and queries |
| `tests/launcher_tracking_test.cpp`, `tests/launcher_vehicle_queries_test.cpp`, `tests/launcher_config_test.cpp`, runner | Sanitized native fixtures, selection/FOV and real JSON round trips |
| `tests/native_profile_tests.cpp`, `tests/lite_ui_test.cpp` | Loader readiness and real menu interaction coverage |

Runtime paths in this table are relative to `src/main/jni`.

## Verification

- `tests/run-launcher-tracking-tests.sh`: passed with AddressSanitizer/UndefinedBehaviorSanitizer. It checks target acquisition, partial retries, local ownership, metadata forwarding, steering speed/turn bounds, destruction/reuse, disabled and revoked access, read-only copies, MP/BR player selection, vehicle/team exclusions, FOV changes and configuration compatibility.
- `tests/run-trigger-tests.sh`: passed, including 1,053 native profile checks and permanent rejection behavior.
- `tests/run-lite-ui-tests.sh`: passed. The existing layout, routing, touch, resize and warm allocation tests remain. Auto Track's independent toggle, target dropdown, FOV slider and minimize/reopen retention work in the host menu fixture. The CP keypad regression also passes.
- Existing kill cosmetics and currency display sanitizer suites: passed after the guarded-copy helper was extended.
- NDK r22 ARM64 production build: passed, with both new native objects linked.
- Android API 28 import audit: passed, with no missing strong imports or text relocations. LOAD alignment remains `0x4000` (16 KB).

No physical Android device or live game session was attached. Native tests use synthetic objects and stubbed game methods. The supported scope is the existing SMRS/RPG and FHJ pipeline; other missile classes are not claimed to work without their own verified implementation. This does not claim to resolve the previously reported Android 16 EGL issue. No runtime comments or generated binaries were added.

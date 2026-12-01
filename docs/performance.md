# BR and multiplayer optimization

Each `optimized/<original-branch>` starts from its corresponding original branch.
Build each edition separately. Existing branches and release hosting are preserved.

For the shared Android 16 load/startup correction, see [startup compatibility](android16-startup.md).

## Runtime changes

- Global FOV, aim-line and vehicle overlays run once per frame. Older Noir/Lite
  branches previously submitted them inside the enemy loop: 100 enemies could
  produce 100 vehicle scans and 6,000 FOV segments instead of one scan and 60
  segments. Branches that already hoisted these passes retain that behavior.
- Disabled overlays skip entity scanning. Counter-only mode reads alive/bot
  flags without bones, health, names or camera projection. Empty lists display
  zero counters; invalid counts and insufficient array capacity are rejected.
- Camera lookup is cached only within the overlay frame. Projection uses the
  supplied camera, including skeleton and shape rendering. A new frame always
  obtains a fresh camera; other call sites retain uncached lookup.
- Pointer probes use a fixed 512-entry thread-local page cache during the
  overlay frame. Repeated probes on a readable page share one four-byte probe.
  Frame boundaries invalidate both positive and negative results. Cross-page
  reads and calls outside that scope still probe directly. The platform page
  size is queried, rather than assuming 4 KiB. This replaces both the original
  per-pointer syscall and later branches' persistent mapping cache. Readability
  checks do not establish object lifetime, and are still subject to changes
  within the frame. Background cosmetic catalog loads use the same cache for
  one load pass, then discard it.
- Health is read only for enabled, visible health elements. Invalid world
  positions are rejected before projection. Fixed-size cylinder and signal
  buffers replace per-entity heap allocations. Vehicle lists are bounded and
  offscreen labels are culled before text construction.
- Throwable updates stop when warnings are disabled or feature access is lost.
  Trails use 80-point circular buffers, with at most 256 tracked projectiles;
  new arrivals replace the oldest entry at capacity. A short mutex protects
  updates and snapshots. Rendering runs after releasing that mutex, using
  reusable snapshot storage and fixed-size radius geometry.
- Automatic screenshot monitoring is removed. It previously called `glFinish`,
  read the full framebuffer, flipped it and encoded JPEG on the render thread
  every 180 seconds. Its feedback implementation and private copy of the image
  writer had no remaining callers and are removed too.

## Source cleanup

Generated Android build files, object/dependency files, old `libnets.so` copies
and development captures are removed and ignored. Unreferenced legacy image,
logo and font headers and the unused texture loader are removed. Required static
libraries, embedded assets, reproduction tools, tests and third-party notices
remain tracked.

Every existing Markdown path was included in the audit. The obsolete root
`HANDOFF_MEMORY.md` and `NEXT_STEPS.md`, the duplicate Triggerbot session handoff,
and the capture directory's README are removed. Technical references, native
compatibility evidence, deployment documentation and asset/license provenance
are retained. Links formerly pointing at removed journals now point here.
Historical test records in retained documents describe their original runs;
they are not new device validation for these branches.

## Clean build and verification

Use the project's pinned Android NDK r22 (22.0.7026061):

```sh
NDK_BUILD=/path/to/android-ndk-r22/ndk-build sh tools/build-native.sh
sh tests/run-frame-cache-tests.sh
sh tests/run-esp-frame-tests.sh
sh tests/run-trigger-tests.sh
sh tests/run-hitbox-tests.sh
sh tests/run-pickup-tests.sh
sh tests/run-frame-rate-tests.sh
```

The native output defaults to `src/main/libs/arm64-v8a/libnets.so`; objects go
under `build/native/obj`. Set `NPC_NATIVE_OUT` and `NPC_NATIVE_LIBS_OUT` to keep
both outside the checkout. The build verifies ARM64 ELF hardening and JNI exports.
Generated binaries are never substitutes for a source build.

The ESP fixture compiles the actual production frame function and camera class
against fake game callbacks. It checks disabled and count-only paths, 0/1/10/100/512
enemies, once-per-frame overlays, camera refresh, disabled health access, invalid
geometry, list bounds and revoked access under ASan/UBSan. The cache suite checks
real readable/protected/unmapped pages, frame invalidation and nested scopes.
Throwable checks cover trail rollover, capacity replacement, disabled/revoked
cleanup and concurrent native updates with rendering.
Host operation counts establish less repeated work, not an Android FPS gain.

For device comparison, use the same phone, graphics/FPS settings and overlay
options for MP and BR. Compare frame-time median/p95/p99 during nearby-player,
vehicle and grenade scenes, with the menu open and hidden. Check background/resume,
match changes, feature toggles and a run longer than three minutes. Native game
fingerprints still require the pinned game ELF; no new game compatibility or
server behavior is established by these host checks.

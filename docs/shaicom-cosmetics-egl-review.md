# SHAICOM cosmetics and Android 16 EGL review

## Scope

This change ports automatic mythic kill icons, kill boards and kill broadcasts from SHAIII/OPTIMIZED into NPC/SHAICOM. The Android 16 work is a source/build comparison only: EGL, bypass initialization, authentication and the rendering backend are unchanged.

Compared sources:

- NPC/SHAICOM baseline `b2357c525c37973f9e714cfe2d2899d4961d536c`.
- SHAIII/OPTIMIZED `049227fb5d287bf74b00d65a66899794aa66154c`. Removing Spin To Flex afterward does not change its EGL path.

## Automatic cosmetics

Applying an existing mythic weapon skin now registers its base weapon, selected skin, icon and broadcast metadata with one cosmetics resolver. The old independent icon writer is removed, so two systems cannot overwrite the same inventory field.

Constructor collectors observe the existing kill icon, board and broadcast catalogs. Catalog refresh runs in the skin worker, including later-arriving configuration data. Exact skin associations outrank general weapon associations; equal-ranked conflicting entries fall back to native values. No dropdown or global decoration override is added.

Only a matching held weapon inventory receives the resolved values. Knife identity collisions do not inherit an unrelated gun's decorations. Native values are tracked for restoration, including native updates, skin replacement, access loss and reused inventory objects. A profile-verified local-player/inventory getter replaces unguarded pointer traversal. The existing field capture used when building the skin catalog remains available.

Collector installation validates the existing 1.6.59 build ID and byte prefixes and retries partial failures. Captured config pointers, weapon associations, bindings and observed inventories are bounded. Copies reject overflow and inaccessible memory. These checks reduce pointer-related risk but cannot guarantee that the game's managed objects remain alive throughout a concurrent native getter call.

The three existing constructor RVAs are `0xBB09E80`, `0xBB097F8` and `0xBB09B54`; existing inventory fields are `0x4C`, `0x48` and `0x58`. Local inventory access retains SHAICOM's verified getters (`0x8012A6C`, `0xA0BBAF8`) and player-info field (`0x5C8`). No offsets, signatures or assets were invented. Gameplay behavior, real account entitlements and server inventory are not changed by this port.

## EGL differences

| Area | NPC/SHAICOM | SHAIII/OPTIMIZED | Consequence |
| --- | --- | --- | --- |
| Hook target | Patches libunity's `eglSwapBuffers` import with xhook; falls back to a direct libEGL Dobby hook | Resolves `eglSwapBuffers` through libunity and applies a Dobby hook directly | Different interception scope and failure paths; a successful import patch does not prove the game presents through that slot |
| Hook installation | Follows existing offset setup and initialization work | Also follows existing offset setup and many feature hook installations | A failure before installation can produce no menu without entering EGL rendering at all |
| Frame size | Calls `eglQuerySurface` into retained global dimensions; checks only positive dimensions | Uses native game screen getters | SHAICOM can retain stale dimensions after a failed query; SHAIII additionally depends on game getter readiness |
| EGL entry guards | Does not explicitly reject missing current context/display, invalid input handles or a null original swap callback | Also lacks a complete entry guard | Neither implementation is a proven Android 16 reference |
| Context replacement | `g_App` initializes the ImGui renderer once | `Config.ImGuiMenu.g_Initialized` initializes it once | Neither explicitly rebuilds normal-renderer GL objects after context replacement; stale names can cause missing UI or driver errors |
| Reused draw data | Builds the UI each swap | Scheduling can reuse draw data; context/surface changes trigger a fresh build | A fresh layout does not by itself recreate GPU resources |
| Hide Record | Separate shared EGL context/surface in `CaptureOverlay/HideRecord.h` | Similar implementation embedded in Main.cpp | Both depend on SurfaceControl/private framework behavior and restoring the game context |
| Hide Record defaults | Off; enabling Handcam also enables Hide Record and minimizes the menu | Off | Hide Record is a conditional suspect, not an explanation for a fresh default launch |
| Hide Record failure | Disables the option and renders through the normal path | Falls back to normal rendering while the option remains set | Failure handling differs; an apparently successful swap still does not prove the extra surface is visible |
| ELF LOAD alignment in NDK r22 builds | `0x4000` (16 KB) | `0x1000` (4 KB) | SHAICOM already has stronger ELF alignment; copying SHAIII's link setup would lose that property |

### Concrete 16 KB page-size risk in xhook

`SDK/Xhook/xh_util.c` includes `<sys/user.h>` and defines runtime `PAGE_SIZE`/`PAGE_MASK` fallbacks only when those names are undefined. With this project's NDK r22 ARM64 toolchain, `<sys/user.h>` already defines them. Preprocessing the actual source produces:

```text
#define PAGE_SIZE 4096
#define PAGE_MASK (~(PAGE_SIZE - 1))
#define PAGE_START(addr) ((addr) & PAGE_MASK)
```

Consequently, `xh_util_set_addr_protect` aligns `mprotect` addresses to 4 KB rather than the runtime page size. On a 16 KB kernel, a calculated address such as `0x12345000` is not 16 KB aligned. `mprotect` can reject it with `EINVAL`; the import hook can then fail or fall back. The presence of a `sysconf` fallback in the source does not make this build use it.

Reproduction with the same toolchain, substituting its absolute path for `<ndk>`:

```sh
<ndk>/toolchains/llvm/prebuilt/linux-x86_64/bin/clang   -target aarch64-none-linux-android21   --sysroot <ndk>/toolchains/llvm/prebuilt/linux-x86_64/sysroot   -I src/main/jni/SDK/Xhook -E -dM src/main/jni/SDK/Xhook/xh_util.c
readelf -Wl /path/to/libnets.so
```

This is a confirmed build property and a conditional failure mechanism, not a confirmed cause on the reported device. Android version alone does not establish its page size. The direct-hook fallback and its prebuilt trampoline allocator also require device validation. This review does not change either hook implementation.

### Other crash and missing-menu risks

`eglQuerySurface` failure leaves SHAICOM's old dimensions intact, allowing rendering to continue against an invalid or unrelated surface. Both normal renderers assume a valid GLES context. Their one-time flags do not track GL context generations; the backend only recreates device objects when its cached shader handle is zero, rather than testing whether those objects belong to the current context.

Both Hide Record implementations create a shared GLES 3 context, render using the same ImGui backend and restore the prior context without checking restoration success. Shader/buffer sharing does not make every GL object shareable, and successful EGL presentation does not prove SurfaceControl visibility. These paths are most relevant when Hide Record or Handcam was enabled.

SHAICOM also gates the main menu on its startup/authenticated setup state. An installed and active EGL hook can therefore render a startup view without reaching the menu. This is a separate failure category from a hook that never receives frames. Existing initialization/bypass behavior was left unchanged as requested.

### What device evidence would resolve

The missing evidence is the crashing device's page size, loaded library build/hash, hook-install messages, crash backtrace and whether Hide Record/Handcam was active. Existing messages distinguish import-hook success, direct-hook fallback and hook-unavailable cases. A crash before those messages points at earlier initialization; frames reaching the hook with EGL errors point at surface/context handling; a live startup view points at readiness/menu state.

A future EGL repair should validate handles and current context, check surface queries, use runtime page-size calculations, and recreate renderer resources when the context changes. It should preserve SHAICOM's 16 KB ELF alignment and be tested with background/resume, surface recreation and both overlay modes. This commit performs the requested analysis only.

## Modified files

| File | Change |
| --- | --- |
| `src/main/jni/Skin/KillDecorations.h` | Ported catalog collection, weapon matching, bounded state and restoration |
| `src/main/jni/Skin/KillIcon.h` | Retained capture/getter support; removed the competing icon writer and guarded player-info reads |
| `src/main/jni/Runtime/ManagedRead.h` | Fault-tolerant bounded copying and field reads |
| `src/main/jni/Skin/Thread.h` | Install collectors early, retry them and refresh catalogs in the existing worker |
| `src/main/jni/System/UI/SkinTab.h` | Register applied mythic skins with the combined cosmetics resolver |
| `src/main/jni/Main.cpp` | Call the combined cosmetics update in place of icon-only synchronization |
| `tests/kill_icon_test.cpp`, `tests/run-kill-icon-tests.sh` | Extend existing coverage to all three cosmetics and native getter/access restoration |

## Verification and limits

The sanitizer suite passes late catalogs, two independently injected guns, ambiguous matches, knife ID collisions, reused inventories, native updates, access revocation/restoration, invalid player pointers, original constructor metadata and partial-install retries. Existing weapon-field tests and the sanitizer-backed Lite UI regression suite pass, including routing, dragging, resizing and warm-frame allocation checks. The ARM64 production library builds with NDK r22. An API 28 import audit reports no missing strong symbols or text relocations. `readelf` confirms 16 KB LOAD alignment in SHAICOM and 4 KB in SHAIII's production build.

No physical Android 16 device or live game was attached. Host fixtures use native stubs and synthetic catalog/inventory objects. No successful device validation, fixed Android 16 crash or guaranteed cosmetic rendering is claimed. No runtime code comments were added.

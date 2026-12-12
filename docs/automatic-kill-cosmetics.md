# Automatic kill cosmetics

Applying an existing mythic weapon skin automatically selects its matching kill icon, kill board and kill broadcast. There is no global cosmetics dropdown. Changing to an unrelated weapon, including a knife, does not inherit that gun's decorations.

This is the weapon-scoped implementation ported from NPC/SHAICOM commit `71f9b11a6b8c776df6378e4d824a78105e5b5188`. Constructor collectors observe the existing native catalogs and refresh late-arriving entries in the skin worker. Kill board IDs are resolved using each configuration's SecondTab association with the selected weapon icon. The existing kill icon catalog resolution remains unchanged. Kill broadcast IDs come from the selected WeaponConf.DefaultKillBrocast field, and the runtime broadcast getter is populated per weapon with native fallback. Conflicting board associations retain native values.

The collector, local-player getter and inventory getter validate the existing ARM64 1.6.59 build ID (`056d6390cc712865`) and recorded executable byte prefixes. No offsets or signatures are invented. Unsupported builds keep native behavior. The buyer edition uses its existing `native_validation` verifier; other editions retain their existing Trigger profile verifier.

The three cosmetic fields are updated together in the current weapon inventory. Original values are retained for restoration after skin changes, native updates, reused objects and feature-access loss. Catalog instances, bindings, weapon lists and observations are bounded. Memory reads and copies check overflow and inaccessible pointers. No gameplay, account wallet, payment handler or server transaction is changed by this port.

## Integration

- `Skin/Thread.h` installs the catalog collectors early, retries partial installations and refreshes catalog entries in its existing worker.
- `System/UI/SkinTab.h` registers the skin applied through the existing UI and updates the weapon-scoped broadcast getter mapping.
- `Skin/KillDecorations.h` resolves and synchronizes all three cosmetic fields.
- `Skin/KillIcon.h` supplies validated local inventory access and the existing icon-field capture helper. The old competing icon writer is replaced.
- `Main.cpp` invokes the combined update after pending blueprint selections.
- `Runtime/ManagedRead.h` supplies bounded fault-tolerant copying and field reads.

Run `tests/run-kill-icon-tests.sh` for the AddressSanitizer/UndefinedBehaviorSanitizer fixtures. They cover late catalogs, two injected guns, ambiguity fallback, knife ID collisions, reused inventory, native updates, access restoration, invalid player pointers, original constructor metadata and partial-install retries. They use synthetic game objects and stubbed native methods.

UI layout, EGL, authentication and initialization/bypass paths are preserved. No runtime code comments or generated binaries are included. Native build and host validation do not establish rendering behavior on a physical device; no live game or Android device validation is claimed.

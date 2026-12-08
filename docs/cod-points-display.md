# Cod Points display on SHAICOM

The display override is under **Memory → World → Cod Points**. Tap the single field to open the touch keypad, enter a whole number, and press Apply. A desktop keyboard can edit the field directly. Cancel keeps the applied amount. Zero is valid; applying an empty field restores native text. No extra checkbox or status text is added.

Values range from 0 to 18,446,744,073,709,551,615. Signs, fractions and overflow are rejected. State lives in memory, survives menu/tab changes and backgrounding while the process remains alive, and resets when the process restarts. It is not saved in configuration files.

## Isolation and installation

The implementation uses the existing display-only CP path from SHAIII/OPTIMIZED and NPC/NOIR. It replaces the return strings of two formatters. It does not write the numeric wallet, call payment handlers, enable spins, award inventory or send transactions. Existing labels update when the game requests formatted text again; reopening the relevant screen may be necessary. Labels using other getters remain unchanged.

Installation runs on a separate, bounded retry worker after feature access is granted and a value is requested. Successful partial installations are retained. Unsupported profiles stop retrying. The formatters always call their originals first, forward instance and method metadata, and return native text if disabled, access is unavailable, installation is incomplete or allocation/copy fails. Managed strings are allocated on the calling game thread, checked for the requested length, and are never cached across calls.

The supported native profile is ARM64 1.6.59, build ID `056d6390cc712865`. The existing profile validator checks the module build ID, executable ranges and all four exact byte prefixes before installing anything. No new offsets or signatures were invented.

| Existing verified method | RVA |
| --- | --- |
| `LocalPlayerDataStore.get_DiamondNumFormat` | `0x5BA329C` |
| `LocalPlayerDataStore.get_PlayerCurrentDiamondFormated` | `0x5BA3824` |
| `System.String.InternalAllocateStr` | `0x51B8078` |
| String allocator branch target | `0x34197C0` |

## Changed files

| File | Change |
| --- | --- |
| `src/main/jni/Android.mk` | Compile the display hook source |
| `src/main/jni/Main.cpp` | Request installation independently of existing feature workers |
| `src/main/jni/System/Hooks/CurrencyDisplay.{h,cpp}` | Checked decimal conversion, formatter hooks and guarded managed strings |
| `src/main/jni/Runtime/ManagedRead.h` | Bounded fault-tolerant copying and field reads |
| `src/main/jni/System/UI/CurrencyDisplayControls.h` | Single field and touch keypad in SHAICOM's Comic widget style |
| `src/main/jni/System/UI/MemoryTab.h` | Expose the field helper in the existing Memory controls |
| `tests/currency_display_test.cpp`, `tests/run-currency-display-tests.sh` | Sanitized formatting, validation and failure-path fixtures |
| `src/main/jni/Lite/Menu.h` | Show the field under the existing Memory → World section |
| `tests/lite_ui_test.cpp` | Exercise the real field/keypad, cancellation, zero, clear and retained state |

## Verification

- `tests/run-currency-display-tests.sh`: passed with AddressSanitizer and UndefinedBehaviorSanitizer, including uint64 maximum, overflow rejection, partial hook retry, argument forwarding, allocation failures, read-only destinations, access revocation and unchanged wallet bytes.
- `tests/run-lite-ui-tests.sh`: passed. Existing layout/input regressions and the Comic CP field/keypad pass swipe rejection, apply/cancel/zero/clear and minimize/reopen retention checks.
- NDK r22 ARM64 production build: passed. Build output is kept outside the commit.
- Android API 28 native import audit: passed, with no missing strong imports or text relocations.

No physical Android device or live game was used for this change. Hook stubs and host ImGui tests do not establish game compatibility on an unverified version. No runtime code comments were added.

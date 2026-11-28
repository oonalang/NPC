# Original KESTREL source reference

The branch contains the unmodified uploaded `@imguisource_bot.zip` in its root. This ZIP is the **original KESTREL desktop ImGui menu**, not the YHANA source.

The actual YHANA Android project has already been imported as extracted files under `src/`, `docs/`, `server/`, `tests/`, `tools/` and the other root build/source paths.

To port KESTREL's exact UI, review `kestrel/assets/CREDITS.txt` first and exclude assets with explicit redistribution restrictions from any public source or release. Retain required third-party licenses. Reuse original layout/widgets/animations and adapt only desktop-bound Win32/DirectX device, window and texture code for native Android/ES 3.

See `PORTING_CONTEXT.md` for the technical handoff.

# Import of original KESTREL source

The source archive is attached in the ChatGPT project conversation as `@imguisource_bot.zip` and is **not** included in this Git branch.

To import after obtaining the uploaded archive:

1. Verify SHA-256: `0bd6f0f3320ad2c33bebeabfd80d9e7aabf3b051a79e43491fa8fd57c2ecd960`.
2. Extract the `kestrel/` root into a working directory.
3. Review `kestrel/assets/CREDITS.txt` before committing any assets.
4. Do not redistribute `kestrel/assets/images/backdrop.jpg`, `kestrel/assets/images/skins/`, `kestrel/assets/models/` or the Valve-owned `kestrel/framework/data/weapons/weapon_*.h` silhouettes.
5. Bring in original `framework/app`, `framework/helpers`, `framework/pages`, `framework/theme`, licensed `framework/data/fonts`, and needed `thirdparty/imgui` files.
6. Keep original license files, including `kestrel/thirdparty/imgui/LICENSE.txt` and the included font OFL notices.
7. Build the Android host separately; original `Kestrel.vcxproj`, Win32 host and DX11 backend are Windows-only.
8. Commit source import and renderer/Android adaptation in distinct commits for easy review.

### Important

This branch currently contains documentation only. It does not include the original archive's source. The GitHub connector available in the originating conversation could not transmit the local binary ZIP directly, and no substitute or fabricated source upload was performed.

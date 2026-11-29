# Online edition releases

One ETHNIR panel publishes three independent signed ARM64 editions. The admin uploads into the Noir, Lite or SHAICOM slot. The launcher fetches /online-release.php?action=catalog over HTTPS, verifies each signed envelope against LicenseRoot, and shows only available editions. The selected release is downloaded by its immutable release ID and size/SHA-256 checked before it is loaded. One edition per process; restart to switch.

The panel overlay is deployed beside the existing admin.php and config.php. Keep private/ and data/ intact. Downloads follow the supplied reference panel's public read-only model; the signed manifest protects integrity, not download entitlement. Native license checks remain unchanged.

Noir = main. Lite = feature/ethnir-lite-online (based on 1c56a4f). SHAICOM = feat/lite-sakuga-vfx. Build each native library separately and select its corresponding edition when uploading. All launcher builds use the same catalog. Android runtime compatibility across editions needs real-device validation.

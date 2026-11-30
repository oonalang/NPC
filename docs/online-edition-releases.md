# Online edition releases

One ETHNIR panel publishes three independent signed ARM64 editions. The admin uploads into the Noir, Lite or SHAICOM slot. The launcher fetches /online-release.php?action=catalog over HTTPS, verifies each signed envelope against LicenseRoot, and shows only available editions. The selected release is downloaded by its immutable release ID and size/SHA-256 checked before it is loaded. One edition per process; restart to switch.

The panel overlay is deployed beside the existing admin.php and config.php. Keep private/ and data/ intact. Downloads follow the supplied reference panel's public read-only model; the signed manifest protects integrity, not download entitlement. Native license checks remain unchanged.

Noir = main. Lite = feature/ethnir-lite-online (based on 1c56a4f). SHAICOM = feat/lite-sakuga-vfx. Build each native library separately and select its corresponding edition when uploading. All launcher builds use the same catalog. Android runtime compatibility across editions needs real-device validation.

## Availability

Uploaded editions can be Active, Maintenance or Down. Status is signed alongside the release metadata. The launcher shows all uploaded editions, disables unavailable rows and offers Refresh. No download starts without a selection, even for a single active edition. The selected release is rechecked against the catalog before using a cached library and after downloading new bytes. The server refuses new binary requests while inactive. This does not stop a process already running; deploy the updated panel and launcher together. Use a clean launcher build and verify the edition picker before testing native loading.

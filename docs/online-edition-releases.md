# Online edition releases

The ETHNIR panel publishes signed ARM64 releases for Noir, Lite, SHAICOM and SHAISIM. The picker fetches `/online-release.php?action=catalog` over HTTPS and verifies each signed envelope against `LicenseRoot`. When a published category has no envelope in the catalog, the picker verifies it through that edition's `action=manifest` endpoint. The picker uses the panel's category labels and optional HTTPS background video. The video can continue while the picker shows download progress.

The launcher downloads the selected release by its immutable release ID and checks its size and SHA-256 digest before loading. Restart the app to switch editions.

The panel overlay is deployed beside the existing admin.php and config.php. Keep private/ and data/ intact. Downloads follow the supplied reference panel's public read-only model; the signed manifest protects integrity, not download entitlement. Native license checks remain unchanged.

Noir = main. Lite = feature/ethnir-lite-online (based on 1c56a4f). SHAICOM = feat/lite-sakuga-vfx. Build each native library separately and select its corresponding edition when uploading. All launcher builds use the same catalog. Android runtime compatibility across editions needs real-device validation.

## Availability

Uploaded editions can be Active, Maintenance or Down. Status is signed alongside the release metadata. The launcher disables inactive rows and offers Refresh. A download starts after selection. Before using a cached library and after downloading new bytes, the launcher verifies a fresh signed manifest for the selected edition. The server refuses new binary requests while inactive. Use a clean launcher build and verify the edition picker before testing native loading.

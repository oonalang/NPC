package com.android.support;

/** Public panel routes. Signing roots live in LicenseRoot, never in downloaded metadata. */
final class PanelConfig {
    static final String HOST = "shaii.x10.mx";
    static final String BASE = "https://" + HOST;
    static final String RELEASE_API = BASE + "/loader/catalog";
    static final String LICENSE_API = BASE + "/connect";
    private PanelConfig() {}
}

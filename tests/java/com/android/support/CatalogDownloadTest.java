package com.android.support;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.InputStream;
import java.net.URL;
import java.net.URLConnection;
import java.net.URLStreamHandler;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.cert.Certificate;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;
import org.junit.Before;
import org.junit.BeforeClass;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.annotation.Config;
import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(manifest = Config.NONE, sdk = 29)
public final class CatalogDownloadTest {
    private static final Map<String, byte[]> responses = new HashMap<>();
    private static Runnable afterDownload;
    private static int downloads;
    @BeforeClass public static void transport() {
        URL.setURLStreamHandlerFactory(protocol -> !"https".equals(protocol) ? null : new URLStreamHandler() {
            @Override protected URLConnection openConnection(URL url) {
                return new HttpsURLConnection(url) {
                    @Override public int getResponseCode() { return responses.containsKey(url.toString()) ? 200 : 404; }
                    @Override public String getContentType() { return url.toString().equals(OnlineRelease.API) ? "text/plain" : "application/json"; }
                    @Override public InputStream getInputStream() {
                        boolean binary = url.getPath().endsWith("/download"); if (binary) ++downloads;
                        return new ByteArrayInputStream(responses.get(url.toString())) {
                            @Override public void close() { if (binary && afterDownload != null) afterDownload.run(); }
                        };
                    }
                    @Override public void connect() {} @Override public void disconnect() {} @Override public boolean usingProxy() { return false; }
                    @Override public String getCipherSuite() { return "fixture"; }
                    @Override public Certificate[] getLocalCertificates() { return null; }
                    @Override public Certificate[] getServerCertificates() { return null; }
                };
            }
        });
    }
    @Before public void setup() throws Exception {
        responses.clear(); afterDownload = null; downloads = 0;
        responses.put(OnlineRelease.API, TestReleases.catalogBytes("ACTIVE"));
        for (String id : new String[]{"lite", "shaicom"}) {
            OnlineRelease release = TestReleases.release(id, "active");
            responses.put(OnlineRelease.BASE + "/libraries/" + release.name + "/manifest", TestReleases.envelope(TestReleases.claims(id, "active")).toString().getBytes(StandardCharsets.UTF_8));
            responses.put(release.downloadUrl, TestReleases.binary(id));
        }
    }
    private interface Operation { void run() throws Exception; }
    private static void rejected(Operation operation) throws Exception {
        try { operation.run(); fail("Untrusted or unavailable release accepted"); }
        catch (java.io.IOException | java.security.GeneralSecurityException expected) {}
    }
    @Test public void acceptsPanelCatalogAndRejectsTamperingAndOtherOrigins() throws Exception {
        OnlineRelease.Catalog catalog = OnlineRelease.fetchCatalog(); assertEquals(2, catalog.releases.size()); assertEquals(0, catalog.unavailable);
        JSONObject wrong = TestReleases.claims("lite", "active"); wrong.put("download_url", "https://ethnir.x10.mx/library.so");
        final JSONObject badUrl = wrong; rejected(() -> OnlineRelease.verify(TestReleases.envelope(badUrl)));
        wrong = TestReleases.envelope(TestReleases.claims("lite", "active")); wrong.put("key_id", LicenseRoot.KEY_ID);
        final JSONObject badKey = wrong; rejected(() -> OnlineRelease.verify(badKey));
        JSONObject tampered = TestReleases.envelope(TestReleases.claims("lite", "active")); tampered.put("payload", tampered.getString("payload").replaceFirst("e", "a"));
        rejected(() -> OnlineRelease.verify(tampered));
        rejected(() -> OnlineRelease.open("http://shaii.x10.mx/loader/catalog"));
        rejected(() -> OnlineRelease.open("https://ethnir.x10.mx/loader/catalog"));
        rejected(() -> OnlineRelease.open("https://shaii.x10.mx:444/loader/catalog"));
        responses.put(OnlineRelease.API, TestReleases.catalogBytes("MAINTENANCE"));
        assertFalse(OnlineRelease.fetchCatalog().releases.get(0).active());
        rejected(() -> TestReleases.release("lite", "active").requireCurrentActive());
    }
    @Test public void keepsSeparateVerifiedCachesAndReusesOnlyCurrentRelease() throws Exception {
        File files = Files.createTempDirectory("library-store").toFile();
        OnlineRelease lite = TestReleases.release("lite", "active"), other = TestReleases.release("shaicom", "active");
        File first = LibraryStore.prepare(files, lite, percent -> assertTrue(percent >= 0 && percent <= 100));
        File second = LibraryStore.prepare(files, other, percent -> {});
        assertNotEquals(first, second); assertTrue(lite.matches(first)); assertTrue(other.matches(second)); assertEquals(2, downloads);
        assertEquals(first, LibraryStore.prepare(files, lite, percent -> fail("Cached library redownloaded"))); assertEquals(2, downloads);
        responses.remove(OnlineRelease.BASE + "/libraries/" + lite.name + "/manifest");
        rejected(() -> LibraryStore.prepare(files, lite, percent -> {})); assertTrue(lite.matches(first));
    }
    @Test public void preservesOldFileAndCleansPartialDownloadsOnCorruptionOrMaintenance() throws Exception {
        File files = Files.createTempDirectory("library-failure").toFile(); OnlineRelease release = TestReleases.release("lite", "active");
        File library = LibraryStore.library(files, release); library.getParentFile().mkdirs(); byte[] old = {1, 2, 3}; Files.write(library.toPath(), old);
        byte[] corrupt = TestReleases.binary("lite"); corrupt[50] ^= 1; responses.put(release.downloadUrl, corrupt);
        rejected(() -> LibraryStore.prepare(files, release, percent -> {})); assertArrayEquals(old, Files.readAllBytes(library.toPath()));
        responses.put(release.downloadUrl, TestReleases.binary("lite"));
        afterDownload = () -> { try { responses.put(OnlineRelease.API, TestReleases.catalogBytes("MAINTENANCE")); } catch (Exception error) { throw new RuntimeException(error); } };
        rejected(() -> LibraryStore.prepare(files, release, percent -> {})); assertArrayEquals(old, Files.readAllBytes(library.toPath()));
        assertEquals(0, Arrays.stream(library.getParentFile().list()).filter(name -> name.endsWith(".new")).count());
    }
}

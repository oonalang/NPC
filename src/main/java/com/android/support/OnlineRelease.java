package com.android.support;

import android.util.Base64;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import org.json.JSONException;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.io.IOException;
import java.net.URL;
import java.net.UnknownHostException;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.KeyFactory;
import java.security.MessageDigest;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLException;

/** SHAI's Base64 catalog plus its independently signed Online LIB manifests. */
final class OnlineRelease {
    static final String BASE = PanelConfig.BASE;
    static final String API = PanelConfig.RELEASE_API;
    static final long MAX_LIBRARY = 10L * 1024 * 1024;
    private static final int MAX_CATALOG = 65536, MAX_ENTRIES = 32;
    private static final String NAME = "[A-Za-z0-9][A-Za-z0-9_-]{0,119}\\.so";
    private static final Pattern DOWNLOAD = Pattern.compile("/libraries/(" + NAME + ")(?:/([0-9a-f]{32}))?/download");
    final String name, label, version, downloadUrl, status;
    final long length;
    private final byte[] hash;

    private OnlineRelease(String name, String label, String version, String url, long length, byte[] hash, String status) {
        this.name = name; this.label = label; this.version = version; this.downloadUrl = url;
        this.length = length; this.hash = hash; this.status = status;
    }

    static HttpsURLConnection open(String address) throws IOException {
        URL url = new URL(address);
        requireOrigin(url);
        HttpsURLConnection connection = (HttpsURLConnection) url.openConnection();
        connection.setInstanceFollowRedirects(false); connection.setConnectTimeout(10000);
        connection.setReadTimeout(25000); connection.setUseCaches(false);
        try {
            int status = connection.getResponseCode();
            if (status != 200) throw new HttpFailure(status);
            return connection;
        } catch (IOException | RuntimeException error) { connection.disconnect(); throw error; }
    }

    private static void requireOrigin(URL url) throws IOException {
        if (!"https".equals(url.getProtocol()) || !PanelConfig.HOST.equals(url.getHost()) ||
            url.getUserInfo() != null || url.getRef() != null || (url.getPort() != -1 && url.getPort() != 443))
            throw new IOException("Release host rejected");
    }

    private static final class HttpFailure extends IOException {
        final int status;
        HttpFailure(int status) { super("HTTP " + status); this.status = status; }
    }

    private static byte[] bounded(InputStream input, int limit) throws IOException {
        try (InputStream stream = input; ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[1024]; int read;
            while ((read = stream.read(buffer)) != -1) {
                if (output.size() + read > limit) throw new IOException("Catalog too large");
                output.write(buffer, 0, read);
            }
            return output.toByteArray();
        }
    }

    private static byte[] canonical64(String value, int limit) throws GeneralSecurityException {
        if (value.length() > limit) throw new GeneralSecurityException("Envelope size");
        try {
            byte[] bytes = Base64.decode(value, Base64.DEFAULT);
            if (!Base64.encodeToString(bytes, Base64.NO_WRAP).equals(value)) throw new GeneralSecurityException("Envelope encoding");
            return bytes;
        } catch (IllegalArgumentException error) { throw new GeneralSecurityException("Envelope encoding", error); }
    }

    static OnlineRelease verify(JSONObject envelope) throws GeneralSecurityException, JSONException {
        if (!"RSA-PKCS1-v1_5-SHA256".equals(envelope.getString("algorithm")) ||
            !LicenseRoot.RELEASE_KEY_ID.equals(envelope.getString("key_id"))) throw new GeneralSecurityException("Signing key mismatch");
        byte[] payload = canonical64(envelope.getString("payload"), 8192);
        byte[] sig = canonical64(envelope.getString("signature"), 2048);
        Signature verifier = Signature.getInstance("SHA256withRSA");
        verifier.initVerify(KeyFactory.getInstance("RSA").generatePublic(new X509EncodedKeySpec(
            Base64.decode(LicenseRoot.PUBLIC_KEY, Base64.DEFAULT))));
        verifier.update(payload);
        if (!verifier.verify(sig)) throw new GeneralSecurityException("Signature rejected");
        JSONObject data = new JSONObject(new String(payload, StandardCharsets.UTF_8));
        String name = data.getString("name"), id = data.getString("release_id"), version = data.getString("version"),
            digest = data.getString("sha256"), url = data.getString("download_url"), status = data.getString("status");
        long length = data.getLong("size");
        String expected = BASE + "/libraries/" + name + "/" + id + "/download";
        if (data.getInt("schema") != 1 || data.getInt("elf_machine") != 183 || !name.matches(NAME) ||
            !("active".equals(status) || "maintenance".equals(status) || "down".equals(status)) ||
            !id.matches("[0-9a-f]{32}") || !digest.matches("[0-9a-f]{64}") ||
            !version.matches("[A-Za-z0-9][A-Za-z0-9._+-]{0,49}") || length < 64 || length > MAX_LIBRARY || !expected.equals(url))
            throw new GeneralSecurityException("Release claims rejected");
        byte[] hash = new byte[32];
        for (int i = 0; i < hash.length; i++) hash[i] = (byte) Integer.parseInt(digest.substring(i * 2, i * 2 + 2), 16);
        return new OnlineRelease(name, name.substring(0, name.length() - 3), version, url, length, hash, status);
    }

    static final class Catalog {
        final List<OnlineRelease> releases;
        final int unavailable;
        Catalog(List<OnlineRelease> releases, int unavailable) {
            this.releases = Collections.unmodifiableList(new ArrayList<>(releases)); this.unavailable = unavailable;
        }
        String categoryLabel(OnlineRelease release) { return release.label; }
    }

    static final class Descriptor {
        final String name, label, status, downloadUrl;
        final boolean arm64;
        Descriptor(String name, String label, String status, String downloadUrl, boolean arm64) {
            this.name = name; this.label = label; this.status = status; this.downloadUrl = downloadUrl; this.arm64 = arm64;
        }
    }

    static Catalog fetchCatalog() throws IOException, GeneralSecurityException, JSONException {
        List<OnlineRelease> releases = new ArrayList<>(); int unavailable = 0;
        for (Descriptor entry : descriptors()) {
            if (!entry.arm64) { ++unavailable; continue; }
            try { releases.add(fetchManifest(entry.name).withDescriptor(entry)); }
            catch (IOException | GeneralSecurityException | JSONException failure) {
                ++unavailable; Log.w("ShaiiLauncher", "Unable to verify published library " + entry.name, failure);
            }
        }
        return new Catalog(releases, unavailable);
    }

    private static List<Descriptor> descriptors() throws IOException, GeneralSecurityException, JSONException {
        return parseCatalog(fetch(API, false));
    }

    static List<Descriptor> parseCatalog(byte[] bytes) throws GeneralSecurityException, JSONException {
        String encoded = new String(bytes, StandardCharsets.US_ASCII).trim();
        JSONObject catalog = new JSONObject(new String(canonical64(encoded, MAX_CATALOG), StandardCharsets.UTF_8));
        JSONObject meta = catalog.getJSONObject("META");
        if (meta.optInt("APP_VERSION_CODE", 1) > 1) throw new GeneralSecurityException("Launcher update required");
        JSONArray data = catalog.getJSONArray("DATA");
        if (data.length() > MAX_ENTRIES) throw new GeneralSecurityException("Catalog size");
        List<Descriptor> entries = new ArrayList<>(); HashSet<String> names = new HashSet<>();
        for (int i = 0; i < data.length(); ++i) {
            JSONObject item = data.getJSONObject(i);
            String status = item.getString("STATUS");
            if ("DISABLED".equals(status)) continue;
            if (!"ACTIVE".equals(status) && !"MAINTENANCE".equals(status)) throw new GeneralSecurityException("Catalog status");
            String download = item.getString("DOWNLOAD"), name;
            try {
                URL url = new URL(download); requireOrigin(url);
                Matcher route = DOWNLOAD.matcher(url.getPath());
                if (url.getQuery() != null || !route.matches()) throw new IOException("Unmanaged library URL");
                name = route.group(1);
            } catch (IOException invalid) { throw new GeneralSecurityException("Publish catalog libraries through Online LIB", invalid); }
            if (!names.add(name)) throw new GeneralSecurityException("Duplicate library");
            String label = item.getString("NAME").trim();
            if (label.isEmpty() || label.length() > 80 || label.matches(".*[\\x00-\\x1f\\x7f].*")) label = name;
            if (!PanelConfig.LICENSE_API.equals(item.getString("URL"))) throw new GeneralSecurityException("Catalog panel mismatch");
            entries.add(new Descriptor(name, label, "ACTIVE".equals(status) ? "active" : "maintenance", download,
                "64bit".equals(item.getString("ARCH"))));
        }
        return Collections.unmodifiableList(entries);
    }

    OnlineRelease withDescriptor(Descriptor entry) throws GeneralSecurityException {
        if (!name.equals(entry.name) || (!entry.downloadUrl.equals(BASE + "/libraries/" + name + "/download") &&
                !entry.downloadUrl.equals(downloadUrl))) throw new GeneralSecurityException("Catalog release mismatch");
        return new OnlineRelease(name, entry.label, version, downloadUrl, length, hash, active() ? entry.status : status);
    }

    static OnlineRelease fetchManifest(String name) throws IOException, GeneralSecurityException, JSONException {
        if (!name.matches(NAME)) throw new GeneralSecurityException("Invalid library name");
        OnlineRelease release = verify(new JSONObject(new String(fetch(BASE + "/libraries/" + name + "/manifest", true), StandardCharsets.UTF_8)));
        if (!name.equals(release.name)) throw new GeneralSecurityException("Unexpected manifest library");
        return release;
    }

    private static byte[] fetch(String address, boolean json) throws IOException {
        HttpsURLConnection connection = open(address);
        try {
            String type = connection.getContentType();
            if (type == null || !type.toLowerCase(Locale.US).startsWith(json ? "application/json" : "text/plain"))
                throw new IOException("Unexpected panel response type");
            return bounded(connection.getInputStream(), json ? 16384 : MAX_CATALOG);
        } finally { connection.disconnect(); }
    }

    boolean active() { return "active".equals(status); }
    String statusLabel() { return active() ? "Active" : "maintenance".equals(status) ? "Maintenance" : "Down"; }

    void requireCurrentActive() throws IOException, GeneralSecurityException, JSONException {
        OnlineRelease current = fetchManifest(name);
        if (!active() || !current.active() || !downloadUrl.equals(current.downloadUrl) || length != current.length ||
            !MessageDigest.isEqual(hash, current.hash)) throw new ReleaseUnavailable();
        for (Descriptor entry : descriptors()) {
            if (name.equals(entry.name) && entry.arm64 && "active".equals(entry.status)) {
                current.withDescriptor(entry); return;
            }
        }
        throw new ReleaseUnavailable();
    }

    private static final class ReleaseUnavailable extends IOException {
        ReleaseUnavailable() { super("Library unavailable or changed"); }
    }

    boolean matches(File file) throws IOException, GeneralSecurityException {
        if (!file.isFile() || file.length() != length) return false;
        MessageDigest digest = MessageDigest.getInstance("SHA-256"); byte[] buffer = new byte[16384]; long count = 0;
        try (FileInputStream input = new FileInputStream(file)) {
            int read;
            while ((read = input.read(buffer)) != -1) { count += read; if (count > length) return false; digest.update(buffer, 0, read); }
        }
        return count == length && file.length() == length && MessageDigest.isEqual(hash, digest.digest());
    }

    static String describe(Exception error) {
        if (error instanceof ReleaseUnavailable) return "This library is unavailable or has changed. Refresh the library list.";
        if (error instanceof HttpFailure) {
            int code = ((HttpFailure) error).status;
            return code == 404 ? "This library is no longer available. Refresh the library list." : "Panel returned HTTP " + code + ".";
        }
        if (error instanceof UnknownHostException) return "Could not resolve the panel.";
        if (error instanceof SocketTimeoutException) return "The panel did not answer in time.";
        if (error instanceof SSLException) return "The phone rejected the panel's TLS certificate.";
        if (error instanceof GeneralSecurityException) return "The published library could not be verified. Contact support.";
        if (error instanceof JSONException) return "The panel returned an invalid catalog.";
        if (error instanceof IOException && error.getMessage() != null) return "Unable to retrieve the library: " + error.getMessage();
        return "Unable to retrieve the library. Check the panel and connection.";
    }
}

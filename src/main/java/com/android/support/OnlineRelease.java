package com.android.support;

import android.util.Base64;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.UnknownHostException;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLException;

final class OnlineRelease {
    static final String BASE = "https://ethnir.x10.mx";
    static final String API = BASE + "/loader/catalog";
    static final long MAX_LIBRARY = 64L * 1024L * 1024L;
    private static final int MAX_CATALOG = 262144;
    final String edition, name, label, version, downloadUrl, status;
    final long length;
    private final boolean knownLength;
    private final byte[] hash;

    private OnlineRelease(String edition, String label, String version, String url,
                          String status, long length, boolean knownLength, byte[] hash) {
        this.edition = edition;
        this.name = "libshai-" + edition + ".so";
        this.label = label;
        this.version = version;
        this.downloadUrl = url;
        this.status = status;
        this.length = length;
        this.knownLength = knownLength;
        this.hash = hash;
    }

    private static URL validateHttps(String value) throws IOException {
        if (value == null || value.length() < 10 || value.length() > 2048)
            throw new IOException("Invalid HTTPS address");
        URL url = new URL(value);
        if (!"https".equalsIgnoreCase(url.getProtocol()) || url.getHost().isEmpty()
            || url.getUserInfo() != null || (url.getPort() != -1 && url.getPort() != 443)
            || url.getRef() != null)
            throw new IOException("Only direct HTTPS downloads are supported");
        return url;
    }

    static HttpsURLConnection open(String address) throws IOException {
        HttpsURLConnection connection = (HttpsURLConnection) validateHttps(address).openConnection();
        connection.setInstanceFollowRedirects(false);
        connection.setConnectTimeout(10000);
        connection.setReadTimeout(25000);
        connection.setUseCaches(false);
        try {
            int status = connection.getResponseCode();
            if (status != HttpURLConnection.HTTP_OK) throw new HttpFailure(status);
            return connection;
        } catch (IOException error) {
            connection.disconnect();
            throw error;
        } catch (RuntimeException error) {
            connection.disconnect();
            throw error;
        }
    }

    private static final class HttpFailure extends IOException {
        final int status;
        HttpFailure(int status) { super("HTTP " + status); this.status = status; }
    }

    private static byte[] bounded(InputStream input, int limit) throws IOException {
        try (InputStream stream = input; ByteArrayOutputStream buffer = new ByteArrayOutputStream()) {
            byte[] bytes = new byte[4096];
            int read;
            while ((read = stream.read(bytes)) != -1) {
                if (buffer.size() > limit - read) throw new IOException("Catalog exceeds size limit");
                buffer.write(bytes, 0, read);
            }
            return buffer.toByteArray();
        }
    }

    private static String editionFor(String label) throws GeneralSecurityException {
        String flat = label.toLowerCase(Locale.US).replaceAll("[^a-z0-9]", "");
        if (flat.contains("shaicomopt")) return "shaicomopt";
        if (flat.contains("shaicom")) return "shaicom";
        if (flat.contains("shaisim")) return "shaisim";
        if (flat.contains("noir")) return "noir";
        if (flat.contains("lite")) return "lite";
        String slug = label.toLowerCase(Locale.US).replaceAll("[^a-z0-9]+", "-").replaceAll("^-|-$", "");
        if (!slug.matches("[a-z0-9][a-z0-9-]{0,47}"))
            throw new GeneralSecurityException("Invalid release label");
        return slug;
    }

    private static byte[] parseHash(String value) throws GeneralSecurityException {
        if (value.isEmpty()) return null;
        if (!value.matches("[0-9a-fA-F]{64}"))
            throw new GeneralSecurityException("Invalid SHA-256 metadata");
        byte[] result = new byte[32];
        for (int i = 0; i < 32; i++)
            result[i] = (byte) Integer.parseInt(value.substring(i * 2, i * 2 + 2), 16);
        return result;
    }

    private static OnlineRelease parseEntry(JSONObject entry)
            throws IOException, JSONException, GeneralSecurityException {
        String label = entry.getString("NAME").trim();
        if (label.isEmpty() || label.length() > 120) throw new GeneralSecurityException("Invalid edition name");
        String edition = editionFor(label);
        String link = entry.getString("DOWNLOAD").trim();
        validateHttps(link);
        if (!"64bit".equals(entry.optString("ARCH", "")))
            throw new GeneralSecurityException("Unsupported ABI");
        if (!"CODMGR".equals(entry.optString("TYPE", "")))
            throw new GeneralSecurityException("License type mismatch");
        String authorization = entry.optString("URL", "");
        if (! (BASE + "/connect").equals(authorization)
            && ! (BASE + "/connect.php").equals(authorization))
            throw new GeneralSecurityException("Unsupported license endpoint");
        String mode = entry.getString("STATUS").toUpperCase(Locale.US);
        if (!"ACTIVE".equals(mode) && !"MAINTENANCE".equals(mode))
            throw new GeneralSecurityException("Edition not published");
        String version = entry.optString("VERSION", "latest");
        if (version.isEmpty()) version = "latest";
        if (version.length() > 50) throw new GeneralSecurityException("Invalid version");
        long declared = entry.optLong("SIZE", 0);
        boolean knownLength = declared > 0;
        if (knownLength && (declared < 64 || declared > MAX_LIBRARY))
            throw new GeneralSecurityException("Invalid library size");
        byte[] hash = parseHash(entry.optString("SHA256", ""));
        return new OnlineRelease(edition, label, version, link, mode.toLowerCase(Locale.US),
            knownLength ? declared : MAX_LIBRARY, knownLength, hash);
    }

    static List<OnlineRelease> catalog() throws IOException, GeneralSecurityException, JSONException {
        HttpsURLConnection connection = open(API);
        byte[] raw;
        try { raw = bounded(connection.getInputStream(), MAX_CATALOG); }
        finally { connection.disconnect(); }
        String envelope = new String(raw, StandardCharsets.US_ASCII).trim();
        byte[] decoded;
        try {
            decoded = Base64.decode(envelope, Base64.DEFAULT);
            if (!Base64.encodeToString(decoded, Base64.NO_WRAP).equals(envelope))
                throw new GeneralSecurityException("Invalid catalog encoding");
        } catch (IllegalArgumentException error) {
            throw new GeneralSecurityException("Invalid catalog encoding", error);
        }
        if (decoded.length > MAX_CATALOG) throw new GeneralSecurityException("Catalog too large");
        JSONObject payload = new JSONObject(new String(decoded, StandardCharsets.UTF_8));
        JSONArray rows = payload.getJSONArray("DATA");
        if (rows.length() > 64) throw new GeneralSecurityException("Too many editions");
        List<OnlineRelease> result = new ArrayList<>();
        HashSet<String> editions = new HashSet<>();
        for (int i = 0; i < rows.length(); i++) {
            JSONObject item = rows.getJSONObject(i);
            String status = item.optString("STATUS", "");
            if (!"ACTIVE".equals(status) && !"MAINTENANCE".equals(status)) continue;
            if (!"64bit".equals(item.optString("ARCH", "")) ||
                !"CODMGR".equals(item.optString("TYPE", ""))) continue;
            OnlineRelease release = parseEntry(item);
            if (!editions.add(release.edition))
                throw new GeneralSecurityException("Duplicate release name " + release.edition);
            result.add(release);
        }
        return result;
    }

    static final class Presentation {
        final String videoUrl;
        final Map<String,String> categories;
        Presentation(String videoUrl, Map<String,String> categories) {
            this.videoUrl = videoUrl;
            this.categories = Collections.unmodifiableMap(new LinkedHashMap<>(categories));
        }
    }

    // The current panel exposes no launcher video or category endpoint.
    static Presentation presentation() {
        return new Presentation("", Collections.<String,String>emptyMap());
    }

    boolean active() { return "active".equals(status); }
    String statusLabel() { return active() ? "Active" : "Maintenance"; }
    boolean hasVerifiableMetadata() { return hash != null; }

    void requireCurrentActive() throws IOException, GeneralSecurityException, JSONException {
        for (OnlineRelease fresh : catalog()) {
            if (!edition.equals(fresh.edition)) continue;
            if (active() && fresh.active() && name.equals(fresh.name)
                && version.equals(fresh.version) && downloadUrl.equals(fresh.downloadUrl)
                && length == fresh.length && knownLength == fresh.knownLength
                && Arrays.equals(hash, fresh.hash)) return;
            break;
        }
        throw new ReleaseUnavailable();
    }

    private static final class ReleaseUnavailable extends IOException {
        ReleaseUnavailable() { super("Edition unavailable or changed"); }
    }

    boolean matches(File file) throws IOException, GeneralSecurityException {
        if (!file.isFile()) return false;
        long size = file.length();
        if (size < 64 || size > MAX_LIBRARY || (knownLength && size != length)) return false;
        try (FileInputStream input = new FileInputStream(file)) {
            byte[] hdr = new byte[20];
            int total = 0;
            while (total < hdr.length) {
                int read = input.read(hdr, total, hdr.length - total);
                if (read < 0) return false;
                total += read;
            }
            // ELF64 little-endian AArch64 (e_machine = 183).
            if (hdr[0] != 0x7f || hdr[1] != 'E' || hdr[2] != 'L' || hdr[3] != 'F'
                || hdr[4] != 2 || hdr[5] != 1
                || (hdr[18] & 255) != 183 || hdr[19] != 0) return false;
            if (hash == null) return true;
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            digest.update(hdr);
            byte[] chunk = new byte[16384];
            int read;
            while ((read = input.read(chunk)) != -1) digest.update(chunk, 0, read);
            return MessageDigest.isEqual(hash, digest.digest());
        }
    }

    static String describe(Exception failure) {
        if (failure instanceof ReleaseUnavailable)
            return "The selected release changed or went offline. Refresh the catalog.";
        if (failure instanceof HttpFailure) return "Server returned HTTP " + ((HttpFailure)failure).status;
        if (failure instanceof UnknownHostException) return "Could not resolve the SHAI panel or download host.";
        if (failure instanceof SocketTimeoutException) return "The panel or download host timed out.";
        if (failure instanceof SSLException) return "TLS certificate verification failed.";
        if (failure instanceof GeneralSecurityException)
            return "Release metadata or integrity verification failed: " + failure.getMessage();
        if (failure instanceof JSONException) return "The SHAI panel returned malformed catalog JSON.";
        if (failure instanceof IOException && failure.getMessage() != null)
            return "Unable to retrieve the release: " + failure.getMessage();
        return "Unable to retrieve release. Check network and hosting configuration.";
    }
}

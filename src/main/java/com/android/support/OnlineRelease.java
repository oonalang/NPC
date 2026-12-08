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
import java.security.KeyFactory;
import java.security.PublicKey;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;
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
    static final String API = BASE + "/online-release.php?action=launcher-catalog";
    static final long MAX_LIBRARY = 64L * 1024L * 1024L;
    private static final int MAX_CATALOG = 262144;
    final String edition, name, label, version, downloadUrl, status;
    final long length;
    private final boolean knownLength;
    private final byte[] hash;

    private OnlineRelease(String edition, String name, String label, String version, String url,
                          String status, long length, byte[] hash) {
        this.edition = edition;
        this.name = name;
        this.label = label;
        this.version = version;
        this.downloadUrl = url;
        this.status = status;
        this.length = length;
        this.knownLength = true;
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

    private static byte[] decodeCanonical(String encoded, int limit) throws GeneralSecurityException {
        if (encoded == null || encoded.isEmpty() || encoded.length() > limit)
            throw new GeneralSecurityException("Invalid signed manifest encoding");
        byte[] decoded;
        try { decoded = Base64.decode(encoded, Base64.DEFAULT); }
        catch (IllegalArgumentException error) { throw new GeneralSecurityException("Invalid Base64", error); }
        if (!Base64.encodeToString(decoded, Base64.NO_WRAP).equals(encoded))
            throw new GeneralSecurityException("Noncanonical signed metadata");
        return decoded;
    }

    private static byte[] parseHash(String value) throws GeneralSecurityException {
        if (value == null || !value.matches("[0-9a-f]{64}"))
            throw new GeneralSecurityException("Invalid signed SHA-256 hash");
        byte[] result = new byte[32];
        for (int i = 0; i < 32; i++)
            result[i] = (byte) Integer.parseInt(value.substring(i * 2, i * 2 + 2), 16);
        return result;
    }

    private static PublicKey rootKey() throws GeneralSecurityException {
        try {
            byte[] encoded = decodeCanonical(LicenseRoot.PUBLIC_KEY, 2048);
            return KeyFactory.getInstance("RSA").generatePublic(new X509EncodedKeySpec(encoded));
        } catch (GeneralSecurityException error) {
            throw new GeneralSecurityException("Panel signing root is invalid", error);
        }
    }

    private static void validateDownloadUrl(String link, String edition, String id, String game, boolean requireGame)
            throws GeneralSecurityException {
        String prefix = BASE + "/online-release.php?";
        if (!link.startsWith(prefix) || link.length() > 2048)
            throw new GeneralSecurityException("Signed download URL does not match panel");
        HashSet<String> required = new HashSet<>(Arrays.asList(
            "edition=" + edition, "action=download", "id=" + id));
        boolean gameSeen = false;
        for (String part : link.substring(prefix.length()).split("&", -1)) {
            if (part.equals("game=" + game) && !gameSeen) gameSeen = true;
            else if (!required.remove(part))
                throw new GeneralSecurityException("Signed download URL does not match panel");
        }
        if (!required.isEmpty() || (requireGame && !gameSeen))
            throw new GeneralSecurityException("Signed download URL does not match panel");
    }

    private static OnlineRelease parseSigned(JSONObject manifest, JSONObject category, PublicKey root)
            throws JSONException, GeneralSecurityException, IOException {
        if (!"RSA-PKCS1-v1_5-SHA256".equals(manifest.getString("algorithm"))
            || !LicenseRoot.KEY_ID.equals(manifest.getString("key_id")))
            throw new GeneralSecurityException("Unrecognized panel signing key");

        byte[] payload = decodeCanonical(manifest.getString("payload"), 8192);
        byte[] signatureBytes = decodeCanonical(manifest.getString("signature"), 2048);
        Signature verifier = Signature.getInstance("SHA256withRSA");
        verifier.initVerify(root);
        verifier.update(payload);
        if (!verifier.verify(signatureBytes))
            throw new GeneralSecurityException("Panel manifest signature invalid");

        JSONObject meta = new JSONObject(new String(payload, StandardCharsets.UTF_8));
        if (meta.getInt("schema") != 1 || meta.getInt("elf_machine") != 183)
            throw new GeneralSecurityException("Unsupported signed library metadata");
        String edition = meta.getString("edition");
        String name = meta.getString("name");
        String version = meta.getString("version");
        String id = meta.getString("release_id");
        String status = meta.getString("status");
        long length = meta.getLong("size");
        String link = meta.getString("download_url");

        if (!edition.matches("[a-z0-9][a-z0-9-]{0,23}")
            || !name.matches("[A-Za-z0-9][A-Za-z0-9_+\\-]{0,58}\\.so")
            || !id.matches("[0-9a-f]{32}") || version.length() > 50 || version.isEmpty()
            || length < 64 || length > MAX_LIBRARY
            || (!"active".equals(status) && !"maintenance".equals(status) && !"down".equals(status)))
            throw new GeneralSecurityException("Invalid signed release fields");

        if (!"garena".equals(meta.optString("game", "garena"))
            || !"garena".equals(category.optString("game", "garena")))
            throw new GeneralSecurityException("Release is not for Garena");
        validateDownloadUrl(link, edition, id, "garena", false);
        validateHttps(link);

        if (!category.getBoolean("published")
            || !edition.equals(category.getString("id"))
            || !name.equals(category.getString("name"))
            || !id.equals(category.getString("release_id"))
            || !status.equals(category.getString("status")))
            throw new GeneralSecurityException("Panel category and release metadata disagree");

        String label = category.getString("label").trim();
        if (label.length() < 2 || label.length() > 120)
            throw new GeneralSecurityException("Invalid category label");
        return new OnlineRelease(edition, name, label, version, link, status, length,
            parseHash(meta.getString("sha256")));
    }

    static List<OnlineRelease> catalog()
            throws IOException, GeneralSecurityException, JSONException {
        HttpsURLConnection connection = open(API);
        byte[] raw;
        try { raw = bounded(connection.getInputStream(), MAX_CATALOG); }
        finally { connection.disconnect(); }
        JSONObject payload = new JSONObject(new String(raw, StandardCharsets.UTF_8));
        if (payload.getInt("schema") != 1)
            throw new GeneralSecurityException("Unknown ETHNIR catalog schema");
        JSONArray categories = payload.getJSONArray("categories");
        JSONArray manifests = payload.getJSONArray("releases");
        if (categories.length() > 100 || manifests.length() > 100)
            throw new GeneralSecurityException("Panel catalog too large");

        Map<String, JSONObject> byId = new LinkedHashMap<>();
        for (int i = 0; i < categories.length(); i++) {
            JSONObject cat = categories.getJSONObject(i);
            String id = cat.getString("id");
            if (!id.matches("[a-z0-9][a-z0-9-]{0,23}") || byId.put(id, cat) != null)
                throw new GeneralSecurityException("Invalid or repeated category ID");
        }

        PublicKey root = rootKey();
        List<OnlineRelease> result = new ArrayList<>();
        HashSet<String> seen = new HashSet<>();
        for (int i = 0; i < manifests.length(); i++) {
            JSONObject manifest = manifests.getJSONObject(i);
            byte[] signedData = decodeCanonical(manifest.getString("payload"), 8192);
            JSONObject meta = new JSONObject(new String(signedData, StandardCharsets.UTF_8));
            JSONObject category = byId.get(meta.getString("edition"));
            if (category == null)
                throw new GeneralSecurityException("Signed release missing its panel category");
            OnlineRelease release = parseSigned(manifest, category, root);
            if (!seen.add(release.edition))
                throw new GeneralSecurityException("Duplicate signed release");
            result.add(release);
        }
        return result;
    }

    static String[] backgroundVideo() throws IOException, JSONException {
        HttpsURLConnection connection = open(BASE + "/online-release.php?action=catalog");
        byte[] raw;
        try { raw = bounded(connection.getInputStream(), MAX_CATALOG); }
        finally { connection.disconnect(); }
        JSONObject data = new JSONObject(new String(raw, StandardCharsets.UTF_8));
        if (data.getInt("schema") != 1) throw new IOException("Unknown presentation schema");
        String revision = data.getString("revision");
        if (!revision.matches("[0-9a-f]{16}")) throw new IOException("Invalid presentation revision");
        String video = data.getJSONObject("video").optString("url", "").trim();
        if (!video.isEmpty()) {
            URL url = validateHttps(video);
            if (!url.getPath().toLowerCase(Locale.US).endsWith(".mp4"))
                throw new IOException("Invalid background video URL");
        }
        return new String[] { revision, video };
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
    String statusLabel() { return active() ? "Active" : "down".equals(status) ? "Down" : "Maintenance"; }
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

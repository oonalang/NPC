package com.android.support;

import android.util.Base64;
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
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLException;

final class OnlineRelease {
    static final String BASE = "https://ethnir.x10.mx";
    static final String API = BASE + "/online-release.php";
    static final long MAX_LIBRARY = 64L * 1024 * 1024;
    private static final int MAX_CATALOG = 32768;
    final String edition, name, label, version, downloadUrl, status;
    final long length;
    private final byte[] hash;

    private OnlineRelease(String edition, String name, String label, String version, String url, long length, byte[] hash, String status) {
        this.edition=edition; this.name=name; this.label=label; this.version=version;
        this.downloadUrl=url; this.length=length; this.hash=hash; this.status=status;
    }

    private static String expectedName(String edition) throws GeneralSecurityException {
        switch (edition) {
            case "noir": return "libshai-ethnir-noir.so";
            case "lite": return "libethnir-lite.so";
            case "shaicom": return "libshaicom.so";
            default: throw new GeneralSecurityException("Unknown edition");
        }
    }

    private static String label(String edition) {
        switch (edition) {
            case "noir": return "SHAI ETHNIR NOIR";
            case "lite": return "ETHNIR LITE";
            case "shaicom": return "SHAICOM";
            default: throw new IllegalArgumentException("Unknown edition");
        }
    }

    static HttpsURLConnection open(String address) throws IOException {
        URL url=new URL(address);
        if (!url.getProtocol().equals("https") || !url.getHost().equals("ethnir.x10.mx") ||
            url.getUserInfo()!=null || url.getRef()!=null || (url.getPort()!=-1 && url.getPort()!=443))
            throw new IOException("Release host rejected");
        HttpsURLConnection connection=(HttpsURLConnection)url.openConnection();
        connection.setInstanceFollowRedirects(false);
        connection.setConnectTimeout(10000);
        connection.setReadTimeout(25000);
        connection.setUseCaches(false);
        try {
            int status=connection.getResponseCode();
            if(status!=200) throw new HttpFailure(status);
            return connection;
        } catch(IOException error) { connection.disconnect(); throw error; }
        catch(RuntimeException error) { connection.disconnect(); throw error; }
    }

    private static final class HttpFailure extends IOException {
        final int status;
        HttpFailure(int status) { super("HTTP "+status); this.status=status; }
    }

    private static byte[] bounded(InputStream input, int limit) throws IOException {
        try (InputStream stream=input; ByteArrayOutputStream output=new ByteArrayOutputStream()) {
            byte[] buffer=new byte[1024];
            int read;
            while((read=stream.read(buffer))!=-1) {
                if(output.size()+read>limit) throw new IOException("Catalog too large");
                output.write(buffer,0,read);
            }
            return output.toByteArray();
        }
    }

    private static byte[] canonical64(String value, int limit) throws GeneralSecurityException {
        if(value.length()>limit) throw new GeneralSecurityException("Envelope size");
        try {
            byte[] bytes=Base64.decode(value,Base64.DEFAULT);
            if(!Base64.encodeToString(bytes,Base64.NO_WRAP).equals(value)) throw new GeneralSecurityException("Envelope encoding");
            return bytes;
        } catch(IllegalArgumentException error) { throw new GeneralSecurityException("Envelope encoding",error); }
    }

    static OnlineRelease verify(JSONObject envelope) throws GeneralSecurityException, JSONException {
        if(!"RSA-PKCS1-v1_5-SHA256".equals(envelope.getString("algorithm")) ||
            !LicenseRoot.KEY_ID.equals(envelope.getString("key_id"))) throw new GeneralSecurityException("Signing key mismatch");
        byte[] payload=canonical64(envelope.getString("payload"),8192);
        byte[] sig=canonical64(envelope.getString("signature"),2048);
        Signature verifier=Signature.getInstance("SHA256withRSA");
        verifier.initVerify(KeyFactory.getInstance("RSA").generatePublic(new X509EncodedKeySpec(
            Base64.decode(LicenseRoot.PUBLIC_KEY,Base64.DEFAULT))));
        verifier.update(payload);
        if(!verifier.verify(sig)) throw new GeneralSecurityException("Signature rejected");
        JSONObject data=new JSONObject(new String(payload,StandardCharsets.UTF_8));
        String edition=data.getString("edition"), name=data.getString("name"), id=data.getString("release_id"),
            version=data.getString("version"), digest=data.getString("sha256"), url=data.getString("download_url");
        long length=data.getLong("size");
        String status=data.getString("status");
        String expected=API+"?edition="+edition+"&action=download&id="+id;
        if(data.getInt("schema")!=1 || data.getInt("elf_machine")!=183 ||
            !("active".equals(status) || "maintenance".equals(status) || "down".equals(status)) || !name.equals(expectedName(edition)) ||
            !id.matches("[0-9a-f]{32}") || !digest.matches("[0-9a-f]{64}") ||
            !version.matches("[A-Za-z0-9][A-Za-z0-9._+-]{0,49}") ||
            length<64 || length>MAX_LIBRARY || !expected.equals(url))
            throw new GeneralSecurityException("Release claims rejected");
        byte[] hash=new byte[32];
        for(int i=0;i<hash.length;i++) hash[i]=(byte)Integer.parseInt(digest.substring(i*2,i*2+2),16);
        return new OnlineRelease(edition,name,label(edition),version,url,length,hash,status);
    }

    static final class Catalog {
        final List<OnlineRelease> releases;
        final String videoUrl;
        final Map<String, String> categories;

        Catalog(List<OnlineRelease> releases, String videoUrl, Map<String, String> categories) {
            this.releases = Collections.unmodifiableList(releases);
            this.videoUrl = videoUrl;
            this.categories = Collections.unmodifiableMap(categories);
        }
    }

    static List<OnlineRelease> catalog() throws IOException, GeneralSecurityException, JSONException {
        return fetchCatalog().releases;
    }

    static Catalog fetchCatalog() throws IOException, GeneralSecurityException, JSONException {
        HttpsURLConnection connection=open(API+"?action=catalog");
        byte[] bytes;
        try {
            String type=connection.getContentType();
            if(type==null || !type.toLowerCase(java.util.Locale.US).startsWith("application/json"))
                throw new IOException("Expected catalog JSON; server returned "+type);
            bytes=bounded(connection.getInputStream(),MAX_CATALOG);
        } finally { connection.disconnect(); }
        return parseCatalog(bytes);
    }

    static Catalog parseCatalog(byte[] bytes) throws GeneralSecurityException, JSONException {
        if (bytes.length > MAX_CATALOG) throw new GeneralSecurityException("Catalog size");
        JSONObject catalog=new JSONObject(new String(bytes,StandardCharsets.UTF_8));
        JSONArray entries=catalog.getJSONArray("releases");
        if(catalog.getInt("schema")!=1 || entries.length()>3) throw new GeneralSecurityException("Catalog schema");
        List<OnlineRelease> releases=new ArrayList<>();
        HashSet<String> seen=new HashSet<>();
        for(int i=0;i<entries.length();i++) {
            OnlineRelease release=verify(entries.getJSONObject(i));
            if(!seen.add(release.edition)) throw new GeneralSecurityException("Duplicate edition");
            releases.add(release);
        }
        Map<String, String> categories = new LinkedHashMap<>();
        JSONArray descriptions = catalog.optJSONArray("categories");
        if (descriptions != null) {
            for (int i = 0; i < descriptions.length(); ++i) {
                JSONObject description = descriptions.optJSONObject(i);
                if (description == null) continue;
                String edition = description.optString("id", "");
                String name = description.optString("label", "").trim();
                if (seen.contains(edition) && !name.isEmpty() && name.length() <= 80 && !categories.containsKey(edition))
                    categories.put(edition, name);
            }
        }
        JSONObject video = catalog.optJSONObject("video");
        return new Catalog(releases, video != null ? httpsVideo(video.optString("url", "")) : "", categories);
    }

    private static String httpsVideo(String url) {
        if (url.isEmpty() || url.length() > 2048) return "";
        try {
            URL parsed = new URL(url);
            if ("https".equals(parsed.getProtocol()) && !parsed.getHost().isEmpty() && parsed.getUserInfo() == null &&
                parsed.getRef() == null && (parsed.getPort() == -1 || parsed.getPort() == 443)) return url;
        } catch (IOException invalidUrl) {
        }
        return "";
    }

    boolean active() { return "active".equals(status); }

    String statusLabel() {
        if (active()) return "Active";
        return "maintenance".equals(status) ? "Maintenance" : "Down";
    }

    void requireCurrentActive() throws IOException, GeneralSecurityException, JSONException {
        for (OnlineRelease current:catalog()) {
            if (edition.equals(current.edition)) {
                if (active() && current.active() && downloadUrl.equals(current.downloadUrl) &&
                    length==current.length && MessageDigest.isEqual(hash,current.hash)) return;
                throw new ReleaseUnavailable();
            }
        }
        throw new ReleaseUnavailable();
    }

    private static final class ReleaseUnavailable extends IOException {
        ReleaseUnavailable() { super("Edition unavailable or changed"); }
    }

    boolean matches(File file) throws IOException,GeneralSecurityException {
        if(!file.isFile() || file.length()!=length) return false;
        MessageDigest digest=MessageDigest.getInstance("SHA-256");
        byte[] buffer=new byte[16384];
        long count=0;
        try(FileInputStream input=new FileInputStream(file)) {
            int read;
            while((read=input.read(buffer))!=-1) {
                count+=read;
                if(count>length) return false;
                digest.update(buffer,0,read);
            }
        }
        return count==length && file.length()==length && MessageDigest.isEqual(hash,digest.digest());
    }

    static String describe(Exception error) {
        if(error instanceof ReleaseUnavailable) return "This edition is unavailable or has changed. Refresh the edition list.";
        if(error instanceof HttpFailure) {
            int code=((HttpFailure)error).status;
            return code==404 ? "This edition is no longer available. Refresh the edition list."
                : "Release server returned HTTP "+code+".";
        }
        if(error instanceof UnknownHostException) return "Could not resolve the release server.";
        if(error instanceof SocketTimeoutException) return "The release server did not answer in time.";
        if(error instanceof SSLException) return "The phone rejected the release server's TLS certificate.";
        if(error instanceof GeneralSecurityException) return "Build signature or contents could not be verified. Check the signing key and re-upload the release.";
        if(error instanceof JSONException) return "The release server returned an invalid catalog.";
        if(error instanceof IOException && error.getMessage()!=null)
            return "Unable to retrieve the release: "+error.getMessage();
        return "Unable to retrieve the release. Check the server and connection.";
    }
}

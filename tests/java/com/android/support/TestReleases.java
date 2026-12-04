package com.android.support;

import android.util.Base64;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.security.KeyFactory;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.Signature;
import java.security.spec.PKCS8EncodedKeySpec;
import org.json.JSONArray;
import org.json.JSONObject;

final class TestReleases {
    static byte[] binary(String edition) { return (edition + new String(new char[128]).replace('\0', 'x')).getBytes(StandardCharsets.UTF_8); }
    static JSONObject claims(String edition, String status) throws Exception {
        String name = edition.equals("lite") ? "libethnir-lite.so" : edition.equals("noir") ? "libshai-ethnir-noir.so"
            : edition.equals("shaicom") ? "libshaicom.so" : "SHAISIM.so";
        String id = edition.equals("lite") ? "11111111111111111111111111111111" : "22222222222222222222222222222222";
        byte[] bytes = binary(edition);
        StringBuilder hash = new StringBuilder();
        for (byte b : MessageDigest.getInstance("SHA-256").digest(bytes)) hash.append(String.format("%02x", b & 255));
        return new JSONObject().put("schema", 1).put("elf_machine", 183).put("edition", edition)
            .put("name", name).put("version", "1.2.0").put("release_id", id).put("status", status)
            .put("size", bytes.length).put("sha256", hash.toString())
            .put("download_url", OnlineRelease.BASE + "/libraries/" + name + "/" + id + "/download");
    }
    static JSONObject envelope(JSONObject claims) throws Exception {
        byte[] payload = claims.toString().getBytes(StandardCharsets.UTF_8);
        PrivateKey key = KeyFactory.getInstance("RSA").generatePrivate(new PKCS8EncodedKeySpec(
            Files.readAllBytes(Paths.get(System.getProperty("launcher.test.key")))));
        Signature signer = Signature.getInstance("SHA256withRSA"); signer.initSign(key); signer.update(payload);
        return new JSONObject().put("algorithm", "RSA-PKCS1-v1_5-SHA256").put("key_id", LicenseRoot.RELEASE_KEY_ID)
            .put("payload", Base64.encodeToString(payload, Base64.NO_WRAP))
            .put("signature", Base64.encodeToString(signer.sign(), Base64.NO_WRAP));
    }
    static OnlineRelease release(String edition, String status) throws Exception { return OnlineRelease.verify(envelope(claims(edition, status))); }
    static String name(String id) { return id.equals("lite") ? "libethnir-lite.so" : id.equals("noir") ? "libshai-ethnir-noir.so" : id.equals("shaicom") ? "libshaicom.so" : "SHAISIM.so"; }
    static OnlineRelease.Catalog catalog() throws Exception {
        java.util.List<OnlineRelease> list = new java.util.ArrayList<>();
        for (String id : new String[]{"lite", "noir", "shaicom", "shaisim"}) {
            OnlineRelease release = release(id, id.equals("noir") ? "maintenance" : id.equals("shaisim") ? "down" : "active");
            list.add(release.withDescriptor(new OnlineRelease.Descriptor(release.name, id.equals("lite") ? "Lite library" : id,
                "active", OnlineRelease.BASE + "/libraries/" + release.name + "/download", true)));
        }
        return new OnlineRelease.Catalog(list, 0);
    }
    static byte[] catalogBytes(String status) throws Exception {
        JSONArray rows = new JSONArray();
        for (String id : new String[]{"lite", "shaicom"}) {
            rows.put(new JSONObject().put("NAME", id).put("DOWNLOAD", OnlineRelease.BASE + "/libraries/" + name(id) + "/download")
                .put("URL", PanelConfig.LICENSE_API).put("ARCH", "64bit").put("STATUS", status));
        }
        JSONObject object = new JSONObject().put("META", new JSONObject().put("APP_VERSION_CODE", 1)).put("DATA", rows);
        return Base64.encodeToString(object.toString().getBytes(StandardCharsets.UTF_8), Base64.NO_WRAP).getBytes(StandardCharsets.US_ASCII);
    }
}

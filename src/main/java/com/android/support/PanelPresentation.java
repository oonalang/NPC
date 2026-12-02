package com.android.support;

import org.json.JSONArray;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import javax.net.ssl.HttpsURLConnection;

final class PanelPresentation {
    private static final String ENDPOINT = "https://ethnir.x10.mx/online-release.php?action=catalog";
    private static final int MAX_BYTES = 262144;
    static final PanelPresentation EMPTY = new PanelPresentation("", "", Collections.<Category>emptyList());

    static final class Category {
        final String id, label, status;

        Category(String id, String label, String status) {
            this.id = id;
            this.label = label;
            this.status = status;
        }
    }

    final String revision, videoUrl;
    final List<Category> categories;

    private PanelPresentation(String revision, String videoUrl, List<Category> categories) {
        this.revision = revision;
        this.videoUrl = videoUrl;
        this.categories = Collections.unmodifiableList(new ArrayList<>(categories));
    }

    static PanelPresentation fetch() throws Exception {
        HttpsURLConnection connection = OnlineRelease.open(ENDPOINT);
        byte[] raw;
        InputStream input = null;
        try {
            input = connection.getInputStream();
            ByteArrayOutputStream output = new ByteArrayOutputStream();
            byte[] buffer = new byte[4096];
            int count;
            while ((count = input.read(buffer)) != -1) {
                if (count > MAX_BYTES - output.size()) throw new IOException("Panel metadata exceeds size limit");
                output.write(buffer, 0, count);
            }
            raw = output.toByteArray();
        } finally {
            try {
                if (input != null) input.close();
            } finally {
                connection.disconnect();
            }
        }
        JSONObject data = new JSONObject(new String(raw, StandardCharsets.UTF_8));
        if (data.getInt("schema") != 1) throw new IOException("Unknown presentation schema");
        String revision = data.getString("revision");
        if (!revision.matches("[0-9a-f]{16}")) throw new IOException("Invalid presentation revision");
        String video = data.getJSONObject("video").optString("url", "").trim();
        if (!video.isEmpty() && !validVideo(video)) video = "";
        JSONArray rows = data.getJSONArray("categories");
        if (rows.length() > 100) throw new IOException("Too many categories");
        List<Category> categories = new ArrayList<>();
        HashSet<String> ids = new HashSet<>();
        for (int i = 0; i < rows.length(); i++) {
            JSONObject row = rows.getJSONObject(i);
            String id = row.getString("id");
            String label = row.getString("label").trim();
            if (!id.matches("[a-z0-9][a-z0-9-]{0,23}") || label.isEmpty() || label.length() > 120 || !ids.add(id)) {
                throw new IOException("Invalid panel category");
            }
            String status = row.optBoolean("published", false) ? row.optString("status", "") : "none";
            String display;
            switch (status) {
                case "active": display = "Active"; break;
                case "maintenance": display = "Maintenance"; break;
                case "down": display = "Down"; break;
                case "none": display = "Not published"; break;
                default: display = "Unavailable"; break;
            }
            categories.add(new Category(id, label, display));
        }
        return new PanelPresentation(revision, video, categories);
    }

    private static boolean validVideo(String value) {
        if (value.length() > 500) return false;
        try {
            URL url = new URL(value);
            return "https".equalsIgnoreCase(url.getProtocol()) && !url.getHost().isEmpty()
                && url.getUserInfo() == null && (url.getPort() == -1 || url.getPort() == 443)
                && url.getRef() == null && url.getPath().toLowerCase(java.util.Locale.US).endsWith(".mp4");
        } catch (Exception invalid) {
            return false;
        }
    }
}

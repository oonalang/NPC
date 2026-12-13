package com.android.support;

import java.net.URI;
import java.net.URISyntaxException;
import java.util.Locale;

/** Navigation rules shared by the web window and its tests. */
final class SpotifyNavigation {
    static final String HOME = "https://open.spotify.com/";

    private static URI parse(String value) {
        if (value == null || value.length() > 8192) return null;
        try {
            URI uri = new URI(value);
            return uri.getRawUserInfo() == null ? uri : null;
        } catch (URISyntaxException invalid) {
            return null;
        }
    }

    static boolean mayEmbed(String value) {
        URI uri = parse(value);
        if (!https(uri) || (uri.getPort() != -1 && uri.getPort() != 443)) return false;
        String host = uri.getHost().toLowerCase(Locale.ROOT);
        return host.equals("spotify.com") || host.endsWith(".spotify.com");
    }

    static boolean mayOpenExternally(String value) {
        URI uri = parse(value);
        return https(uri) || (uri != null && "spotify".equalsIgnoreCase(uri.getScheme())
                && uri.isOpaque() && uri.getRawSchemeSpecificPart() != null
                && !uri.getRawSchemeSpecificPart().isEmpty());
    }

    private static boolean https(URI uri) {
        return uri != null && "https".equalsIgnoreCase(uri.getScheme())
                && uri.getHost() != null && !uri.getHost().isEmpty();
    }

    static String visibleHost(String value) {
        URI uri = parse(value);
        return https(uri) ? uri.getHost().toLowerCase(Locale.ROOT) : "Spotify";
    }

    private SpotifyNavigation() {}
}

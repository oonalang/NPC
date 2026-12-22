package com.android.support;

public final class SpotifyNavigationTest {
    private static void check(boolean value, String description) {
        if (!value) throw new AssertionError(description);
    }

    public static void main(String[] args) {
        for (String url : new String[] {
                SpotifyNavigation.HOME, "https://accounts.spotify.com/en/login",
                "https://www.spotify.com:443/account/", "HTTPS://OPEN.SPOTIFY.COM/search/a%20song"}) {
            check(SpotifyNavigation.mayEmbed(url), "Official HTTPS page: " + url);
            check(SpotifyNavigation.mayOpenExternally(url), "External fallback: " + url);
        }
        for (String url : new String[] {
                null, "", "https://open.spotify.com.evil.example/", "https://evilspotify.com/",
                "https://spotify.com@evil.example/", "https://user@accounts.spotify.com/",
                "http://accounts.spotify.com/login", "https://accounts.spotify.com:8080/",
                "https://accounts.spotify.com\\@evil.example/", "javascript:alert(1)",
                "file:///data/data/private", "content://private/", "data:text/html,login",
                "intent://spotify.com/#Intent;scheme=https;end", "//open.spotify.com/",
                "https://accounts.spotify.com\n.evil.example/", "https://accounts.spotify.com./"}) {
            check(!SpotifyNavigation.mayEmbed(url), "Reject embedded navigation: " + url);
        }
        check(SpotifyNavigation.mayOpenExternally("https://accounts.google.com/"), "External OAuth page");
        check(SpotifyNavigation.mayOpenExternally("spotify:track:123"), "Spotify app URI");
        check(!SpotifyNavigation.mayOpenExternally("spotify://untrusted/"), "Reject hierarchical custom URI");
        check(!SpotifyNavigation.mayOpenExternally("intent://launch"), "Reject intent payload");
        check(!SpotifyNavigation.mayOpenExternally("http://accounts.spotify.com/"), "Reject cleartext login");
        check(!SpotifyNavigation.mayOpenExternally("https://secret@spotify.com/"), "Reject URL credentials");
        check(SpotifyNavigation.visibleHost("https://accounts.spotify.com/login?token=SECRET#private")
                .equals("accounts.spotify.com"), "Only the host is shown");
        check(SpotifyNavigation.visibleHost("javascript:SECRET").equals("Spotify"), "No opaque URL display");
        check(!SpotifyNavigation.mayEmbed("https://spotify.com/" + new String(new char[8192])), "Bound URL length");
        System.out.println("Spotify navigation tests passed");
    }
}

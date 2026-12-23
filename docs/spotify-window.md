# Spotify window

In **Home > Music player**, choose **Spotify** and tap **Open window**.
The window loads `https://open.spotify.com/`; sign in on Spotify's own page.
Drag the address bar to move the window, use **Size** to expand it, and
**Close** to stop its player. Android Back navigates the web history first.

WebView keeps Spotify's cookies and DOM storage in the host app's private
storage. Cookies are flushed when a page finishes and when the window closes.
A persistent Spotify login can survive closing and restarting the game.
Spotify can expire a session or require another login. Clearing app data,
uninstalling, or logging out can remove it. No password, cookie or token is
copied into the mod's configuration files.

Playback uses Spotify's normal account, country, advertising and subscription
rules. No API key is needed. Android System WebView must be installed and
current; the embedded window requires Android 6 or later. Spotify lists full
browsers as supported web players and does not guarantee Android WebView
playback or sign-in. Some social sign-ins and DRM configurations may fail.
**Open Spotify** hands the link to the Spotify app or a browser in that case.
The external app/browser has its own login storage; its cookies are not
imported into this window.

The window stays visible when the menu is minimized. Switching away from
the Spotify music source, disabling Music player, leaving the host Activity,
or closing the window destroys the WebView and stops its playback. Reopening
loads Spotify using the retained site storage.

## Building and merging

This feature needs a **full APK rebuild**, including the three Java files
`SpotifyWindow`, `SpotifyNavigation`, and `MusicWindowInitProvider`, plus the
non-exported provider entry in `AndroidManifest.xml`. A native-library-only
update cannot supply the web window; in that case **Open window** and
**Open Spotify** both hand `https://open.spotify.com/` to the Spotify app or a
browser through an Android `VIEW` intent. When merging manually into another APK,
retain that APK's existing application and activity declarations. The provider
authority must be unique to the host application; Gradle substitutes
`${applicationId}` in this project's manifest. `res/xml/backup_rules.xml`
excludes the WebView storage (`app_webview/`) from Android backups so a saved
Spotify login is not restored onto another device.

The native bridge resolves the APK class loader on demand. It never changes
`Main.cpp`, game entry points or browser credentials. No JavaScript bridge or
login request interception is installed. File/content access, mixed content,
camera, microphone and geolocation are disabled; certificate errors cancel.
Only Spotify HTTPS pages remain in the window, with the current host visible.

The Java window uses anonymous and local classes with Java 7-compatible source
syntax for AIDE. Lambda expressions and method references are intentionally
avoided because older AIDE parsers can report dozens of cascading syntax
errors for them even when Gradle's Java 8 compilation succeeds.

Java compilation and navigation policy tests cover official login hosts,
host suffix tricks, embedded credentials, insecure schemes, custom-intent
payloads and address display. Native build and menu tests cover integration.
Pass an ECJ compiler jar as the second argument to
`tests/run-spotify-window-tests.sh` to additionally compile and test the window
at Java 7 source and bytecode levels.
Real Spotify sign-in, DRM playback and process-restart persistence require a
phone test with the user's own account.

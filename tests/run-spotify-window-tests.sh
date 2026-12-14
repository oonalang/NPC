#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
android_jar=${1:-${ANDROID_JAR:-}}
ecj_jar=${2:-${ECJ_JAR:-}}
if [ ! -f "$android_jar" ]; then
    printf 'Usage: %s /path/to/android.jar\n' "$0" >&2
    exit 2
fi
classes=$(mktemp -d "${TMPDIR:-/tmp}/spotify-window-tests.XXXXXX")
trap 'rm -rf "$classes"' EXIT HUP INT TERM
java --module jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -Xlint:-options \
    -cp "$android_jar" -d "$classes" \
    "$root/src/main/java/com/android/support/SpotifyNavigation.java" \
    "$root/src/main/java/com/android/support/SpotifyWindow.java" \
    "$root/src/main/java/com/android/support/MusicWindowInitProvider.java" \
    "$root/tests/java/com/android/support/SpotifyNavigationTest.java"
java -cp "$classes" com.android.support.SpotifyNavigationTest
if [ -n "$ecj_jar" ]; then
    if [ ! -f "$ecj_jar" ]; then
        printf 'ECJ compiler jar not found: %s\n' "$ecj_jar" >&2
        exit 2
    fi
    mkdir "$classes/java7"
    java -jar "$ecj_jar" -source 1.7 -target 1.7 -proc:none \
        -bootclasspath "$android_jar" -d "$classes/java7" \
        "$root/src/main/java/com/android/support/SpotifyNavigation.java" \
        "$root/src/main/java/com/android/support/SpotifyWindow.java" \
        "$root/src/main/java/com/android/support/MusicWindowInitProvider.java" \
        "$root/tests/java/com/android/support/SpotifyNavigationTest.java"
    java -cp "$classes/java7" com.android.support.SpotifyNavigationTest
    printf '%s\n' 'Spotify window: Java 7 source/target compatibility passed'
fi

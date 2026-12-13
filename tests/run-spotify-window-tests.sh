#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
android_jar=${1:-${ANDROID_JAR:-}}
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

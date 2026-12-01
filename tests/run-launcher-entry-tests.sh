#!/usr/bin/env bash
set -euo pipefail

if (( $# != 2 )); then
    printf 'Usage: %s ANDROID_JAR ROBOLECTRIC_CLASSPATH\n' "$0" >&2
    exit 2
fi

root=$(cd -- "$(dirname -- "$0")/.." && pwd)
android_jar=$1
dependencies=$2
classes=$(mktemp -d)
trap 'rm -rf -- "$classes"' EXIT
mapfile -d '' -t sources < <(find "$root/src/main/java" -type f -name '*.java' -print0)

java --module jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -Xlint:-options \
    -cp "$android_jar:$dependencies" -d "$classes" "${sources[@]}" \
    "$root/tests/java/com/android/support/LauncherEntryTest.java"

runtime_options=()
if [[ -n ${ROBOLECTRIC_SDK_DIR:-} ]]; then
    runtime_options=(-Drobolectric.offline=true "-Drobolectric.dependency.dir=$ROBOLECTRIC_SDK_DIR")
fi

java -Xmx768m "${runtime_options[@]}" -cp "$classes:$dependencies:$android_jar" \
    org.junit.runner.JUnitCore com.android.support.LauncherEntryTest

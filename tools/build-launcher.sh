#!/usr/bin/env bash
# Build the Java download launcher without bundling or loading the native library.
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
if [[ -z $sdk ]]; then printf '%s\n' 'Set ANDROID_SDK_ROOT to an Android SDK containing platform 29 and build tools.' >&2; exit 1; fi
android_jar=${ANDROID_JAR:-$sdk/platforms/android-29/android.jar}
build_tools=${ANDROID_BUILD_TOOLS:-$sdk/build-tools/35.0.0}
for tool in aapt2 d8 zipalign; do
    if [[ ! -x $build_tools/$tool ]]; then printf 'Missing Android build tool: %s\n' "$build_tools/$tool" >&2; exit 1; fi
done
if [[ ! -f $android_jar ]]; then printf 'Missing Android API JAR: %s\n' "$android_jar" >&2; exit 1; fi
output=${1:-$root/artifacts/SHAII-launcher-unsigned.apk}
mkdir -p -- "$(dirname -- "$output")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/classes" "$work/dex"
"$build_tools/aapt2" compile --dir "$root/src/main/res" -o "$work/resources.zip"
"$build_tools/aapt2" link -I "$android_jar" --manifest "$root/src/main/AndroidManifest.xml" \
    --min-sdk-version 21 --target-sdk-version 29 --version-code 1 --version-name 3.0.0-buyer \
    --rename-manifest-package com.android.support.lite -o "$work/base.apk" "$work/resources.zip"
mapfile -d '' -t sources < <(find "$root/src/main/java" -name '*.java' -print0)
java --module jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -Xlint:-options \
    -cp "$android_jar" -d "$work/classes" "${sources[@]}"
python3 - "$work" <<'PY'
from pathlib import Path
import sys, zipfile
work=Path(sys.argv[1])
with zipfile.ZipFile(work/'classes.jar','w') as archive:
    for path in (work/'classes').rglob('*.class'):archive.write(path,path.relative_to(work/'classes'))
PY
"$build_tools/d8" --lib "$android_jar" --min-api 21 --output "$work/dex" "$work/classes.jar"
python3 - "$work" <<'PY'
from pathlib import Path
import sys, zipfile
work=Path(sys.argv[1])
with zipfile.ZipFile(work/'base.apk','a') as archive:
    for path in (work/'dex').glob('*.dex'):archive.write(path,path.name)
PY
"$build_tools/zipalign" -f 4 "$work/base.apk" "$output"
if [[ -n ${SIGNING_KEYSTORE:-} ]]; then
    : "${SHAILAUNCHER_STOREPASS:?Set SHAILAUNCHER_STOREPASS for the supplied keystore}"
    "$build_tools/apksigner" sign --ks "$SIGNING_KEYSTORE" --ks-pass env:SHAILAUNCHER_STOREPASS "$output"
    "$build_tools/apksigner" verify "$output"
fi
printf 'Launcher APK: %s\n' "$output"

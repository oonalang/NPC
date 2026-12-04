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
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out "$classes/test-key.pem" 2>/dev/null
openssl pkey -in "$classes/test-key.pem" -pubout -outform DER -out "$classes/public.der"
openssl pkey -in "$classes/test-key.pem" -pubout -out "$classes/public.pem"
openssl pkcs8 -in "$classes/test-key.pem" -topk8 -nocrypt -outform DER -out "$classes/private.der"
python3 - "$classes" <<'PYROOT'
from pathlib import Path
import base64, hashlib, sys
folder=Path(sys.argv[1]);der=(folder/'public.der').read_bytes();pem=(folder/'public.pem').read_bytes()
(folder/'LicenseRoot.java').write_text('package com.android.support; final class LicenseRoot { static final String KEY_ID="'+hashlib.sha256(der).hexdigest()+'"; static final String RELEASE_KEY_ID="'+hashlib.sha256(pem).hexdigest()+'"; static final String PUBLIC_KEY="'+base64.b64encode(der).decode()+'"; }')
PYROOT
mapfile -d '' -t sources < <(find "$root/src/main/java" -type f -name '*.java' ! -name 'LicenseRoot.java' -print0)

java --module jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -Xlint:-options \
    -cp "$android_jar:$dependencies" -d "$classes" "${sources[@]}" "$classes/LicenseRoot.java" \
    "$root/tests/java/com/android/support/LauncherEntryTest.java" \
    "$root/tests/java/com/android/support/TestReleases.java" \
    "$root/tests/java/com/android/support/CatalogDownloadTest.java"

runtime_options=()
if [[ -n ${ROBOLECTRIC_SDK_DIR:-} ]]; then
    runtime_options=(-Drobolectric.offline=true "-Drobolectric.dependency.dir=$ROBOLECTRIC_SDK_DIR")
fi

java -Xmx768m "-Dlauncher.test.key=$classes/private.der" "-Dlauncher.capture.dir=${LAUNCHER_CAPTURE_DIR:-$classes/captures}" "${runtime_options[@]}" -cp "$classes:$dependencies:$android_jar" \
    org.junit.runner.JUnitCore com.android.support.LauncherEntryTest com.android.support.CatalogDownloadTest

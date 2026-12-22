#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/gunsmith-camo-test.XXXXXX")
trap 'rm -r "$work"' EXIT HUP INT TERM
for source in gunsmith_camos_test gunsmith_camo_appearance_test; do
    "${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror \
        -fsanitize=address,undefined -fno-omit-frame-pointer \
        "$root/tests/$source.cpp" "$root/src/main/jni/System/Hooks/GunsmithCamos.cpp" \
        "$root/tests/license_gate_stub.cpp" -pthread -o "$work/$source"
    ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$work/$source"
done

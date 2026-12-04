#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output=$(mktemp -d "${TMPDIR:-/tmp}/npc-native-validation.XXXXXX")
trap 'rm -rf "$output"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -D__ANDROID__ -D__aarch64__ \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/native_validation_test.cpp" "$project_dir/src/main/jni/System/Hooks/NativeValidation.cpp" \
    -o "$output/validation"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/validation"
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/dot_crosshair_style_test.cpp" -o "$output/crosshair"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/crosshair"

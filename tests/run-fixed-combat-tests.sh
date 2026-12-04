#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output=$(mktemp -d "${TMPDIR:-/tmp}/npc-fixed-combat.XXXXXX")
trap 'rm -rf "$output"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/fixed_combat_test.cpp" "$project_dir/tests/license_gate_stub.cpp" -o "$output/combat"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/combat"
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I"$project_dir/src/main/jni/System" "$project_dir/tests/fixed_combat_config_test.cpp" -o "$output/config"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/config" "$output"
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/blueprint_catalog_test.cpp" "$project_dir/tests/license_gate_stub.cpp" -lpthread -o "$output/blueprints"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/blueprints"

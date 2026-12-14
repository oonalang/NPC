#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/npc-frame-cache.XXXXXX")
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
for suite in frame_cache_test patch_switch_test; do
    "${CXX:-c++}" -std=c++17 -O2 -g -Wall -Wextra -Werror -pedantic \
        -fsanitize=address,undefined -fno-omit-frame-pointer \
        "$project_dir/tests/$suite.cpp" -o "$test_binary"
    ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$test_binary"
done

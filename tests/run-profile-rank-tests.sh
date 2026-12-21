#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shai-profile-rank-test.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/profile_rank_test.cpp" \
    "$project_dir/src/main/jni/System/Hooks/ProfileRank.cpp" \
    "$project_dir/src/main/jni/System/Hooks/ProfileDisplay.cpp" \
    "$project_dir/src/main/jni/System/Hooks/ProfileStreak.cpp" \
    "$project_dir/tests/license_gate_stub.cpp" -lpthread -o "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" UBSAN_OPTIONS=halt_on_error=1 "$binary" --streak-only
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" UBSAN_OPTIONS=halt_on_error=1 "$binary"

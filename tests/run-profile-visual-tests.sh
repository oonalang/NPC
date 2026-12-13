#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/npc-profile-visual-test.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  "$project_dir/tests/profile_visual_test.cpp" -o "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$binary"

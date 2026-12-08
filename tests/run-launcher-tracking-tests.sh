#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shaicom-launcher.XXXXXX")
config_dir=$(mktemp -d "${TMPDIR:-/tmp}/shaicom-launcher-config.XXXXXX")
trap 'rm -f "$binary"; rm -rf "$config_dir"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer "$@" -lpthread -o "$binary"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$binary" "$@"; }
compile "$project_dir/tests/launcher_tracking_test.cpp" "$project_dir/src/main/jni/System/Hooks/LauncherTracking.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
compile "$project_dir/tests/launcher_vehicle_queries_test.cpp" "$project_dir/src/main/jni/Trigger/LauncherQueries.cpp"
run
compile -I"$project_dir/src/main/jni/System" "$project_dir/tests/launcher_config_test.cpp" "$project_dir/src/main/jni/Trigger/TriggerRuntime.cpp"
run "$config_dir"
printf '%s\n' 'Auto Track projectile hooks, MP/BR targets, FOV and configuration passed'

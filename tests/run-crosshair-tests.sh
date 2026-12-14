#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/shaicom-crosshair.XXXXXX")
config_dir=$(mktemp -d "${TMPDIR:-/tmp}/shaicom-crosshair-config.XXXXXX")
trap 'rm -f "$test_binary"; rm -rf "$config_dir"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer "$@" -lpthread -o "$test_binary"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary" "$@"; }
compile "$project_dir/tests/trigger_dot_style_test.cpp"
run
compile -ffunction-sections -fdata-sections -Wl,--gc-sections -I"$project_dir/src/main/jni/System" \
    "$project_dir/tests/crosshair_config_test.cpp" "$project_dir/src/main/jni/Trigger/TriggerRuntime.cpp" \
    "$project_dir/src/main/jni/Skin/ThrowableSkins.cpp"
run "$config_dir"
compile -DIMGUI_DEFINE_MATH_OPERATORS -ffunction-sections -fdata-sections -I"$project_dir/src/main/jni" -Wl,--gc-sections "$project_dir/tests/crosshair_render_test.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui.cpp" "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" "$project_dir/src/main/jni/ImGui/imgui_tables.cpp"
run

#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp /tmp/yhana-vfx-test.XXXXXX)
trap 'rm -f "$bin"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -DETHNIR_LITE=1 -Isrc/main/jni -Isrc/main/jni/System -O0 -g -ffunction-sections -fdata-sections tests/yhana_vfx_test.cpp src/main/jni/ImGui/imgui.cpp src/main/jni/ImGui/imgui_draw.cpp src/main/jni/ImGui/imgui_widgets.cpp src/main/jni/ImGui/imgui_tables.cpp -Wl,--gc-sections -o "$bin"
"$bin"

#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/comic-widgets.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
imgui=$project_dir/src/main/jni/ImGui
if [ "${COMIC_GPU_TEST:-0}" = 1 ]; then
    flags="-DCOMIC_GPU_TEST -DWL_EGL_PLATFORM -DIMGUI_IMPL_OPENGL_ES3 -I${EGL_INCLUDE_DIR:-/usr/include}"
    sources="$imgui/imgui_impl_opengl3.cpp"
    libraries="-Wl,-l:libEGL.so.1,-l:libGLESv2.so.2"
else
    flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
    sources=""
    libraries=""
fi
"${CXX:-c++}" -std=c++17 -O1 -g -DETHNIR_LITE=1 -ffunction-sections -fdata-sections $flags \
    -I"$imgui" -I"$project_dir/src/main/jni" -I"$project_dir/src/main/jni/System" \
    "$project_dir/tests/comic_widgets_test.cpp" "$imgui/imgui.cpp" "$imgui/imgui_draw.cpp" \
    "$imgui/imgui_widgets.cpp" "$imgui/imgui_tables.cpp" $sources \
    -Wl,--gc-sections -lpthread $libraries -o "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$binary" "$project_dir" "${1:-${TMPDIR:-/tmp}/comic-widget-frames}"

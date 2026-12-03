#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output_dir=${1:-"${TMPDIR:-/tmp}/npc-compact-ui"}
preview_binary=$(mktemp "${TMPDIR:-/tmp}/npc-compact-ui.XXXXXX")
trap 'rm -f "$preview_binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O0 -DWL_EGL_PLATFORM -DIMGUI_IMPL_OPENGL_ES3 \
    -ffunction-sections -fdata-sections -I"${EGL_INCLUDE_DIR:-/usr/include}" -I"$project_dir/src/main/jni" \
    "$project_dir/tools/preview-compact-ui.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_tables.cpp" \
    "$project_dir/src/main/jni/ImGui/custom_widgets.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_impl_opengl3.cpp" \
    -Wl,--gc-sections,-l:libEGL.so.1,-l:libGL.so.1 -lpthread -o "$preview_binary"
MESA_SHADER_CACHE_DISABLE=true "$preview_binary" "$output_dir"
python3 - "$output_dir" <<'PY'
from pathlib import Path
from PIL import Image
import sys
for path in Path(sys.argv[1]).glob('*.ppm'):
    Image.open(path).save(path.with_suffix('.png'))
    path.unlink()
PY
printf 'Native UI captures: %s\n' "$output_dir"

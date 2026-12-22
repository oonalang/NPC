#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/npc-esp-frame.XXXXXX")
trap 'rm -rf "$build_dir"' EXIT HUP INT TERM
python3 - "$project_dir" "$build_dir" <<'PY'
from pathlib import Path
import sys
root, output = map(Path, sys.argv[1:])
source = (root/'src/main/jni/Hacks/Feature/DrawESP.h').read_text()
start = source.index('void DrawESP(')
counter = source.index('static void DrawESPCount(')
counter_source = source[counter:source.index('\n}', counter) + 2]
frame_source = source[start:source.index('\nvoid WeaponFireComponent_Instant_CreateBulletLine', start)]
(output/'production-esp.inc').write_text(counter_source + frame_source)
source = (root/'src/main/jni/Hacks/StructGame/StructSDK.h').read_text()
start = source.index('class Camera :')
(output/'production-camera.inc').write_text(source[start:source.index('class AttackableTargetInfo', start)])
PY
"${CXX:-c++}" -std=c++17 -O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I"$project_dir/src/main/jni" -I"$build_dir" \
    "$project_dir/tests/esp_frame_test.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui.cpp" "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" "$project_dir/src/main/jni/ImGui/imgui_tables.cpp" \
    -lpthread -o "$build_dir/test"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$build_dir/test"

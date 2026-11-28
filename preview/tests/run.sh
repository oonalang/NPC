#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output="$project_dir/build/host-${YHANA_GPU_TEST:-0}"
"${CMAKE:-cmake}" -S "$project_dir/tests" -B "$output" \
    -DYHANA_GPU_TEST="${YHANA_GPU_TEST:-0}" -DGLES_INCLUDE_DIR="${GLES_INCLUDE_DIR:-/usr/include}"
"${CMAKE:-cmake}" --build "$output" --parallel 2
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" MESA_SHADER_CACHE_DISABLE=true \
    "$output/yhana_ui_test" "${1:-${TMPDIR:-/tmp}/yhana-preview-frames}"

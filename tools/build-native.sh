#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ -n "${NDK_BUILD:-}" ]; then
    ndk_command=$NDK_BUILD
elif [ -n "${ANDROID_NDK_HOME:-}" ]; then
    ndk_command=$ANDROID_NDK_HOME/ndk-build
elif [ -n "${ANDROID_NDK_ROOT:-}" ]; then
    ndk_command=$ANDROID_NDK_ROOT/ndk-build
else
    ndk_command=ndk-build
fi
if ! command -v "$ndk_command" >/dev/null 2>&1; then
    printf '%s\n' 'Set NDK_BUILD to Android NDK r22 ndk-build, or add it to PATH.' >&2
    exit 1
fi
native_objects=${NPC_NATIVE_OUT:-$project_dir/build/native/obj}
native_libraries=${NPC_NATIVE_LIBS_OUT:-$project_dir/src/main/libs}
"$ndk_command" -C "$project_dir/src/main" -j2 "$@" \
    NDK_PROJECT_PATH="$project_dir/src/main" \
    APP_BUILD_SCRIPT="$project_dir/src/main/jni/Android.mk" \
    NDK_APPLICATION_MK="$project_dir/src/main/jni/Application.mk" \
    NDK_OUT="$native_objects" NDK_LIBS_OUT="$native_libraries"
python3 "$project_dir/tools/verify-native-hardening.py" "$native_libraries/arm64-v8a/libnets.so"

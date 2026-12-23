#!/usr/bin/env bash
# Run in the extracted MP01 folder. Uses a new throwaway source directory.
set -euo pipefail
rev=bcfa5665203273d5f26b4b762ad9574fc4162dc5
mode=${1:-diag}
case "$mode" in diag|clean) ;; *) echo "Use diag or clean"; exit 2;; esac
: "${ANDROID_HOME:?Set ANDROID_HOME to your Android SDK}"
: "${QT_ANDROID:?Set QT_ANDROID to the Android Qt kit}"
: "${QT_HOST_PATH:?Set QT_HOST_PATH to the matching desktop Qt kit}"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/26.1.10909125"
test -f diagnostic.patch || { echo "Run from the MP01 folder"; exit 1; }
test -f "$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" || { echo "Check NDK"; exit 1; }
test -f "$QT_ANDROID/lib/cmake/Qt6/qt.toolchain.cmake" || { echo "Check Qt path"; exit 1; }
mkdir -p evidence
work=$(mktemp -d "$PWD/work-$mode-XXXXXXXX")
echo "Build workspace: $work"
git clone -q --no-checkout https://github.com/YoungLionOrganization/Music-Player.git "$work/src"
git -C "$work/src" -c core.autocrlf=false checkout --detach "$rev"
test "$(git -C "$work/src" rev-parse HEAD)" = "$rev"
if [ "$mode" = diag ]; then
    git -C "$work/src" apply --check "$PWD/diagnostic.patch"
    git -C "$work/src" apply "$PWD/diagnostic.patch"
fi
cmake -S "$work/src" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_TOOLCHAIN_FILE="$QT_ANDROID/lib/cmake/Qt6/qt.toolchain.cmake" \
    -DQT_HOST_PATH="$QT_HOST_PATH" -DANDROID_ABI="${ABI:-arm64-v8a}" \
    -DANDROID_NDK="$ANDROID_NDK_ROOT" -DQT_ANDROID_TARGET_SDK_VERSION=35 -DBUILD_TESTING=OFF
cmake --build "$work/build" --target apk --parallel 3
apk=$(find "$work/build" -type f -path '*/outputs/apk/debug/*-debug.apk' -print -quit)
test -n "$apk" || { echo "No debug APK under $work/build"; exit 1; }
cp "$apk" "$mode.apk"
{
    echo "$rev $mode Debug ${ABI:-arm64-v8a} Qt ${QT_ANDROID##*/} NDK 26.1.10909125 compile SDK 35"
    grep '^QT_VERSION' "$QT_ANDROID/mkspecs/qconfig.pri" || true
    echo "APK SHA256 $(python3 mp01.py hash "$mode.apk")"
    if [ "$mode" = diag ]; then echo "Patch SHA256 $(python3 mp01.py hash diagnostic.patch)"; fi
    git -C "$work/src" diff --stat
} | tee "evidence/build-$mode.txt"

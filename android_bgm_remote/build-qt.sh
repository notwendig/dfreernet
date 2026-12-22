#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
qt_root="${BGM_QT_ROOT:-$project_root/build/qt-android/6.11.2}"
android_sdk="${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}"
android_ndk="${ANDROID_NDK_ROOT:-$android_sdk/ndk/29.0.13846066}"
android_build="${BGM_ANDROID_BUILD:-$project_root/build/bgm-android-qt}"

"$qt_root/android_arm64_v8a/bin/qt-cmake" \
    -S "$project_root/android_bgm_remote" -B "$android_build" -G Ninja \
    -DQT_HOST_PATH="$qt_root/gcc_64" \
    -DANDROID_SDK_ROOT="$android_sdk" -DANDROID_NDK_ROOT="$android_ndk" \
    -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
cmake --build "$android_build" --target apk --parallel 4

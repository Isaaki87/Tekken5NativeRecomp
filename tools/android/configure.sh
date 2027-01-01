#!/bin/bash
# Configure the Android ARM64 (arm64-v8a) build of one edition's library in WSL, with the Android NDK.
# usage: configure.sh pal|us <build dir>
# Environment: T5_PRIVATE (folder with the translated code), T5_EXT (pins), T5_ANDROID (folder with android-ndk-r30).
set -euo pipefail
ed="$1"; out="$2"
here="$(cd "$(dirname "$0")/../.." && pwd)"
priv="${T5_PRIVATE:-$here/..}"
ext="${T5_EXT:-$priv/t5ext-android}"
ndk="${T5_NDK:-$HOME/t4-android/android-ndk-r30}"
case "$ed" in
  pal) ee="$priv/f2l/rel2/gen/ee"; vu="$priv/lab-v030/gen/pal/gen" ;;
  us)  ee="$priv/lab-v030/gen/us/gen/ee"; vu="$priv/lab-v030/gen/us/gen" ;;
  *) echo "pal or us"; exit 2 ;;
esac
export T5_GLSLANG_EXE="$ext/glslang/bin/glslang.exe"
# The same code generation as Windows and Linux: -O3, no -march beyond the ABI (ARMv8.0-A with NEON), no contraction
# (set by the project), no fast-math. API 29 = Android 10.
cmake -S "$here/host" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
  -DANDROID_STL=c++_static -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
  -DT5_EDITION="$ed" -DPS2_GENERATED="$ee" -DT5_VU1_GENERATED="$vu/vu1" -DT5_VU0_GENERATED="$vu/vu0" \
  -DT5_EXTERNAL="$ext" -DT5_PLAY=ON -DT5_IRONCHEATS=ON -DT5_PGO=off \
  -DCOREGS_GLSLANG="$here/tools/linux/glslang-wsl.sh" -DCOREGS_GLSLANG_PIN=OFF \
  -DT5_PATH_MAP="$priv" "${@:3}"

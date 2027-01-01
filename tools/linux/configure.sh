#!/bin/bash
# Configure the Linux x86-64 build of one edition in WSL (or any Linux with clang, cmake and ninja).
# usage: configure.sh pal|us <build dir>   Environment: T5_PRIVATE (folder with the translated code), T5_EXT (pins).
set -euo pipefail
ed="$1"; out="$2"
here="$(cd "$(dirname "$0")/../.." && pwd)"
priv="${T5_PRIVATE:-$here/..}"
ext="${T5_EXT:-$priv/t5ext-linux}"
case "$ed" in
  pal) ee="$priv/f2l/rel2/gen/ee"; vu="$priv/lab-v030/gen/pal/gen" ;;
  us)  ee="$priv/lab-v030/gen/us/gen/ee"; vu="$priv/lab-v030/gen/us/gen" ;;
  *) echo "pal or us"; exit 2 ;;
esac
export T5_GLSLANG_EXE="$ext/glslang/bin/glslang.exe"
cmake -S "$here/host" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DT5_EDITION="$ed" -DPS2_GENERATED="$ee" -DT5_VU1_GENERATED="$vu/vu1" -DT5_VU0_GENERATED="$vu/vu0" \
  -DT5_EXTERNAL="$ext" -DT5_PLAY=ON -DT5_IRONCHEATS=ON -DT5_PGO="${T5_PGO:-off}" ${T5_PGO_PROFILE:+-DT5_PGO_PROFILE="$T5_PGO_PROFILE"} \
  -DCOREGS_GLSLANG="$here/tools/linux/glslang-wsl.sh" -DCOREGS_GLSLANG_PIN=OFF \
  -DSDL_X11_XTEST=OFF -DT5_PATH_MAP="$priv" "${@:3}"

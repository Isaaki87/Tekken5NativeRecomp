#!/bin/bash
# Build the Android libraries of both editions (incremental) and leave them, stripped, in <out>/lib/arm64-v8a.
# usage: build_native.sh <build root> <out>     (WSL; configure.sh is run for an edition that has no build folder yet)
set -euo pipefail
root="$1"; out="$2"
here="$(cd "$(dirname "$0")/../.." && pwd)"
priv="${T5_PRIVATE:-$here/..}"
ext="${T5_EXT:-$priv/t5ext-android}"
ndk="${T5_NDK:-$HOME/t4-android/android-ndk-r30}"
export T5_GLSLANG_EXE="$ext/glslang/bin/glslang.exe"
bin="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
mkdir -p "$out/lib/arm64-v8a" "$out/symbols"
for ed in pal us; do
  b="$root/$ed"
  [ -f "$b/build.ninja" ] || bash "$here/tools/android/configure.sh" "$ed" "$b"
  t0=$(date +%s)
  ninja -C "$b" tekken5
  echo "[build] $ed: $(( $(date +%s) - t0 )) s"
  name=tekken5$ed
  cp "$b/lib$name.so" "$out/symbols/lib$name.so"
  cp "$b/$name.map" "$out/symbols/" 2>/dev/null || true
  "$bin/llvm-strip" --strip-unneeded -o "$out/lib/arm64-v8a/lib$name.so" "$b/lib$name.so"
done
cp "$root/pal/sdl3/libSDL3.so" "$out/symbols/libSDL3.so"
"$bin/llvm-strip" --strip-unneeded -o "$out/lib/arm64-v8a/libSDL3.so" "$root/pal/sdl3/libSDL3.so"
ls -l "$out/lib/arm64-v8a"

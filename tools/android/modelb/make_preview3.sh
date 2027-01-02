#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
#
# The model B APK (Android Preview 3): no game code inside; the device builds it from the player's disc (Generator.java).
# Run in WSL after both editions were built with clang 23 (~/t5-android/build23/<ed>, NDK made of links whose compiler is
# ours: see README.md). Steps: the version, the kit of each edition (make_kit.py), the native programs of the APK, the PC
# reference run of each plan (run_plan.py --record: the SHA-256 the device must reach), the assets, the APK (make_apk.sh).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../.." && pwd)
T5A=${T5A:-$HOME/t5-android}
NDK=${NDK:-$HOME/t4-android/android-ndk-r30}
NP=toolchains/llvm/prebuilt/linux-x86_64
C=$T5A/clang23
K=$T5A/kit
OB=$T5A/out-b
L=$OB/lib/arm64-v8a
STRIP=$NDK/$NP/bin/llvm-strip
VERSION=1.0.0-android-preview.3
gen_of() { if [ "$1" = pal ]; then echo "$T5A/tgen/pc/gen"; else echo "$T5A/tgen/us/gen"; fi; }
t0=$(date +%s)

# 1. the version the library reports
export T5_GLSLANG_EXE="$repo/../t5ext-android/glslang/bin/glslang.exe"
for ed in pal us; do
    cmake -DT5_ANDROID_VERSION=$VERSION "$T5A/build23/$ed" > /dev/null
    ninja -C "$T5A/build23/$ed" tekken5 > /dev/null
done

# 2. the kit of each edition
rm -rf "$K"
for ed in pal us; do python3 "$here/make_kit.py" "$T5A/build23/$ed" "$(gen_of $ed)" $ed "$K"; done

# 3. the native programs: SDL, the compiler, the translators (executables named lib*.so: the system unpacks them where an
#    app may run them) and libt5gen.so
rm -rf "$OB"; mkdir -p "$L"
"$STRIP" --strip-unneeded -o "$L/libSDL3.so" "$T5A/build23/pal/sdl3/libSDL3.so"
"$STRIP" --strip-all -o "$L/libllvm.so" "$T5A/llvm/android/bin/llvm"
for t in t5disc eerecomp vurecomp; do "$STRIP" --strip-all -o "$L/lib$t.so" "$T5A/tools/bin-android/$t"; done
"$C/bin/clang" --target=aarch64-none-linux-android29 --sysroot="$NDK/$NP/sysroot" -O2 -fPIC -shared -Wall -Wextra -Werror \
    -Wl,-z,max-page-size=16384 -Wl,--build-id=sha1 -o "$L/libt5gen.so" "$repo/android/native/t5gen.c"
"$STRIP" --strip-unneeded "$L/libt5gen.so"

# 4. the PC reference run of each plan, with the same compiler (built for the PC) and the same SDL the APK carries
for ed in pal us; do
    python3 "$here/run_plan.py" "$K" $ed "$(gen_of $ed)" "$L/libSDL3.so" "$C/bin/llvm" "$T5A/ref/$ed" --record
done

# 5. the assets: kit zips (fixed dates, sorted) and the expected SHA-256 of each library
A=$OB/assets; mkdir -p "$A/modelb/pal" "$A/modelb/us" "$A/licenses"
python3 - "$K" "$A/modelb" <<'PY'
import json, pathlib, sys, zipfile
k, a = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
def pack(src, prefix, out):
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for p in sorted(x for x in src.rglob("*") if x.is_file()):
            info = zipfile.ZipInfo(prefix + p.relative_to(src).as_posix(), date_time=(2026, 12, 15, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, p.read_bytes())
pack(k / "common/kit", "kit/", a / "common.zip")
for ed in ("pal", "us"):
    pack(k / ed, ed + "/", a / f"{ed}.zip")
    (a / ed / "library.sha256").write_text(json.loads((k / ed / "plan.json").read_text())["sha256"] + "\n")
PY
cp "$T5A/dl/llvm/llvm-project-23.1.4.src/llvm/LICENSE.TXT" "$A/licenses/LLVM-Apache-2.0-with-LLVM-exception.txt"
if [ -f "$NDK/NOTICE" ]; then cp "$NDK/NOTICE" "$A/licenses/Android-NDK-NOTICE.txt"; fi
ls -l "$A/modelb" "$L"

# 6. the APK
T5_LIBDIR="$L" T5_ASSETS_EXTRA="$A" T5_COMPRESS_LIBS=1 bash "$repo/tools/android/make_apk.sh" "$T5A/out/Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.3.apk"
echo "[preview3] $(( $(date +%s) - t0 )) s"

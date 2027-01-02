#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
#
# The checks the Android preview allows, all static (nothing is installed or run): the zip's integrity, the alignment of the
# native libraries, their architecture and page alignment, the manifest as Android reads it, the signature, and the SHA-256.
#
#   tools/android/verify_apk.sh <apk>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
apk=$1
BT=/usr/lib/android-sdk/build-tools/debian
NDK=${NDK:-$HOME/t4-android/android-ndk-r30}
R=$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

echo "== zip integrity"
unzip -tq "$apk"
unzip -l "$apk" | tail -n +1

echo "== alignment"
# Model B (extractNativeLibs="true", Preview 3): the system unpacks the libraries, which are compressed; model A maps them from
# the APK, stored at 16 KB boundaries.
if "$BT/aapt" dump xmltree "$apk" AndroidManifest.xml | grep -A0 'extractNativeLibs' | grep -q '0xffffffff'; then
    echo "extractNativeLibs=true: libraries compressed, unpacked at install time"
    python3 "$here/apkzip.py" "$apk" --check --compress-libs
else
    python3 "$here/apkzip.py" "$apk" --check
fi

echo "== native libraries"
unzip -q "$apk" 'lib/*' -d "$tmp"
for f in "$tmp"/lib/*/*.so; do
    abi=$(basename "$(dirname "$f")")
    machine=$("$R/llvm-readelf" -h "$f" | awk -F: '/Machine/ {gsub(/^ +/, "", $2); print $2}')
    loads=$("$R/llvm-readelf" -lW "$f" | awk '/LOAD/ {print $NF}' | sort -u | tr '\n' ' ')
    echo "$abi/$(basename "$f"): $machine, LOAD alignment $loads"
    [ "$abi" = arm64-v8a ] && [ "$machine" = AArch64 ] && [ "$loads" = "0x4000 " ] || { echo "BAD library"; exit 1; }
done
ls "$tmp/lib"

echo "== manifest"
"$BT/aapt" dump xmltree "$apk" AndroidManifest.xml
"$BT/aapt" dump badging "$apk" 2>&1 | grep -E "^(package|sdkVersion|targetSdkVersion|uses-permission|application-label|native-code|launchable-activity|uses-feature|application:)" || true

echo "== signature"
"$BT/apksigner" verify --verbose --print-certs --min-sdk-version 29 "$apk"

echo "== sha256"
sha256sum "$apk"
stat -c '%s bytes' "$apk"

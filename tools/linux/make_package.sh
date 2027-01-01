#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# The Linux x86-64 package (tar.gz) from the two builds of tools/linux/configure.sh.
# usage: make_package.sh <pal build> <us build> <out dir> [name]
# Environment: T5_SHADERS (the Windows package's shaders/variants.bin: the Vulkan pipeline list, the same on Linux).
set -euo pipefail
pal="$1"; us="$2"; out="$3"
name="${4:-Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1}"
here="$(cd "$(dirname "$0")/../.." && pwd)"
stage="$(mktemp -d)/$name"
mkdir -p "$stage/bin/shaders" "$stage/licenses" "$stage/ISO" "$out"

for exe in "$pal/tekken5" "$us/tekken5us"; do
    [ -x "$exe" ] || { echo "missing $exe"; exit 1; }
    file "$exe" | grep -q 'ELF 64-bit LSB.*x86-64' || { echo "$exe is not an ELF x86-64"; exit 1; }
    strip --strip-unneeded -o "$stage/bin/$(basename "$exe")" "$exe"
done
chmod 755 "$stage/bin/"*
[ -n "${T5_SHADERS:-}" ] && cp "$T5_SHADERS" "$stage/bin/shaders/variants.bin"

install -m 755 "$here/tools/linux/tekken5.sh" "$stage/tekken5.sh"
cp "$here/tools/linux/LEEME-LINUX.md" "$here/tools/linux/README-LINUX.md" "$here/tools/linux/STEAM_DECK.md" "$stage/"
cp "$here/LICENSE" "$here/NOTICE" "$here/CHANGELOG.md" "$stage/"
[ -f "$here/launcher/native_recomp.png" ] && cp "$here/launcher/native_recomp.png" "$stage/icon.png"
echo "${name#Tekken5NativeRecomp-v}" > "$stage/VERSION"
echo "Put your own Tekken 5 disc image (.iso) here: PAL SCES-53202 or NTSC-U SLUS-21059." > "$stage/ISO/PUT_YOUR_ISO_HERE.txt"

ext="${T5_EXT:-$here/../t5ext-linux}"
cp "$here/LICENSE" "$stage/licenses/Tekken5NativeRecomp-LICENSE.txt"
cp "$ext/IronGS/LICENSE" "$stage/licenses/IronGS-LICENSE.txt"
cp "$ext/IronGS/NOTICE" "$stage/licenses/IronGS-NOTICE.txt"
cp "$ext/SDL3/LICENSE.txt" "$stage/licenses/SDL3-Zlib.txt"
cp "$ext/ps2-web-recomp/LICENSE" "$stage/licenses/ps2-web-recomp-MIT.txt"
[ -f "$here/licenses/ps2-web-recomp-ipu-tables-BSD-2-Clause.txt" ] && cp "$here/licenses/ps2-web-recomp-ipu-tables-BSD-2-Clause.txt" "$stage/licenses/"
cat > "$stage/licenses/GCC-runtime-exception.txt" <<'EOF'
bin/tekken5 and bin/tekken5us contain the GNU C++ library (libstdc++) and libgcc, linked statically.
They are distributed under the GNU General Public License version 3 with the GCC Runtime Library Exception,
version 3.1, which allows this use in programs under any license: https://www.gnu.org/licenses/gcc-exception-3.1.html
The programs load at run time, from the system, glibc, libvulkan, OpenSSL's libcrypto (IronNet), SDL's window,
sound and controller libraries (X11 or Wayland, PipeWire/PulseAudio or ALSA); none of them is in this package.
EOF

(cd "$stage" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
tar -C "$(dirname "$stage")" --owner=0 --group=0 --numeric-owner -czf "$out/$name.tar.gz" "$name"
(cd "$out" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")
echo "$out/$name.tar.gz"
ls -l "$out/$name.tar.gz"

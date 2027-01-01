#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
#
# Tekken 5 Native Recomp for Linux x86-64: starts the native game for the edition of the player's disc.
#
#   ./tekken5.sh                 the edition of the disc found (ISO folder, or the last one used)
#   ./tekken5.sh pal | us        that edition (PAL SCES-53202, NTSC-U SLUS-21059)
#   ./tekken5.sh --iso <file>    that disc image from now on
#   ./tekken5.sh --setup         the game's own menu first (settings, disc, controls)
#   ./tekken5.sh --install-desktop   an entry in the applications menu
#   ./tekken5.sh --diagnostics   writes the diagnostic report and says where it is
#
# Saves, settings and logs stay in ./user (or $XDG_DATA_HOME/Tekken5NativeRecomp if this folder cannot be written).
# Nothing here needs Wine or Proton: bin/tekken5 and bin/tekken5us are Linux programs.
set -u
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
version=$(cat "$here/VERSION" 2>/dev/null || echo "?")

if [ -n "${T5_DATA:-}" ]; then data=$T5_DATA
elif mkdir -p "$here/user" 2>/dev/null && [ -w "$here/user" ]; then data="$here/user"
else data="${XDG_DATA_HOME:-$HOME/.local/share}/Tekken5NativeRecomp"
fi
mkdir -p "$data/registros" || { echo "cannot write $data" >&2; exit 1; }
log="$data/registros/launcher.log"

edition=""
iso=""
install_desktop=0
diagnostics=0
pass=""
while [ $# -gt 0 ]; do
    case "$1" in
        pal|PAL) edition=pal ;;
        us|US|ntsc-u|NTSC-U) edition=us ;;
        --iso) shift; iso=${1:-} ;;
        --iso=*) iso=${1#--iso=} ;;
        --install-desktop) install_desktop=1 ;;
        --diagnostics) diagnostics=1 ;;
        *) pass="$pass
$1" ;;
    esac
    shift
done

# The edition of a disc image: the boot program's name is in its first megabytes (SYSTEM.CNF and the root folder).
edition_of() {
    [ -f "$1" ] || return 1
    if head -c 8388608 "$1" 2>/dev/null | grep -a -q 'SLUS_210\.59'; then echo us
    elif head -c 8388608 "$1" 2>/dev/null | grep -a -q 'SCES_532\.02'; then echo pal
    else return 1
    fi
}
ini_iso() { sed -n 's/^iso = //p' "$1" 2>/dev/null | head -n 1; }

if [ -n "$iso" ]; then
    case "$iso" in /*) ;; *) iso="$(pwd)/$iso" ;; esac
    found=$(edition_of "$iso") || { echo "Tekken 5 Native Recomp: $iso is not Tekken 5 PAL (SCES-53202) or NTSC-U (SLUS-21059)" >&2; exit 2; }
    [ -z "$edition" ] && edition=$found
fi
if [ -z "$edition" ] && [ -f "$data/edicion" ]; then edition=$(cat "$data/edicion"); fi
if [ -z "$edition" ]; then
    for f in "$here"/ISO/*.iso "$here"/ISO/*.ISO "$here"/*.iso "$here"/*.ISO; do
        [ -f "$f" ] || continue
        if e=$(edition_of "$f"); then edition=$e; iso=$f; break; fi
    done
fi
[ -z "$edition" ] && edition=pal  # no disc yet: the game's menu asks for one
echo "$edition" > "$data/edicion"

if [ "$edition" = us ]; then exe="$here/bin/tekken5us"; user="$data/ntsc-u"; else exe="$here/bin/tekken5"; user="$data/pal"; fi
mkdir -p "$user"
# A disc already in the settings is not passed again; a new one is, and the game keeps it.
if [ -n "$iso" ] && [ "$(ini_iso "$user/tekken5.ini")" = "$iso" ]; then iso=""; fi

report() {
    echo "== Tekken 5 Native Recomp $version (Linux) $(date '+%Y-%m-%d %H:%M:%S')"
    echo "edition: $edition  program: $exe"
    echo "data: $data"
    echo "system: $(uname -srm)"
    [ -r /etc/os-release ] && . /etc/os-release && echo "distribution: ${PRETTY_NAME:-?}"
    echo "glibc: $(getconf GNU_LIBC_VERSION 2>/dev/null || echo ?)"
    echo "cpu: $(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -n 1) ($(nproc 2>/dev/null) threads)"
    grep -q ' avx2' /proc/cpuinfo && echo "cpu flags: avx2" || { grep -q ' sse4_1' /proc/cpuinfo && echo "cpu flags: sse4.1" || echo "cpu flags: sse2"; }
    echo "memory: $(sed -n 's/^MemTotal: *//p' /proc/meminfo)"
    echo "session: ${XDG_SESSION_TYPE:-?}  WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-}  DISPLAY=${DISPLAY:-}  SteamDeck=${SteamDeck:-}  gamescope=${GAMESCOPE_WAYLAND_DISPLAY:-}"
    echo "steam: ${SteamAppId:-${SteamGameId:-no}}"
    for lib in libvulkan.so.1 libcrypto.so.3 libasound.so.2 libpulse.so.0 libwayland-client.so.0 libX11.so.6 libdecor-0.so.0; do
        if ldconfig -p 2>/dev/null | grep -q "$lib"; then echo "library $lib: yes"; else echo "library $lib: NOT FOUND"; fi
    done
    ls /usr/share/vulkan/icd.d /etc/vulkan/icd.d 2>/dev/null | grep -i json | sed 's/^/vulkan driver: /'
    if [ -x "$exe" ]; then echo "program: $(sha256sum "$exe" | cut -c1-16)"; else echo "program: MISSING or not executable"; fi
    missing=$(ldd "$exe" 2>/dev/null | grep 'not found')
    [ -n "$missing" ] && echo "missing libraries: $missing"
    echo "disc: ${iso:-$(ini_iso "$user/tekken5.ini")}"
}
report > "$log" 2>&1

if [ "$diagnostics" = 1 ]; then
    cat "$log"
    echo
    echo "Report: $log"
    echo "Game log of the last run: $user/registros/sistema.log"
    exit 0
fi

if [ "$install_desktop" = 1 ]; then
    apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
    mkdir -p "$apps"
    cat > "$apps/tekken5-native-recomp.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Tekken 5 Native Recomp
Comment=Tekken 5, native for Linux (your own disc)
Exec="$here/tekken5.sh"
Path=$here
Icon=$here/icon.png
Terminal=false
Categories=Game;
EOF
    echo "Added to the applications menu: $apps/tekken5-native-recomp.desktop"
    exit 0
fi

if [ ! -x "$exe" ]; then
    echo "Tekken 5 Native Recomp: $exe is missing or not executable (chmod +x bin/*)" >&2
    exit 1
fi

# The arguments left, as they came, and the disc when it is new.
set --
old_ifs=$IFS
IFS='
'
for a in $pass; do [ -n "$a" ] && set -- "$@" "$a"; done
IFS=$old_ifs
[ -n "$iso" ] && set -- --iso "$iso" "$@"
# No disc in the settings and none found: the game's own menu opens on the disc list.
if [ -z "$iso" ] && [ -z "$(ini_iso "$user/tekken5.ini")" ]; then set -- --setup "$@"; fi

cd "$here/bin" || exit 1
echo "start: $exe --user-dir $user $*" >> "$log"
"$exe" --user-dir "$user" "$@"
code=$?
echo "end: exit $code $(date '+%H:%M:%S')" >> "$log"
if [ "$code" -ne 0 ]; then
    echo "Tekken 5 Native Recomp ended with code $code. Logs: $log and $user/registros/sistema.log" >&2
fi
exit $code

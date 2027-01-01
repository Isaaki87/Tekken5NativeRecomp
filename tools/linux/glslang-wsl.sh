#!/bin/sh
# Build helper for WSL only: runs the pinned Windows glslang.exe (deps.lock.json) so the SPIR-V is byte-identical to
# the Windows build's. Paths are translated for the Windows program; nothing of it goes in the package.
exe="${T5_GLSLANG_EXE:?set T5_GLSLANG_EXE to glslang.exe}"
args=""
for a in "$@"; do
  case "$a" in
    -I/*) a="-I$(wslpath -w "${a#-I}")" ;;
    /*) a="$(wslpath -w "$a" 2>/dev/null || echo "$a")" ;;
  esac
  args="$args '$(printf %s "$a" | sed "s/'/'\\\\''/g")'"
done
eval "exec \"\$exe\" $args"

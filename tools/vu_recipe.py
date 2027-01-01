#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Describes recorded VU1 or VU0 programs as pieces of the disc: vu_recipe.py <recorded dir> <extracted image dir> <recipe>

Maintainer tool. The recipe holds only where each piece of a recorded program lies in the files `t5disc extract`
writes (file, offset, length) and the SHA-256 of every program put back together: no byte of the game. On the
player's PC `t5disc vu <iso> <recipe> <dir>` puts the programs back together from that player's own disc and
`vurecomp` translates them. A piece that is not on the disc is left as zeros; that is accepted only when
`vurecomp` still gives the same output (checked by the maintainer: tools/vu_recipe.py --check)."""
import hashlib
import pathlib
import sys

SOURCES = ("main_image.elf",) + tuple(f"module{i}.bin" for i in range(7))


def runs_for(code, src):
    pos, runs, zeroed = 0, [], 0
    while pos < len(code):
        if code[pos:pos + 8] == b"\0" * 8:
            pos += 8
            continue
        best = None
        for name in SOURCES:
            data = src[name]
            key = code[pos:pos + 8]
            i = data.find(key)
            while i != -1:
                n = 8
                while pos + n < len(code) and i + n < len(data) and data[i + n] == code[pos + n]:
                    n += 1
                n -= n % 8
                if n and (not best or n > best[2]):
                    best = (name, i, n)
                if best and best[2] >= 4096:
                    break
                i = data.find(key, i + 1)
        if best:
            runs.append((pos, best[0], best[1], best[2]))
            pos += best[2]
        else:
            zeroed += 8
            pos += 8
    return runs, zeroed


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    recorded, image, out = map(pathlib.Path, sys.argv[1:])
    src = {name: (image / name).read_bytes() for name in SOURCES}
    zero = all(f.stat().st_size == 4096 for f in recorded.glob("*.bin"))
    lines = ["# Tekken 5 Native Recomp VU0 recipe 1: program <key>_<entry> <sha256 of the 4096 bytes put back> 4096," if zero else
             "# Tekken 5 Native Recomp VU1 recipe 1: program <key>_<entry> <sha256 of the 16384 bytes put back>,",
             f"# then run <offset in VU{0 if zero else 1} code memory> <file written by t5disc extract> <offset> <length>. No game data."]
    total = 0
    for f in sorted(recorded.glob("*.bin")):
        code = f.read_bytes()
        runs, zeroed = runs_for(code, src)
        rebuilt = bytearray(len(code))
        for dest, name, off, n in runs:
            rebuilt[dest:dest + n] = src[name][off:off + n]
        total += zeroed
        lines.append(f"program {f.stem} {hashlib.sha256(rebuilt).hexdigest()}" + (" 4096" if len(code) == 4096 else ""))
        lines += [f"run {dest} {name} {off} {n}" for dest, name, off, n in runs]
        if zeroed:
            print(f"{f.name}: {zeroed} bytes not on the disc, left as zeros")
    out.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    print(f"{out}: {sum(1 for l in lines if l.startswith('program'))} programs, {total} bytes left as zeros")


main()

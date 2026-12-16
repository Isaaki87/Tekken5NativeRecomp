#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Puts the private portable kit together: private_kit.py <tekken5.exe> <folder of the Visual C++ runtime> <kit> [--against <folder>]

The kit is for its owner's own machines: the program is compiled from the game's code and must not be given away.
The kit must not exist, or be one of these without anything of a player in it. --against: no 32 bytes of any file of that
folder (the extracted game) may be in the kit."""
import hashlib
import os
import pathlib
import shutil
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
RUNTIME = ("MSVCP140.dll", "MSVCP140_ATOMIC_WAIT.dll", "VCRUNTIME140.dll", "VCRUNTIME140_1.dll")
TEXTS = {
    "LICENSE": "LICENSE", "NOTICE": "NOTICE", "licenses/SDL3-Zlib.txt": "licenses/SDL3-Zlib.txt", "licenses/ps2-web-recomp-MIT.txt": "licenses/ps2-web-recomp-MIT.txt",
    "licenses/ps2-web-recomp-ipu-tables-BSD-2-Clause.txt": "licenses/ps2-web-recomp-ipu-tables-BSD-2-Clause.txt", "external/IronGS/LICENSE": "licenses/IronGS-LICENSE.txt",
    "external/IronGS/NOTICE": "licenses/IronGS-NOTICE.txt", "docs/KIT_ALLYX.txt": "LEEME.txt",
}


def sha256(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def game_data(files, folder):
    chunks = set()
    for p in pathlib.Path(folder).rglob("*"):
        if p.is_file():
            b = p.read_bytes()
            chunks.update(c for i in range(0, len(b) - 31, 16) if len(set(c := b[i:i + 32])) > 12)
    found = []
    for p in files:
        b = p.read_bytes()
        found += [(p.name, i, b[i:i + 32]) for i in range(0, len(b) - 31, 4) if b[i:i + 32] in chunks]
    return len(chunks), found


def main():
    if len(sys.argv) not in (4, 6):
        sys.exit(__doc__)
    exe, runtime, kit = map(pathlib.Path, sys.argv[1:4])
    if (kit / "user").exists() and any(p.name != "tekken5.ini" for p in (kit / "user").iterdir()):
        sys.exit(f"{kit / 'user'} has a player's files: nothing done")
    if kit.exists():
        if not (kit / "tekken5.exe").exists():
            sys.exit(f"{kit} is not a kit: nothing done")
        shutil.rmtree(kit)
    (kit / "licenses").mkdir(parents=True)
    (kit / "user").mkdir()
    shutil.copyfile(exe, kit / "tekken5.exe")
    for name in RUNTIME:
        shutil.copyfile(runtime / name, kit / name)
    for source, to in TEXTS.items():
        shutil.copyfile(ROOT / source, kit / to)
    (kit / "user" / "tekken5.ini").write_text("# Tekken 5 Native Recomp: lo que falta toma su valor inicial. Se edita desde el menú.\nwindow = fullscreen\noutput = 1080\nscale = 2\nvideo = pal50\nisa = auto\nthreads = ee-vu-gs\nfast_boot = 1\nmemory_card = 1\n", encoding="utf-8")
    files = sorted(p for p in kit.rglob("*") if p.is_file())
    if len(sys.argv) == 6:
        count, found = game_data(files, sys.argv[5])
        print(f"{count} pieces of the game looked for, {len(found)} found")
        for f in found[:20]:
            print("  ", f)
    (kit / "SHA256.txt").write_text("".join(f"{sha256(p)}  {p.relative_to(kit).as_posix()}\n" for p in files if p.parent.name != "user"), encoding="utf-8", newline="\n")
    print(f"{kit}: {len(files) + 1} files, {sum(p.stat().st_size for p in files) / 1e6:.1f} MB")


main()

#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Translates the game from its disc: generate.py <iso> <tools> <out> [--probes] [--us]

Maintainer tool, the steps of launcher/Generate.cs. <tools>: t5disc, eerecomp and vurecomp. <out>: image/ and vurec/
(protected: keep it in private/) and gen/{ee,vu1,vu0}, what host/CMakeLists.txt takes as PS2_GENERATED and
T5_VU1_GENERATED and T5_VU0_GENERATED. --probes: with IronCheats' points. --us: the NTSC-U edition. Tekken 5 and the programs it changes itself for (Tekken 1, 2 and
3 of Arcade History, Devil Within and their loader) go in one translation."""
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PROGRAMS = ("TK5DATA4.BIN", "T1.BIN", "T2.BIN", "T3.BIN", "DW.BIN")


def main():
    probes, us = "--probes" in sys.argv, "--us" in sys.argv
    data = {"recipe": "vu1_recipe_us.txt", "entries": "mode_entries_us.txt", "probes": "t5_slus21059.probes"} if us else {"recipe": "vu1_recipe.txt", "entries": "mode_entries.txt", "probes": "t5_sces53202.probes"}
    iso, tools, out = (pathlib.Path(a).resolve() for a in [a for a in sys.argv[1:] if not a.startswith("--")])

    def run(name, *args):
        subprocess.run([str(tools / (name + ".exe"))] + [str(a) for a in args], check=True, stdout=subprocess.DEVNULL)

    fresh = out / "fresh"
    shutil.rmtree(fresh, ignore_errors=True)
    run("t5disc", "extract", iso, out / "image")
    run("t5disc", "vu", iso, ROOT / "data" / data["recipe"], out / "vurec")
    run("t5disc", "vu", iso, ROOT / "data" / data["recipe"].replace("vu1", "vu0"), out / "vurec0")
    args = [out / "image" / "main_image.elf", "--entries", ROOT / "data" / data["entries"]]
    if probes:
        args += ["--probes", ROOT / "data" / "ironcheats" / data["probes"]]
    for p in PROGRAMS:
        args += ["--program", out / "image" / "programs" / p]
    run("eerecomp", *args, "--out", fresh / "ee")
    run("vurecomp", out / "vurec", fresh / "vu1")
    run("vurecomp", out / "vurec0", fresh / "vu0", "--vu0")
    changed = 0
    for new in sorted(p for p in fresh.rglob("*") if p.is_file()):  # what did not change keeps its date: no needless compilation
        old = out / "gen" / new.relative_to(fresh)
        if not old.exists() or old.read_bytes() != new.read_bytes():
            old.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(new, old)
            changed += 1
    for old in [p for p in (out / "gen").rglob("*") if p.is_file() and not (fresh / p.relative_to(out / "gen")).exists()]:
        old.unlink()
        changed += 1
    shutil.rmtree(fresh)
    print(f"{out / 'gen'}: {changed} files changed")


if __name__ == "__main__":
    main()

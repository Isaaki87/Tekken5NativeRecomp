#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""The PC reference run of a model B plan: run_plan.py <kit> <edition> <gen dir> <libSDL3.so> <llvm> <work> [-j N] [--record]

Does what the app's generator does (Generator.java), in the same work folder layout W:
  W/kit -> <kit>/common/kit plus kit/<ed> and kit/libSDL3.so, W/gen = the translators' output, W/obj = objects.
Checks the generated code against <ed>/gen.sha256, runs every compile job in W with <llvm> <tool> <args>, archives,
links, strips, and prints the SHA-256 of the library. --record writes it into plan.json (the value the device checks)."""
import concurrent.futures
import hashlib
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time


def tree_list(root):
    root = pathlib.Path(root)
    return "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(root).as_posix()}\n"
                   for p in sorted(root.rglob("*")) if p.is_file())


def main():
    argv = [a for a in sys.argv[1:] if not a.startswith("-")]
    jobs_n = int(sys.argv[sys.argv.index("-j") + 1]) if "-j" in sys.argv else os.cpu_count()
    if "-j" in sys.argv:
        argv.remove(str(jobs_n))
    kit, ed, gen, sdl, llvm, work = (pathlib.Path(a).resolve() if i != 1 else a for i, a in enumerate(argv))
    plan_path = kit / ed / "plan.json"
    plan = json.loads(plan_path.read_text())
    if tree_list(gen) != (kit / ed / "gen.sha256").read_text():
        sys.exit("the generated code is not the one of gen.sha256")
    reuse = "--reuse" in sys.argv  # as the device after an interruption: objects already built are kept
    if not reuse:
        shutil.rmtree(work, ignore_errors=True)
    shutil.rmtree(work / "kit", ignore_errors=True)
    (work / "kit").mkdir(parents=True)
    for e in (kit / "common/kit").iterdir():
        os.symlink(e, work / "kit" / e.name)
    os.symlink(kit / ed, work / "kit" / ed)
    shutil.copyfile(sdl, work / "kit/libSDL3.so")
    if not (work / "gen").exists():
        os.symlink(gen, work / "gen")

    def run(args, out=None):
        if out:  # as Generator.java: written under another name, then renamed
            args = [a + ".tmp" if a == out else a for a in args]
        r = subprocess.run([str(llvm), *args], cwd=work, capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f"failed: {' '.join(args)[:300]}\n{r.stderr[-3000:]}")
        if out:
            os.replace(work / (out + ".tmp"), work / out)

    t0 = time.time()
    for j in plan["compile"]:
        (work / j["out"]).parent.mkdir(parents=True, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(jobs_n) as pool:
        list(pool.map(lambda j: run(j["args"], j["out"]), [j for j in plan["compile"] if not (work / j["out"]).is_file()]))
    t1 = time.time()
    (work / "obj/libps2game.a").unlink(missing_ok=True)  # llvm-ar qc appends
    run(plan["archive"])
    run(plan["link"])
    run(plan["strip"])
    digest = hashlib.sha256((work / plan["library"]).read_bytes()).hexdigest()
    print(f"{ed}: {len(plan['compile'])} objects in {t1 - t0:.0f} s, link {time.time() - t1:.0f} s; "
          f"{plan['library']} {(work / plan['library']).stat().st_size} bytes sha256 {digest}")
    if "--record" in sys.argv:
        plan["sha256"] = digest
        plan_path.write_text(json.dumps(plan, indent=1) + "\n")


if __name__ == "__main__":
    main()

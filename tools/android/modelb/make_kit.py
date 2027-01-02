#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Model B kit of one edition, from its CMake build made with clang 23: make_kit.py <build dir> <gen dir> <edition> <out>

The device builds the game from the player's disc with what this leaves in <out> (assets/modelb of the APK):

  <ed>/plan.json     every step the device runs, in a work folder W: compile the generated code, archive the EE units,
                     link, strip. Each command is "<tool> <args>" for the llvm multi-call program, with paths relative to W
                     (gen/ = the translators' output, kit/ = this kit, obj/ = objects), so it is the same string on any
                     machine and the objects are the same bytes (phase B4).
  <ed>/engine/       what the link takes that is not generated code (the game's own objects, ps2runtime, IronCheats,
                     IronGS), without debug sections.
  <ed>/gen.sha256    the generated code the translators must give (sha256, two spaces, path under gen/, sorted).
  common/            kit/sysroot (the headers the generated code reads, the system files the linker opens), kit/clang
                     (the compiler's resource folder: those builtin headers, compiler-rt builtins and libunwind) and
                     kit/include (ps2-web-recomp's runtime headers).

The expected SHA-256 of the stripped library is added by run_plan.py (the PC reference run of the same plan)."""
import hashlib
import json
import os
import pathlib
import shlex
import shutil
import subprocess
import sys

NDK = pathlib.Path.home() / "t4-android/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64"
CLANG23 = pathlib.Path.home() / "t5-android/clang23"
STRIP = NDK / "bin/llvm-strip"
LINK_SYSTEM = ["29/crtbegin_so.o", "29/crtend_so.o", "29/libandroid.so", "29/libc.so", "29/libdl.so", "29/liblog.so",
               "29/libm.so", "29/libc++.a", "libc++_static.a", "libc++abi.a"]  # 29/libc++.a: the script behind -lc++


def ninja(build, *args):
    return subprocess.run(["ninja", "-C", str(build), *args], check=True, capture_output=True, text=True).stdout


def command_of(build, target):
    line = ninja(build, "-t", "commands", target).strip().splitlines()[-1]
    part = [p for p in line.split("&&") if "clang++" in p or "llvm-ar" in p]
    if not part:
        sys.exit(f"no command for {target}: {line[:200]}")
    return shlex.split(part[0])


def tree_list(root):
    root = pathlib.Path(root)
    return "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(root).as_posix()}\n"
                   for p in sorted(root.rglob("*")) if p.is_file())


def main():
    build, gen, ed, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]).resolve(), sys.argv[3], pathlib.Path(sys.argv[4])
    lib = f"libtekken5{ed}.so"
    cache = dict(l.split("=", 1) for l in (build / "CMakeCache.txt").read_text().splitlines() if "=" in l and not l.startswith(("#", "//")))
    ext = pathlib.Path(cache["T5_EXTERNAL:PATH"])
    runtime_inc = (ext / "ps2-web-recomp/runtime/include").resolve()
    sysroot = (NDK / "sysroot").resolve()
    edir = out / ed
    shutil.rmtree(edir, ignore_errors=True)
    (edir / "engine").mkdir(parents=True)

    def rel(path):
        """A path of the build as the device sees it, relative to W; None for one it has no use for."""
        p = pathlib.Path(path)
        if not p.is_absolute():
            p = (build / p)
        p = pathlib.Path(os.path.realpath(p))  # the clang 23 build sees the NDK through links
        for base, to in ((gen, "gen"), (runtime_inc, "kit/include"), (sysroot, "kit/sysroot")):
            if p == base or base in p.parents:
                return to + ("/" + p.relative_to(base).as_posix() if p != base else "")
        return None

    link = command_of(build, lib)
    generated_objs = [a for a in link if a.endswith(".o") and ("/vu1/" in a or "/vu0/" in a)]
    archive_cmd = command_of(build, "ps2-web-recomp/libps2game.a")
    ee_objs = [a for a in archive_cmd if a.endswith(".o")]
    jobs, headers = [], set()
    for obj in ee_objs + generated_objs:
        cmd = command_of(build, obj)
        args, i = [], 1
        src = None
        while i < len(cmd):
            a = cmd[i]
            if a in ("-MD",) or a == "-g" or a.startswith("-ffile-prefix-map="):
                i += 1
                continue
            if a in ("-MT", "-MF", "-o"):
                i += 2
                continue
            if a == "-c":
                src = cmd[i + 1]
                i += 2
                continue
            if a.startswith("--sysroot="):
                args.append("--sysroot=kit/sysroot")
            elif a.startswith("-I") or a == "-isystem":
                d = a[2:] if a.startswith("-I") else cmd[i + 1]
                r = rel(d)
                if r is not None:
                    args.append("-I" + r)
                if a == "-isystem":
                    i += 1
            else:
                args.append(a)
            i += 1
        s = rel(src)
        if s is None or not s.startswith("gen/"):
            sys.exit(f"{obj}: source {src} is not generated code")
        o = "obj/" + s[len("gen/"):].rsplit(".", 1)[0] + ".o"
        line = ["clang++", "-resource-dir=kit/clang", *args, "-c", s, "-o", o]
        bad = [a for a in line if "/mnt/" in a or "/home/" in a]
        if bad:
            sys.exit(f"{obj}: paths of this PC left in the command: {bad}")
        jobs.append({"out": o, "src": s, "args": line})
        for d in ninja(build, "-t", "deps", obj).splitlines()[1:]:
            d = d.strip()
            if d:
                headers.add(d)
    by_build = {os.path.normpath(build / o) if not pathlib.Path(o).is_absolute() else o: j["out"] for o, j in zip(ee_objs + generated_objs, jobs)}

    def obj_of(a):
        return by_build[os.path.normpath(build / a) if not pathlib.Path(a).is_absolute() else a]

    archive = ["llvm-ar", "qcD", "obj/libps2game.a", *[obj_of(a) for a in ee_objs]]

    # The link: generated objects and the archive from obj/, the engine from kit/engine, SDL from kit/libSDL3.so.
    largs, engine_index, i = ["clang++", "-resource-dir=kit/clang"], 0, 1
    while i < len(link):
        a = link[i]
        if a == "-g":
            i += 1
            continue
        if a == "-o":
            largs += ["-o", "obj/" + lib]
            i += 2
            continue
        if a.startswith("--sysroot="):
            largs.append("--sysroot=kit/sysroot")
        elif a.startswith("-Map="):
            largs.append(f"-Map=obj/tekken5{ed}.map")
        elif a.endswith(".o") and a in generated_objs:
            largs.append(obj_of(a))
        elif a.endswith("libps2game.a"):
            largs.append("obj/libps2game.a")
        elif a.endswith("libSDL3.so"):
            largs.append("kit/libSDL3.so")
        elif a.endswith((".o", ".a")):
            name = f"{engine_index:02d}_{pathlib.Path(a).name}"
            dst = edir / "engine" / name
            if not dst.exists():
                shutil.copyfile(build / a, dst)
                subprocess.run([str(STRIP), "--strip-debug", str(dst)], check=True)
                engine_index += 1
            largs.append(f"kit/{ed}/engine/{name}")
        else:
            largs.append(a)
        i += 1
    bad = [a for a in largs if "/mnt/" in a or "/home/" in a]
    if bad:
        sys.exit(f"link: paths of this PC left in the command: {bad}")

    # the translators' data of the edition, under the names Generator.java uses
    repo = pathlib.Path(__file__).resolve().parents[3]
    us = ed == "us"
    (edir / "data").mkdir()
    for src, dst in (("vu1_recipe_us.txt" if us else "vu1_recipe.txt", "vu1_recipe.txt"),
                     ("vu0_recipe_us.txt" if us else "vu0_recipe.txt", "vu0_recipe.txt"),
                     ("mode_entries_us.txt" if us else "mode_entries.txt", "mode_entries.txt"),
                     ("ironcheats/t5_slus21059.probes" if us else "ironcheats/t5_sces53202.probes", "ironcheats.probes")):
        shutil.copyfile(repo / "data" / src, edir / "data" / dst)

    plan = {"edition": ed, "library": lib, "compile": jobs, "archive": archive, "link": largs,
            "strip": ["llvm-strip", "--strip-unneeded", "-o", lib, "obj/" + lib], "sha256": None}
    (edir / "plan.json").write_text(json.dumps(plan, indent=1) + "\n")
    (edir / "gen.sha256").write_text(tree_list(gen))

    # common/: what the generated code reads and the link opens (the union of both editions: written, never removed).
    common = out / "common"
    for h in sorted(headers):
        p = pathlib.Path(h)
        if not p.is_absolute():
            p = build / p
        p = pathlib.Path(os.path.realpath(p))
        if sysroot in p.parents:
            dst = common / "kit/sysroot" / p.relative_to(sysroot)
        elif "/lib/clang/" in str(p):
            dst = common / "kit/clang/include" / str(p).split("/include/", 1)[1]
            p = CLANG23 / "lib/clang/23/include" / str(p).split("/include/", 1)[1]
        else:
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, dst)
    for f in LINK_SYSTEM:
        dst = common / "kit/sysroot/usr/lib/aarch64-linux-android" / f
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(sysroot / "usr/lib/aarch64-linux-android" / f, dst)
        if dst.suffix == ".a" and not dst.read_bytes().startswith(b"INPUT"):
            subprocess.run([str(STRIP), "--strip-debug", str(dst)], check=True)
    # compiler-rt builtins, libunwind and libatomic (-latomic must resolve even though nothing of it is used), in the
    # folder clang 23 looks in first (copies, not links: the kit is a zip)
    for f, to in (("lib/linux/libclang_rt.builtins-aarch64-android.a", "libclang_rt.builtins.a"),
                  ("lib/linux/aarch64/libunwind.a", "libunwind.a"), ("lib/linux/aarch64/libatomic.a", "libatomic.a")):
        dst = common / "kit/clang/lib/aarch64-none-linux-android29" / to
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(CLANG23 / "lib/clang/23" / f, dst)
    shutil.copytree(runtime_inc, common / "kit/include", dirs_exist_ok=True)
    print(f"{ed}: {len(jobs)} compile jobs, {engine_index} engine inputs, {len(headers)} headers read")


if __name__ == "__main__":
    main()

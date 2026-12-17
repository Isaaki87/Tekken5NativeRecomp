#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Builds the three programs a release carries, reproducibly: build_tools.py <out>

t5disc.exe (this repository), eerecomp.exe and vurecomp.exe (external/ps2-web-recomp, as tools/fetch_deps.py leaves
it). Paths are recorded as "." (-ffile-prefix-map) and the linker writes no time stamp (/Brepro), so the same commit
built with the same clang gives the same files in any folder: the release's tools can be checked against the source.
Needs clang++ 23.1.4 (the release's version), CMake and Ninja on PATH, and the Visual Studio C++ libraries."""
import hashlib
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def build(src, out, targets):
    # The options go in through a CMake file, one argument each, so folders with spaces stay whole.
    out.mkdir(parents=True, exist_ok=True)
    maps = {ROOT.as_posix(): ".", str(ROOT): ".", out.as_posix(): "build", str(out): "build"}
    inject = out / "reproducible.cmake"
    inject.write_text("".join(f"add_compile_options([[-ffile-prefix-map={k}={v}]])\n" for k, v in maps.items())
                      + "add_link_options(-Xlinker /Brepro)\n", encoding="utf-8")
    subprocess.run(["cmake", "-S", str(src), "-B", str(out), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                    "-DCMAKE_CXX_COMPILER=clang++",
                    "-DCMAKE_PROJECT_INCLUDE=" + inject.as_posix()],
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["ninja", "-C", str(out), *targets], check=True, stdout=subprocess.DEVNULL)


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    shutil.rmtree(out, ignore_errors=True)
    tools = out / "tools"
    tools.mkdir(parents=True)
    build(ROOT, out / "t5", ["t5disc"])
    build(ROOT / "external" / "ps2-web-recomp", out / "ps2wr", ["eerecomp", "vurecomp"])
    for name, at in (("t5disc.exe", out / "t5"), ("eerecomp.exe", out / "ps2wr"), ("vurecomp.exe", out / "ps2wr")):
        shutil.copyfile(at / name, tools / name)
        print(hashlib.sha256((tools / name).read_bytes()).hexdigest() + "  " + name)


if __name__ == "__main__":
    main()

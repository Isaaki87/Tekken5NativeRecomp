#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""The portable LLVM the launcher downloads when the PC has no LLVM 23.1.4 of its own:
make_toolchain.py --msi LLVM-23.1.4-win64.msi --license LICENSE.TXT --out <dir>

Maintainer tool (Windows). Takes LLVM's official installer, checked against the SHA-256 GitHub publishes for it,
unpacks it with "msiexec /a" (no administrator rights, nothing installed) and keeps only what the game's build runs:
clang, lld-link, llvm-ar, llvm-rc, llvm-mt, clang's own headers and builtins library, and LLVM's licence. clang++.exe
is clang.exe under another name: the launcher makes it, so the zip holds it once.

Writes <out>/Tekken5NativeRecomp-build-tools-llvm-23.1.4.zip, the same bytes from the same installer (fixed times,
sorted entries), and prints its size, SHA-256 and unpacked size for data/toolchain.json.
LLVM is Apache License 2.0 with LLVM Exceptions: it may be redistributed with its licence, which the zip carries."""
import argparse
import hashlib
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import zipfile

MSI_SHA256 = "15e49aca3540991a6f28a0e57babab67da82155c4f73f79dd5e8666a851f9127"  # LLVM-23.1.4-win64.msi, GitHub's digest
MSI_URL = "https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.4/LLVM-23.1.4-win64.msi"
# The installer carries no licence file: llvm/LICENSE.TXT of the same tag.
LICENSE_SHA256 = "8d85c1057d742e597985c7d4e6320b015a9139385cff4cbae06ffc0ebe89afee"
LICENSE_URL = "https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-23.1.4/llvm/LICENSE.TXT"
# No system or processor words in the name: RecompLauncher picks the game's package of a release by them.
NAME = "Tekken5NativeRecomp-build-tools-llvm-23.1.4.zip"
KEEP_FILES = ["bin/clang.exe", "bin/lld-link.exe", "bin/llvm-ar.exe", "bin/llvm-rc.exe", "bin/llvm-mt.exe",
              "lib/clang/23/lib/windows/clang_rt.builtins-x86_64.lib"]
KEEP_TREES = ["lib/clang/23/include"]
FIXED_TIME = (2026, 1, 1, 0, 0, 0)
README = f"""LLVM 23.1.4 for building Tekken 5 Native Recomp on your PC

The files of LLVM's official Windows installer that the game's build uses, unchanged:
  {MSI_URL}
  SHA-256 {MSI_SHA256}
LICENSE.TXT is llvm/LICENSE.TXT of the same release: {LICENSE_URL}
clang++.exe is clang.exe under another name; the launcher makes it when it unpacks this.
LLVM is licensed under the Apache License v2.0 with LLVM Exceptions: LICENSE.TXT. https://llvm.org
"""


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--msi", required=True)
    ap.add_argument("--license", required=True, help=LICENSE_URL)
    ap.add_argument("--out", required=True)
    o = ap.parse_args()
    msi = pathlib.Path(o.msi).resolve()
    if sha256(msi) != MSI_SHA256:
        sys.exit(f"{msi}: not LLVM's official 23.1.4 installer (SHA-256 differs)")
    if sha256(o.license) != LICENSE_SHA256:
        sys.exit(f"{o.license}: not llvm/LICENSE.TXT of llvmorg-23.1.4")
    out = pathlib.Path(o.out)
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        target = pathlib.Path(tmp) / "x"
        r = subprocess.run(["msiexec", "/a", str(msi), "/qn", f"TARGETDIR={target}"])
        if r.returncode != 0:
            sys.exit(f"msiexec /a: exit code {r.returncode}")
        roots = [p.parent.parent for p in target.rglob("bin/clang.exe")]
        if len(roots) != 1:
            sys.exit(f"clang.exe found {len(roots)} times in the unpacked installer")
        root = roots[0]
        files = {}
        for rel in KEEP_FILES:
            files[rel] = (root / rel).read_bytes()
        for tree in KEEP_TREES:
            for p in sorted((root / tree).rglob("*")):
                if p.is_file():
                    files[p.relative_to(root).as_posix()] = p.read_bytes()
        files["LICENSE.TXT"] = pathlib.Path(o.license).read_bytes()
        files["README-Tekken5NativeRecomp.txt"] = README.replace("\n", "\r\n").encode()
    z = out / NAME
    with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as f:
        for rel in sorted(files):
            info = zipfile.ZipInfo(rel, FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            f.writestr(info, files[rel])
    unpacked = sum(len(b) for b in files.values()) + len(files["bin/clang.exe"])  # with clang++.exe
    print(f"{z.name}\n  size {z.stat().st_size}\n  sha256 {sha256(z)}\n  unpacked {unpacked} bytes, {len(files)} files")
    for rel in KEEP_FILES:
        print(f"  {rel} {hashlib.sha256(files[rel]).hexdigest()}")


if __name__ == "__main__":
    main()

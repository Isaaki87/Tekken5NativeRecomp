#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Writes data/toolchain.json: what the launcher downloads to build the game on a PC without build tools.
toolchain_manifest.py --catalog <VS catalog.json> --llvm-zip <zip> --cache <dir> [--out data/toolchain.json]

Maintainer tool (Windows). Every download is pinned by URL, size and SHA-256:
  llvm    the zip tools/make_toolchain.py makes from LLVM's official installer (a release asset of this project)
  cmake   Kitware's official CMake 4.4.4 zip
  ninja   the official Ninja 1.13.2 zip
  msvc    Microsoft's C++ libraries 14.44.35207 and Windows SDK 10.0.26100.7705, the exact packages of Visual Studio
          Build Tools 17.14.43, fetched from Microsoft's servers by the player's PC (never redistributed by this
          project) after the player accepts Microsoft's licence. <VS catalog.json> is the catalog of that VS
          version (the installer keeps it in ProgramData\\Microsoft\\VisualStudio\\Packages\\_Channels); its
          URLs and SHA-256 values are Microsoft's own.
The tool downloads what it needs into <cache>, unpacks the msvc packages as the launcher does (msiexec /a, no
administrator rights), applies the same pruning and records the sizes and the fingerprint files the launcher uses
to recognise a matching Visual Studio already installed."""
import argparse
import hashlib
import json
import msilib
import pathlib
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

VC = "14.44.35207"
VC_PACKAGES = ["Microsoft.VC.14.44.17.14.CRT.Headers.base", "Microsoft.VC.14.44.17.14.CRT.x64.Desktop.base",
               "Microsoft.VC.14.44.17.14.CRT.x64.Store.base", "Microsoft.VC.14.44.17.14.CRT.Redist.X64.base"]
SDK_PACKAGE = "Win11SDK_10.0.26100"
SDK_MSIS = ["Universal CRT Headers Libraries and Sources-x86_en-us.msi", "Windows SDK Desktop Headers x64-x86_en-us.msi",
            "Windows SDK Desktop Headers x86-x86_en-us.msi", "Windows SDK Desktop Libs x64-x86_en-us.msi",
            "Windows SDK for Windows Store Apps Headers-x86_en-us.msi",
            "Windows SDK for Windows Store Apps Headers OnecoreUap-x86_en-us.msi",
            "Windows SDK for Windows Store Apps Libs-x86_en-us.msi", "Windows SDK OnecoreUap Headers x64-x86_en-us.msi",
            "Windows SDK OnecoreUap Headers x86-x86_en-us.msi"]
SDK = "10.0.26100.0"
# What the build never reads: other processors, sources, tools, debug symbols.
DROP = ["Windows Kits/10/Source", "Windows Kits/10/Catalogs", "Windows Kits/10/bin", "Windows Kits/10/DesignTime",
        "Windows Kits/10/Lib/{sdk}/ucrt_enclave", "Windows Kits/10/Include/{sdk}/cppwinrt",
        "Windows Kits/10/Lib/{sdk}/ucrt/x86", "Windows Kits/10/Lib/{sdk}/ucrt/arm64", "Windows Kits/10/Lib/{sdk}/ucrt/arm",
        "Windows Kits/10/Lib/{sdk}/um/x86", "Windows Kits/10/Lib/{sdk}/um/arm64", "Windows Kits/10/Lib/{sdk}/um/arm",
        "VC/Tools/MSVC/{vc}/lib/x64/store", "VC/Tools/MSVC/{vc}/lib/x64/uwp", "VC/Tools/MSVC/{vc}/lib/x64/enclave",
        "VC/Redist/MSVC/14.44.35112/x64/Microsoft.VC143.CXXAMP", "VC/Redist/MSVC/14.44.35112/x64/Microsoft.VC143.OpenMP"]
DROP_EXT = [".pdb", ".msi"]
REDIST = "VC/Redist/MSVC/14.44.35112/x64/Microsoft.VC143.CRT"
DLLS = ["msvcp140.dll", "msvcp140_atomic_wait.dll", "vcruntime140.dll", "vcruntime140_1.dll"]
FINGERPRINT = [f"VC/Tools/MSVC/{VC}/include/yvals_core.h", f"VC/Tools/MSVC/{VC}/include/vector",
               f"VC/Tools/MSVC/{VC}/lib/x64/msvcrt.lib", f"VC/Tools/MSVC/{VC}/lib/x64/msvcprt.lib",
               f"VC/Tools/MSVC/{VC}/lib/x64/vcruntime.lib", f"VC/Tools/MSVC/{VC}/lib/x64/oldnames.lib",
               f"Windows Kits/10/Include/{SDK}/um/Windows.h", f"Windows Kits/10/Include/{SDK}/um/winbase.h",
               f"Windows Kits/10/Include/{SDK}/shared/sdkddkver.h", f"Windows Kits/10/Include/{SDK}/ucrt/corecrt.h",
               f"Windows Kits/10/Lib/{SDK}/um/x64/kernel32.lib", f"Windows Kits/10/Lib/{SDK}/ucrt/x64/ucrt.lib"]
LICENSE = {"name": "Microsoft Visual Studio Build Tools 2022 license terms", "url": "https://go.microsoft.com/fwlink/?LinkId=2179911"}

CMAKE = {"name": "cmake-4.4.4-windows-x86_64.zip", "url": "https://github.com/Kitware/CMake/releases/download/v4.4.4/cmake-4.4.4-windows-x86_64.zip",
         "size": 54400562, "sha256": "bace36e94b31c68ab6fa295f26dfa11219e0701cf7c94b0284a7d1cb13dac536"}
NINJA = {"name": "ninja-win.zip", "url": "https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip",
         "size": 291570, "sha256": "07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65"}
LLVM_URL = "https://github.com/Isaaki87/Tekken5NativeRecomp/releases/download/v0.0.2/{name}"


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def fetch(entry, cache):
    """The file of a pinned SHA-256. Its size is recorded as it is: the VS catalog's size of a VSIX is not the file's."""
    p = cache / entry["name"]
    if not p.exists() or sha256(p) != entry["sha256"]:
        print("downloading", entry["name"], flush=True)
        urllib.request.urlretrieve(entry["url"], p)
    if sha256(p) != entry["sha256"]:
        sys.exit(f"{entry['name']}: SHA-256 differs from the pinned value")
    entry["size"] = p.stat().st_size
    return p


def cabinets(msi):
    db = msilib.OpenDatabase(str(msi), msilib.MSIDBOPEN_READONLY)
    v = db.OpenView("SELECT Cabinet FROM Media")
    v.Execute(None)
    out = []
    while True:
        r = v.Fetch()
        if r is None:
            break
        c = r.GetString(1)
        if c:
            out.append(c)
    v.Close()
    return out


def zip_size(path, prefix="", keep=None):
    with zipfile.ZipFile(path) as z:
        return sum(i.file_size for i in z.infolist() if i.filename.startswith(prefix) and not i.is_dir()
                   and (keep is None or keep(i.filename[len(prefix):])))


def cmake_keep(rel):
    return rel == "bin/cmake.exe" or rel.startswith("share/cmake-4.4/")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--catalog", required=True)
    ap.add_argument("--llvm-zip", required=True)
    ap.add_argument("--cache", required=True)
    ap.add_argument("--out", default=str(pathlib.Path(__file__).resolve().parent.parent / "data" / "toolchain.json"))
    o = ap.parse_args()
    cache = pathlib.Path(o.cache)
    cache.mkdir(parents=True, exist_ok=True)
    cat = json.loads(pathlib.Path(o.catalog).read_text(encoding="utf-8-sig"))
    if cat["info"]["productDisplayVersion"] != "17.14.43":
        sys.exit("the catalog is not Visual Studio 17.14.43's")
    pk = {}
    for p in cat["packages"]:
        pk.setdefault(p["id"], p)

    # msvc: the VC packages, the SDK installers and the cabinets they name.
    payloads = []
    for pid in VC_PACKAGES:
        x = pk[pid]["payloads"][0]
        payloads.append({"name": x["fileName"], "kind": "vsix", "url": x["url"], "size": x["size"], "sha256": x["sha256"].lower()})
    sdk = {pathlib.PurePath(x["fileName"].replace("\\", "/")).name.lower(): x for x in pk[SDK_PACKAGE]["payloads"]}
    cabs = []
    for name in SDK_MSIS:
        x = sdk[name.lower()]
        e = {"name": name, "kind": "msi", "url": x["url"], "size": x["size"], "sha256": x["sha256"].lower()}
        payloads.append(e)
        for c in cabinets(fetch(e, cache)):
            if c.lower() not in [n.lower() for n in cabs]:
                cabs.append(c)
    for c in cabs:
        x = sdk[c.lower()]
        payloads.append({"name": c, "kind": "cab", "url": x["url"], "size": x["size"], "sha256": x["sha256"].lower()})
    for e in payloads:
        fetch(e, cache)

    # Unpack exactly as the launcher does, to measure it and take the fingerprints.
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp) / "msvc"
        for e in payloads:
            if e["kind"] == "vsix":
                with zipfile.ZipFile(cache / e["name"]) as z:
                    for n in z.namelist():
                        if n.startswith("Contents/") and not n.endswith("/"):
                            t = root / n[len("Contents/"):]
                            t.parent.mkdir(parents=True, exist_ok=True)
                            t.write_bytes(z.read(n))
        unpack = pathlib.Path(tmp) / "msi"
        for e in payloads:
            if e["kind"] == "msi":
                r = subprocess.run(["msiexec", "/a", str(cache / e["name"]), "/qn", f"TARGETDIR={unpack}"])
                if r.returncode != 0:
                    sys.exit(f"msiexec /a {e['name']}: exit code {r.returncode}")
        shutil.copytree(unpack / "Windows Kits", root / "Windows Kits", dirs_exist_ok=True)
        drop = [d.format(vc=VC, sdk=SDK) for d in DROP]
        for d in drop:
            shutil.rmtree(root / d, ignore_errors=True)
        for p in list(root.rglob("*")):
            if p.is_file() and p.suffix.lower() in DROP_EXT:
                p.unlink()
        disk = sum(p.stat().st_size for p in root.rglob("*") if p.is_file())
        files = sum(1 for p in root.rglob("*") if p.is_file())
        fingerprint = [{"path": f, "sha256": sha256(root / f)} for f in FINGERPRINT]
        for dll in DLLS:
            if not (root / REDIST / dll).exists():
                sys.exit(f"{REDIST}/{dll} missing")

    llvm = pathlib.Path(o.llvm_zip)
    with zipfile.ZipFile(llvm) as z:
        llvm_files = {n: hashlib.sha256(z.read(n)).hexdigest() for n in ("bin/clang.exe", "bin/lld-link.exe", "bin/llvm-ar.exe", "bin/llvm-rc.exe", "bin/llvm-mt.exe")}
        llvm_disk = sum(i.file_size for i in z.infolist()) + z.getinfo("bin/clang.exe").file_size
    cmake_zip = fetch(CMAKE, cache)
    ninja_zip = fetch(NINJA, cache)
    with zipfile.ZipFile(cmake_zip) as z:
        cmake_exe = hashlib.sha256(z.read("cmake-4.4.4-windows-x86_64/bin/cmake.exe")).hexdigest()
    with zipfile.ZipFile(ninja_zip) as z:
        ninja_exe = hashlib.sha256(z.read("ninja.exe")).hexdigest()

    doc = {
        "format": 1,
        "note": "Pinned build tools for the local generation. Written by tools/toolchain_manifest.py.",
        "components": [
            {"id": "llvm", "name": "LLVM 23.1.4 (clang, lld)", "version": "23.1.4",
             "license": {"name": "Apache License 2.0 with LLVM Exceptions", "url": "https://llvm.org/LICENSE.txt"},
             "downloads": [{"name": llvm.name, "kind": "zip", "url": LLVM_URL.format(name=llvm.name), "size": llvm.stat().st_size, "sha256": sha256(llvm)}],
             "disk": llvm_disk, "files": llvm_files, "system": "LLVM\\bin"},
            {"id": "cmake", "name": "CMake 4.4.4", "version": "4.4.4",
             "license": {"name": "BSD 3-Clause", "url": "https://cmake.org/licensing/"},
             "downloads": [dict(CMAKE, kind="zip", strip="cmake-4.4.4-windows-x86_64/", keep=["bin/cmake.exe", "share/cmake-4.4/"])],
             "disk": zip_size(cmake_zip, "cmake-4.4.4-windows-x86_64/", cmake_keep), "files": {"bin/cmake.exe": cmake_exe}},
            {"id": "ninja", "name": "Ninja 1.13.2", "version": "1.13.2",
             "license": {"name": "Apache License 2.0", "url": "https://github.com/ninja-build/ninja/blob/v1.13.2/COPYING"},
             "downloads": [dict(NINJA, kind="zip")], "disk": zip_size(ninja_zip), "files": {"ninja.exe": ninja_exe}},
            {"id": "msvc", "name": "Microsoft C++ libraries 14.44 and Windows SDK 10.0.26100", "version": f"{VC}+10.0.26100.7705",
             "license": LICENSE, "consent": True, "source": f"Visual Studio Build Tools {cat['info']['productDisplayVersion']} ({cat['info']['buildVersion']})",
             "vc": VC, "sdk": SDK, "msc": "19.44.35229", "redist": REDIST, "dlls": DLLS,
             "downloads": payloads, "drop": drop, "drop_ext": DROP_EXT, "disk": disk, "file_count": files, "fingerprint": fingerprint},
        ],
    }
    out = pathlib.Path(o.out)
    out.write_text(json.dumps(doc, indent=1) + "\n", encoding="utf-8", newline="\n")
    total = sum(d["size"] for c in doc["components"] for d in c["downloads"])
    print(f"{out}: {len(payloads)} Microsoft files; download {total} bytes; disk {sum(c['disk'] for c in doc['components'])} bytes")


if __name__ == "__main__":
    main()

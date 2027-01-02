#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Assemble the unsigned APK from aapt2's output, classes.dex, the native libraries and the assets, aligned as Android wants it:

* lib/arm64-v8a/*.so stored (not compressed) at 16 KB boundaries, so the system maps them straight from the APK (extractNativeLibs
  false) on devices with 4 KB and 16 KB pages;
* resources.arsc stored at a 4-byte boundary (required from targetSdk 30);
* everything else compressed.

The padding is an Android alignment extra field (0xD935), as zipalign writes it. No zipalign is needed; apksigner keeps the
alignment when it signs (v2/v3 only: the entries are not rewritten).

usage: apkzip.py <aapt2 base.apk> <out.apk> --dex classes.dex --lib <dir of .so> [--assets <dir>] [--check]
"""
import argparse
import os
import struct
import sys
import zipfile

SO_ALIGN = 16384
# Model B (extractNativeLibs="true"): the system unpacks the libraries at install time, so they are compressed like the rest.
COMPRESS_LIBS = False


def alignment(name):
    if name.startswith("lib/") and name.endswith(".so") and not COMPRESS_LIBS:
        return SO_ALIGN
    if name == "resources.arsc":
        return 4
    return 0


def add(z, name, data, fixed_time=(2026, 12, 15, 0, 0, 0)):
    info = zipfile.ZipInfo(name, date_time=fixed_time)
    info.create_system = 0
    info.external_attr = 0
    a = alignment(name)
    if a:
        info.compress_type = zipfile.ZIP_STORED
        offset = z.fp.tell()
        base = offset + 30 + len(name.encode("utf-8"))
        pad = (-(base + 6)) % a
        info.extra = struct.pack("<HHH", 0xD935, 2 + pad, a) + b"\0" * pad
    elif name.endswith(".zip"):  # already compressed (the model B kit)
        info.compress_type = zipfile.ZIP_STORED
    else:
        info.compress_type = zipfile.ZIP_DEFLATED
    z.writestr(info, data, compresslevel=9 if not a else None)


def check(path):
    bad = 0
    with open(path, "rb") as f, zipfile.ZipFile(path) as z:
        for i in z.infolist():
            a = alignment(i.filename)
            if not a:
                continue
            f.seek(i.header_offset)
            h = f.read(30)
            n, e = struct.unpack("<HH", h[26:30])
            data = i.header_offset + 30 + n + e
            ok = i.compress_type == zipfile.ZIP_STORED and data % a == 0
            print(f"{'ok ' if ok else 'BAD'} {i.filename}: offset {data}, alignment {a}, {'stored' if i.compress_type == 0 else 'compressed'}")
            bad += not ok
    return bad


def main():
    p = argparse.ArgumentParser()
    p.add_argument("base", nargs="?")
    p.add_argument("out")
    p.add_argument("--dex")
    p.add_argument("--lib")
    p.add_argument("--assets")
    p.add_argument("--check", action="store_true")
    p.add_argument("--compress-libs", action="store_true")
    a = p.parse_args()
    global COMPRESS_LIBS
    COMPRESS_LIBS = a.compress_libs
    if a.check:
        sys.exit(1 if check(a.out) else 0)
    with zipfile.ZipFile(a.base) as base, zipfile.ZipFile(a.out + ".tmp", "w") as z:
        names = base.namelist()
        # The manifest first, as aapt2 writes it; then the resources.
        for n in sorted(names, key=lambda n: (n != "AndroidManifest.xml", n != "resources.arsc", n)):
            add(z, n, base.read(n))
        with open(a.dex, "rb") as f:
            add(z, "classes.dex", f.read())
        if a.assets:
            for root, _, files in sorted(os.walk(a.assets)):
                for fn in sorted(files):
                    full = os.path.join(root, fn)
                    rel = os.path.relpath(full, a.assets).replace(os.sep, "/")
                    with open(full, "rb") as f:
                        add(z, "assets/" + rel, f.read())
        for fn in sorted(os.listdir(a.lib)):
            if fn.endswith(".so"):
                with open(os.path.join(a.lib, fn), "rb") as f:
                    add(z, "lib/arm64-v8a/" + fn, f.read())
    os.replace(a.out + ".tmp", a.out)
    sys.exit(1 if check(a.out) else 0)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""The binary manifest and resource table of the APK, written here instead of by aapt2.

The aapt2 of the Linux distribution cannot read the resource table of android.jar 35, and the app has only one resource (the
icon, in five densities), so both files are written directly, as ResourceTypes.h describes them:

* AndroidManifest.xml: android/AndroidManifest.xml, with each android: attribute turned into its typed value. The resource id of
  every attribute (and of the framework theme) is read from android.jar itself with javap, never typed by hand.
* resources.arsc: package 0x7f with one type, mipmap, and one entry, ic_launcher (0x7f010000), one value per density.

usage: resources.py <AndroidManifest.xml> <res dir> <android.jar> <out base.apk>
"""
import os
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
import zipfile

ANDROID = "http://schemas.android.com/apk/res/android"
NONE = 0xFFFFFFFF
DENSITIES = {"mdpi": 160, "hdpi": 240, "xhdpi": 320, "xxhdpi": 480, "xxxhdpi": 640}
ICON = 0x7F010000

ENUMS = {
    "screenOrientation": {"unspecified": -1, "landscape": 0, "portrait": 1, "user": 2, "behind": 3, "sensor": 4, "nosensor": 5, "sensorLandscape": 6,
                          "sensorPortrait": 7, "reverseLandscape": 8, "reversePortrait": 9, "fullSensor": 10, "userLandscape": 11},
    "launchMode": {"standard": 0, "singleTop": 1, "singleTask": 2, "singleInstance": 3},
    "installLocation": {"auto": 0, "internalOnly": 1, "preferExternal": 2},
    "appCategory": {"game": 0, "audio": 1, "video": 2, "image": 3, "social": 4, "news": 5, "maps": 6, "productivity": 7},
}
FLAGS = {
    "configChanges": {"mcc": 0x1, "mnc": 0x2, "locale": 0x4, "touchscreen": 0x8, "keyboard": 0x10, "keyboardHidden": 0x20, "navigation": 0x40,
                      "orientation": 0x80, "screenLayout": 0x100, "uiMode": 0x200, "screenSize": 0x400, "smallestScreenSize": 0x800, "density": 0x1000,
                      "layoutDirection": 0x2000, "fontScale": 0x40000000},
    "foregroundServiceType": {"dataSync": 0x1},
}
INTS = {"versionCode", "minSdkVersion", "targetSdkVersion", "version"}


def framework_ids(jar, classes):
    """{(class, name): id} from android.R$attr / android.R$style in android.jar."""
    ids = {}
    for cls in classes:
        out = subprocess.run(["java", "-m", "jdk.jdeps/com.sun.tools.javap.Main", "-constants", "-classpath", jar, "android.R$" + cls],
                             check=True, capture_output=True, text=True).stdout
        for name, value in re.findall(r"public static final int (\w+) = (-?\d+);", out):
            ids[(cls, name)] = int(value) & 0xFFFFFFFF
    return ids


def chunk(kind, header, body):
    return struct.pack("<HHI", kind, 8 + len(header), 8 + len(header) + len(body)) + header + body


def string_pool(strings):
    data, offsets = b"", []
    for s in strings:
        offsets.append(len(data))
        u = s.encode("utf-16-le")
        data += struct.pack("<H", len(u) // 2) + u + b"\0\0"
    data += b"\0" * (-len(data) % 4)
    return chunk(0x0001, struct.pack("<IIIII", len(strings), 0, 0, 28 + 4 * len(strings), 0), struct.pack("<%dI" % len(offsets), *offsets) + data)


def manifest(path, ids):
    tree = ET.parse(path).getroot()
    package = tree.get("package")
    used = set()

    def walk(e):
        for k in e.attrib:
            if k.startswith("{%s}" % ANDROID):
                used.add(k.split("}")[1])
        for c in e:
            walk(c)
    walk(tree)
    missing = [n for n in used if ("attr", n) not in ids]
    if missing:
        sys.exit("resources.py: unknown android attributes: %s" % missing)
    # The first strings are the attributes with a resource id, in the order of the resource map.
    strings = sorted(used, key=lambda n: ids[("attr", n)])
    resmap = [ids[("attr", n)] for n in strings]
    index = {("a", n): i for i, n in enumerate(strings)}

    def text(s):
        if s not in index:
            index[s] = len(strings)
            strings.append(s)
        return index[s]

    def typed(name, v):
        """(type, data, raw string or None)"""
        if v in ("true", "false"):
            return 0x12, NONE if v == "true" else 0, None
        if v.startswith("@mipmap/"):
            if v != "@mipmap/ic_launcher":
                sys.exit("resources.py: only @mipmap/ic_launcher exists, not " + v)
            return 0x01, ICON, None
        if v.startswith("@android:style/"):
            return 0x01, ids[("style", v[len("@android:style/"):].replace(".", "_"))], None
        if name in ENUMS:
            return 0x10, ENUMS[name][v] & 0xFFFFFFFF, None
        if name in FLAGS:
            f = 0
            for part in v.split("|"):
                f |= FLAGS[name][part]
            return 0x11, f, None
        if name in INTS:
            return (0x11 if v.startswith("0x") else 0x10), int(v, 0), None
        if name == "name" and v.startswith("."):
            v = package + v
        return 0x03, text(v), v

    out = []
    node = struct.pack("<II", 1, NONE)

    def element(e):
        rows = []
        for k, v in e.attrib.items():
            if k.startswith("{%s}" % ANDROID):
                n = k.split("}")[1]
                kind, data, raw = typed(n, v)
                rows.append((ids[("attr", n)], struct.pack("<IIIHBBI", text(ANDROID), index[("a", n)], text(raw) if raw is not None else NONE, 8, 0, kind, data)))
            else:
                rows.append((NONE, struct.pack("<IIIHBBI", NONE, text(k), text(v), 8, 0, 0x03, text(v))))
        rows.sort(key=lambda r: r[0])
        out.append(chunk(0x0102, node, struct.pack("<IIHHHHHH", NONE, text(e.tag), 20, 20, len(rows), 0, 0, 0) + b"".join(r[1] for r in rows)))
        for c in e:
            element(c)
        out.append(chunk(0x0103, node, struct.pack("<II", NONE, text(e.tag))))

    ns = struct.pack("<II", text("android"), text(ANDROID))
    element(tree)
    body = string_pool(strings) + chunk(0x0180, b"", struct.pack("<%dI" % len(resmap), *resmap)) + chunk(0x0100, node, ns) + b"".join(out) + chunk(0x0101, node, ns)
    return chunk(0x0003, b"", body), package


def config(density):
    """ResTable_config, 64 bytes: only the density and the platform version (4, as aapt adds to density qualifiers)."""
    c = bytearray(64)
    struct.pack_into("<I", c, 0, 64)
    struct.pack_into("<H", c, 14, density)   # screenType: orientation, touchscreen, density
    struct.pack_into("<H", c, 24, 4)         # version: sdkVersion
    return bytes(c)


def table(package, files):
    """files: [(density, path in the APK)]"""
    values = string_pool([p for _, p in files])
    name = package.encode("utf-16-le")[:254].ljust(256, b"\0")
    types, keys = string_pool(["mipmap"]), string_pool(["ic_launcher"])
    spec = chunk(0x0202, struct.pack("<BBHI", 1, 0, 0, 1), struct.pack("<I", 0x0100))  # the entry varies by density
    body = spec
    for i, (density, _) in enumerate(files):
        entry = struct.pack("<HHI", 8, 0, 0) + struct.pack("<HBBI", 8, 0, 0x03, i)
        header = struct.pack("<BBHII", 1, 0, 0, 1, 8 + 12 + 64 + 4) + config(density)
        body += chunk(0x0201, header, struct.pack("<I", 0) + entry)
    header_size = 288
    pkg_header = struct.pack("<I", 0x7F) + name + struct.pack("<IIIII", header_size, 1, header_size + len(types), 1, 0)
    pkg = chunk(0x0200, pkg_header, types + keys + body)
    return chunk(0x0002, struct.pack("<I", 1), values + pkg)


def main():
    src, res, jar, out = sys.argv[1:5]
    ids = framework_ids(jar, ["attr", "style"])
    axml, package = manifest(src, ids)
    files = []
    for d, density in DENSITIES.items():
        png = os.path.join(res, "mipmap-" + d, "ic_launcher.png")
        if os.path.isfile(png):
            files.append((density, "res/mipmap-%s-v4/ic_launcher.png" % d, png))
    with zipfile.ZipFile(out, "w") as z:
        z.writestr("AndroidManifest.xml", axml)
        z.writestr("resources.arsc", table(package, [(d, p) for d, p, _ in files]))
        for _, p, png in files:
            with open(png, "rb") as f:
                z.writestr(p, f.read())
    print("[apk] manifest %d bytes, resources.arsc with %d icons" % (len(axml), len(files)))


if __name__ == "__main__":
    main()

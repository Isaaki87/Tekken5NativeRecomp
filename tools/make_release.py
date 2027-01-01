#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Puts a release together: make_release.py --version <x.y.z> --out <dir> [options]

Maintainer tool. Writes into <out>:
  Tekken5NativeRecomp-v<version>-Windows-x64.zip   the package: launcher, tools, build kit, licences. No game content.
                                                 recomplauncher.json at its top, next to Tekken5Launcher.exe.
  release.json, release.json.sig             signed description of the package (what the launcher's updater reads)
  Tekken5NativeRecomp-build-tools-llvm-<ver>.zip   with --llvm-zip: the minimal LLVM the launcher downloads when the
                                                 PC has none (tools/make_toolchain.py), checked against data/toolchain.json
  SHA256SUMS.txt
Inside the package, app/<version>/files.json(.sig) lists every file with its SHA-256 and is signed too.

Options:
  --channel stable|preview       (stable)
  --launcher <exe>               Tekken5Launcher.exe built by tools/build_launcher.py for this version
  --tools <dir>                  folder with t5disc.exe, eerecomp.exe and vurecomp.exe
  --irongs <dir>                 the host build folder whose irongs/src holds the four IronGS libraries
  --key <file>                   private signing key (t5sign keygen); --signer <t5sign.exe>
  --notes <file>                 release.json notes: blocks "[en]" ... "[it]"
  --min-from <version>           oldest installed version that may update to this one (0.0.0)
  --kit-extra <file>             a file to add to the kit as <path>=<source> (tests)
  --llvm-zip <zip>               the LLVM release asset data/toolchain.json names, to publish with this release
  --game <dir>                   model A: tekken5.exe already built (by the maintainer, from the maintainer's disc) and the
                                 Visual C++ runtime DLLs it was built with. The package then carries the game and no kit,
                                 no translators and no build tools: the player's PC only checks the disc. release.json
                                 says "prebuilt": true. Publishing such a package needs the rights to distribute it.
  --game-extra <path>=<source>   model A: one more file (or folder) beside tekken5.exe, as app/<version>/<path> (v0.1.0: Microsoft's
                                 dxcompiler.dll for Direct3D 12, and shaders/ with the renderer's own compiled shaders)
  --irongs-src <dir>             the IronGS sources whose LICENSE and NOTICE go in (external/IronGS)

The kit is what the player's PC needs to build tekken5.exe from the player's disc: the project's sources as Git
has them, the pinned third-party sources, IronGS Core 0.1.0 already built (its repository is private) and the derived
data (VU1 recipe and hashes of the code eerecomp and vurecomp must produce). Every file is checked against a list of
what may be distributed, and no file may contain 32 bytes of the extracted game (--against <extracted image dir>)."""
import argparse
import datetime
import hashlib
import json
import pathlib
import struct
import subprocess
import sys
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
FIXED_TIME = (2026, 1, 1, 0, 0, 0)  # in the past: a future time makes CMake configure again and again
LANGS = ("en", "es", "fr", "de", "it")
# Never in a package, whatever the lists below say.
FORBIDDEN_SUFFIXES = (".iso", ".bin", ".img", ".elf", ".irx", ".ps2", ".chd", ".cso", ".state", ".gifcap", ".pem", ".key")
FORBIDDEN_NAMES = ("SYSTEM.CNF",)
# Microsoft's Visual C++ runtime that tekken5.exe imports (redistributable files of the Visual C++ build tools).
RUNTIME_DLLS = ("msvcp140.dll", "msvcp140_atomic_wait.dll", "vcruntime140.dll", "vcruntime140_1.dll")


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def git_files(repo, *paths):
    out = subprocess.run(["git", "-C", str(repo), "ls-files", "-z", "--", *paths], check=True, capture_output=True).stdout
    return [p for p in out.decode("utf-8").split("\0") if p]


def is_renderer_shader(rel, data):
    """app/<v>/shaders/<api>/: only what IronGS writes in its Direct3D shader cache, told by its content and not by its name.
    A list of variants is a 24-byte header and `count` keys of 33 words; a shader is a 24-byte header with the FNV-1a of the
    rest, and a DXBC container."""
    parts = rel.split("/")
    if len(parts) == 4 and parts[0] == "app" and parts[2:] == ["shaders", "variants.bin"] and len(data) >= 24:  # Vulkan's list: no bytecode
        words, count = struct.unpack_from("<II", data, 16)
        return data[:8] == b"GT4VARS1" and words == 33 and len(data) == 24 + count * 132
    if len(parts) != 5 or parts[0] != "app" or parts[2] != "shaders" or parts[3] not in ("dx11", "dx12") or len(data) < 28:
        return False
    if parts[4] == "variants.bin":
        words, count = struct.unpack_from("<II", data, 16)
        return data[:8] == {"dx11": b"IG11VAR1", "dx12": b"IG12VAR1"}[parts[3]] and words == 33 and len(data) == 24 + count * 132
    magic, suffix = {"dx11": (b"IGDXBC01", ".dxbc"), "dx12": (b"IGDXIL01", ".dxil")}[parts[3]]
    key, content = struct.unpack_from("<QQ", data, 8)
    h = 1469598103934665603
    for c in data[24:]:
        h = ((h ^ c) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return parts[4] == f"{key:016x}{suffix}" and data[:8] == magic and data[24:28] == b"DXBC" and h == content


def check_allowed(rel, data=b""):
    low = rel.lower()
    name = rel.rsplit("/", 1)[-1]
    if "/shaders/" in low:
        if not is_renderer_shader(rel, data):
            sys.exit(f"refused: {rel} is not a compiled shader of IronGS")
        return
    if low.endswith(FORBIDDEN_SUFFIXES) or name in FORBIDDEN_NAMES or name.upper().startswith(("SCES_", "SLUS_", "SLPS_")):
        sys.exit(f"refused: {rel} is of a kind that is never distributed")
    for part in low.split("/")[:-1]:
        if part in ("private", "generated", "iso", "build", "cache", "user", "work"):
            sys.exit(f"refused: {rel} is under {part}/")


def tree_list(folder):
    lines = []
    for p in sorted(folder.rglob("*")):
        if p.is_file():
            lines.append((p.relative_to(folder).as_posix(), sha256(p.read_bytes())))
    lines.sort(key=lambda x: x[0])
    return "".join(f"{h}  {r}\n" for r, h in lines)


def periodic(c):
    """True for a piece that repeats itself every 16 bytes or less (00 01 02 .. 0f 00 01 .., a shuffle table every
    compiler emits): such pieces are not the game's, wherever they also appear."""
    return any(c[p:] == c[:-p] for p in range(1, 17))


def progression(c):
    """True for a piece that counts: 0 1 2 3 .., as bytes or as 16, 32 or 64-bit numbers, after a run of zeros or not
    (identity and index tables that compilers, Microsoft's runtime and the game all have). Not the game's either."""
    for skip in range(0, 17):
        if skip and c[skip - 1] != 0:
            break
        rest = c[skip:]
        for w in (1, 2, 4, 8):
            n = len(rest) // w
            if n < 4 or skip % w:
                continue
            v = [int.from_bytes(rest[i * w:(i + 1) * w], "little") for i in range(n)]
            if len({(v[i + 1] - v[i]) % (1 << (8 * w)) for i in range(n - 1)}) == 1:
                return True
    return False


def abi_names(c):
    """True for a piece of the type names of the C++ ABI (N10__cxxabiv117__class_type_infoE and its neighbours), which GCC and
    Clang put in every program with type information: the game's modules and Microsoft's dxcompiler.dll both have them."""
    names = b"\0".join(b"N10__cxxabiv1%d__%sE" % (len(n) + 2, n) for n in (b"class_type_info", b"si_class_type_info", b"vmi_class_type_info"))
    return all(x == b"" or x in names for x in c.split(b"\0"))


def game_pieces(folder):
    chunks = set()
    for p in pathlib.Path(folder).rglob("*"):
        if p.is_file():
            b = p.read_bytes()
            chunks.update(c for i in range(0, len(b) - 31, 16) if len(set(c := b[i:i + 32])) > 12 and not periodic(c) and not progression(c) and not abi_names(c))
    return chunks


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--version", required=True)
    a.add_argument("--out", required=True)
    a.add_argument("--channel", default="stable")
    a.add_argument("--launcher", required=True)
    a.add_argument("--tools", required=True)
    a.add_argument("--irongs", help="needed without --game")
    a.add_argument("--generated", help="needed without --game: "
                   "folder with ee/ and vu1/ as eerecomp and vurecomp write them")
    a.add_argument("--key", required=True)
    a.add_argument("--signer", required=True)
    a.add_argument("--notes", required=True)
    a.add_argument("--min-from", default="0.0.0")
    a.add_argument("--against", help="extracted game files: no 32 bytes of them may be in the package")
    a.add_argument("--kit-extra", action="append", default=[])
    a.add_argument("--llvm-zip")
    a.add_argument("--game", help="model A: folder with the built tekken5.exe and its runtime DLLs")
    a.add_argument("--game-extra", action="append", default=[])
    a.add_argument("--irongs-src")
    o = a.parse_args()
    o.signer = str(pathlib.Path(o.signer).resolve())
    v = o.version
    app = f"app/{v}/"
    files = {}  # path in zip -> bytes

    def add(rel, data):
        check_allowed(rel, data)
        if rel in files:
            sys.exit(f"twice: {rel}")
        files[rel] = data

    launcher = pathlib.Path(o.launcher).read_bytes()
    add("Tekken5Launcher.exe", launcher)
    add(app + "Tekken5Launcher.exe", launcher)
    prebuilt = bool(o.game)
    if not prebuilt and not (o.irongs and o.generated):
        sys.exit("--irongs and --generated are needed to put the build kit in the package (or --game for a built one)")
    for t in ("t5disc.exe",) if prebuilt else ("t5disc.exe", "eerecomp.exe", "vurecomp.exe"):
        add(app + "tools/" + t, (pathlib.Path(o.tools) / t).read_bytes())
    if prebuilt:
        game = pathlib.Path(o.game)
        add(app + "tekken5.exe", (game / "tekken5.exe").read_bytes())
        for dll in RUNTIME_DLLS:
            add(app + dll, (game / dll).read_bytes())
        for extra in o.game_extra:
            rel, src = extra.split("=", 1)
            src = pathlib.Path(src)
            for f in sorted(x for x in src.rglob("*") if x.is_file()) if src.is_dir() else [src]:
                add(app + (rel + "/" + f.relative_to(src).as_posix() if src.is_dir() else rel), f.read_bytes())
        if o.llvm_zip:
            sys.exit("--llvm-zip: a package with the game built needs no build tools")
    elif o.game_extra:
        sys.exit("--game-extra is for a package with the game built (--game)")

    ig = pathlib.Path(o.irongs_src) if o.irongs_src else ROOT / "external" / "IronGS"
    if not prebuilt:
        # Project sources as Git has them (committed), only what the build of tekken5 needs.
        for rel in git_files(ROOT, "host", "src", "data/vu1_recipe.txt", "data/mode_entries.txt", "data/toolchain.json", "LICENSE", "NOTICE"):
            add(app + "kit/" + rel, (ROOT / rel).read_bytes())
        gen = pathlib.Path(o.generated)
        add(app + "kit/data/generated.sha256", tree_list(gen).encode())
        # Pinned third-party sources, exactly the checkouts tools/fetch_deps.py verified.
        for dep, skip in (("ps2-web-recomp", ("docs/", "web/")), ("SDL3", ("test/", "examples/", "Xcode/", "VisualC", "android-project", ".github/"))):
            repo = ROOT / "external" / dep
            status = subprocess.run(["git", "-C", str(repo), "status", "--porcelain"], check=True, capture_output=True, text=True).stdout
            if status.strip():
                sys.exit(f"external/{dep} has local changes: {status[:200]}")
            for rel in git_files(repo):
                if rel.startswith(skip):
                    continue
                add(app + f"kit/external/{dep}/" + rel, (repo / rel).read_bytes())
        # IronGS Core 0.1.0, built: public headers, the four libraries, its licence and notice.
        ig = ROOT / "external" / "IronGS"
        for h in sorted((ig / "include" / "coregs").glob("*.h")):
            add(app + "kit/sdk/irongs/include/coregs/" + h.name, h.read_bytes())
        built = pathlib.Path(o.irongs) / "irongs" / "src"
        for lib in ("coregs.lib", "coregs_gpu.lib", "coregs_core.lib", "shaders/coregs_shaders.lib"):
            add(app + "kit/sdk/irongs/lib/" + lib.split("/")[-1], (built / lib).read_bytes())
        for t in ("LICENSE", "NOTICE"):
            add(app + "kit/sdk/irongs/" + t, (ig / t).read_bytes())
        commit = subprocess.run(["git", "-C", str(ig), "rev-parse", "HEAD"], check=True, capture_output=True, text=True).stdout.strip()
        add(app + "kit/sdk/irongs/VERSION.txt", f"IronGS Core 0.1.0, commit {commit}, Release, clang {get_clang()}\n".encode())
        for extra in o.kit_extra:
            rel, src = extra.split("=", 1)
            files.pop(app + "kit/" + rel, None)
            add(app + "kit/" + rel, pathlib.Path(src).read_bytes())

        # The pinned build tools; the launcher of this version refuses to generate without them.
        tc = json.loads(files.get(app + "kit/data/toolchain.json", b"null") or b"null")
        if not tc or tc.get("format") != 1:
            sys.exit("data/toolchain.json (committed) is needed: tools/toolchain_manifest.py writes it")
        llvm = next(c for c in tc["components"] if c["id"] == "llvm")["downloads"][0]

    # Documents and licences.
    readmes = ("README.md", "README.es.md", "README.fr.md", "README.de.md", "README.it.md", "INSTALL.txt")
    for doc in (*readmes, "CHANGELOG.md", "LICENSE", "NOTICE"):
        add(app + doc, (ROOT / doc).read_bytes())
    for doc in (*readmes, "LICENSE", "NOTICE"):
        add(doc, (ROOT / doc).read_bytes())
    # RecompLauncher reads it from the top of the zip: every release carries the repository's copy.
    rl = (ROOT / "recomplauncher.json").read_bytes()
    if json.loads(rl).get("format") != 1:
        sys.exit("recomplauncher.json: format 1 expected")
    add("recomplauncher.json", rl)
    for p in sorted((ROOT / "licenses").glob("*.txt")):
        add(app + "licenses/" + p.name, p.read_bytes())
    add(app + "licenses/IronGS-LICENSE.txt", (ig / "LICENSE").read_bytes())
    add(app + "licenses/IronGS-NOTICE.txt", (ig / "NOTICE").read_bytes())
    add(app + "licenses/Tekken5NativeRecomp-LICENSE.txt", (ROOT / "LICENSE").read_bytes())

    if o.against:
        chunks = game_pieces(o.against)
        found = [(rel, i) for rel, b in files.items() for i in range(0, len(b) - 31, 4) if b[i:i + 32] in chunks]
        print(f"{len(chunks)} pieces of the game looked for in {len(files)} files: {len(found)} found")
        if found:
            sys.exit(f"refused: game data in {found[:10]}")

    # files.json, signed.
    listing = {"product": "Tekken5NativeRecomp", "version": v, "channel": o.channel,
               "files": [{"path": p, "size": len(b), "sha256": sha256(b)} for p, b in sorted(files.items())]}
    fj = (json.dumps(listing, indent=1, sort_keys=True) + "\n").encode()
    out = pathlib.Path(o.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "files.json").write_bytes(fj)
    subprocess.run([o.signer, "sign", o.key, str(out / "files.json")], check=True)
    files[app + "files.json"] = fj
    files[app + "files.json.sig"] = (out / "files.json.sig").read_bytes()

    name = f"Tekken5NativeRecomp-v{v}-Windows-x64.zip"  # system and processor in the name, as launchers pick by them
    zpath = out / name
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for rel in sorted(files):
            info = zipfile.ZipInfo(rel, FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, files[rel])
    pkg = zpath.read_bytes()

    notes, cur = {}, None
    for line in pathlib.Path(o.notes).read_text(encoding="utf-8").splitlines():
        if line.strip() in tuple(f"[{l}]" for l in LANGS):
            cur = line.strip()[1:-1]
            notes[cur] = []
        elif cur:
            notes[cur].append(line)
    notes = {k: "\n".join(x).strip() + "\n" for k, x in notes.items()}
    if set(notes) != set(LANGS):
        sys.exit("notes: one block per language is needed: " + ", ".join(LANGS))
    release = {"product": "Tekken5NativeRecomp", "version": v, "channel": o.channel, "published": datetime.date.today().isoformat(), "prebuilt": prebuilt,
               "min_upgrade_from": o.min_from, "notes": notes, "files_sha256": sha256(fj),
               "package": {"name": name, "size": len(pkg), "sha256": sha256(pkg)}}
    (out / "release.json").write_bytes((json.dumps(release, indent=1, sort_keys=True, ensure_ascii=False) + "\n").encode())
    subprocess.run([o.signer, "sign", o.key, str(out / "release.json")], check=True)
    (out / "files.json").unlink()
    (out / "files.json.sig").unlink()
    names = [name, "release.json", "release.json.sig"]
    if o.llvm_zip:
        lz = pathlib.Path(o.llvm_zip).read_bytes()
        if lz and (pathlib.Path(o.llvm_zip).name != llvm["name"] or len(lz) != llvm["size"] or sha256(lz) != llvm["sha256"]):
            sys.exit(f"{o.llvm_zip} is not the LLVM zip data/toolchain.json pins ({llvm['name']}, {llvm['sha256']})")
        (out / llvm["name"]).write_bytes(lz)
        names.append(llvm["name"])
    sums = "".join(f"{sha256((out / n).read_bytes())}  {n}\n" for n in names)
    (out / "SHA256SUMS.txt").write_text(sums, encoding="ascii", newline="\n")
    print(sums, end="")
    print(f"{len(files)} files, package {len(pkg) / 1e6:.1f} MB")


def get_clang():
    try:
        o = subprocess.run([r"C:\Program Files\LLVM\bin\clang++.exe", "--version"], capture_output=True, text=True).stdout
        return o.split("clang version ")[1].split()[0]
    except (OSError, IndexError):
        return "?"


if __name__ == "__main__":
    main()

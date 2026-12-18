#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Certification of the updater between two test versions: run_update_tests.py <install> <r1> <r2> <work>

<install>: a folder where release r1 is installed and its game ready: generated (--generate), or, for a package
           that carries the game built (model A), the disc checked (--prepare).
<r1>, <r2>: folders made by tools/make_release.py for two test versions signed with the test key, r2 newer.
<work>: scratch folder (mock server config, crafted releases, results.json).
The launcher is driven from its command line; a stand-in for GitHub (mock_github.py) serves the releases.
Every scenario checks the version in use, the folders left behind and that user/ is untouched."""
import hashlib
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
PORT = 8765
inst, r1, r2, work = (pathlib.Path(a).resolve() for a in sys.argv[1:5])
work.mkdir(parents=True, exist_ok=True)
cfg = work / "mock.json"
results = []
SIGNER = pathlib.Path(os.environ["T5SIGN"])
TEST_KEY = pathlib.Path(os.environ["T5_TEST_KEY"])


def sha(p):
    return hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()


def tag(r):
    return "v" + json.loads((r / "release.json").read_text(encoding="utf-8"))["version"]


def serve(**c):
    c.setdefault("releases", [{"tag": tag(r1), "dir": str(r1), "prerelease": True}])
    cfg.write_text(json.dumps(c), encoding="utf-8")


def launcher(*args, env=None):
    e = dict(os.environ, **(env or {}))
    p = subprocess.run([str(inst / "Tekken5Launcher.exe"), "--root", str(inst), *args], capture_output=True, text=True, env=e, timeout=3600)
    return p.returncode, p.stdout + p.stderr


def state():
    s = {}
    for l in (inst / "state.ini").read_text(encoding="utf-8").splitlines():
        if "=" in l:
            k, v = l.split("=", 1)
            s[k.strip()] = v.strip()
    return s


def user_snapshot():
    return {p.relative_to(inst / "user").as_posix(): sha(p) for p in sorted((inst / "user").rglob("*"))
            if p.is_file() and "registros" not in p.parts and p.name != "launcher.ini"}


def leftovers():
    app = inst / "app"
    out = sorted(d.name for d in app.iterdir() if d.name.endswith((".staging", ".old")))
    if (inst / "downloads").exists():
        out += sorted(p.name for p in (inst / "downloads").glob("*"))
    return out


def ready(out):
    """--status says the game of the version in use is ready: generated here, or built in its package and intact."""
    return "game generated" in out or ("game prebuilt" in out and "prebuilt damaged" not in out)


def prebuilt(r):
    return bool(json.loads((r / "release.json").read_text(encoding="utf-8")).get("prebuilt"))


def record(name, ok, detail):
    results.append({"scenario": name, "ok": bool(ok), "detail": detail})
    print(("PASS " if ok else "FAIL ") + name + ": " + detail, flush=True)


def craft(name, mutate):
    """A copy of r2 changed by mutate(folder); release.json re-signed with the test key (as a compromised mirror
    without the key could not, except when the test says otherwise)."""
    d = work / name
    shutil.rmtree(d, ignore_errors=True)
    shutil.copytree(r2, d)
    mutate(d)
    return d


def resign_package(d):
    m = json.loads((d / "release.json").read_text(encoding="utf-8"))
    z = d / m["package"]["name"]
    m["package"]["sha256"], m["package"]["size"] = sha(z), z.stat().st_size
    (d / "release.json").write_text(json.dumps(m, indent=1, sort_keys=True, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    subprocess.run([str(SIGNER), "sign", str(TEST_KEY), str(d / "release.json")], check=True)


def main():
    v1, v2 = tag(r1)[1:], tag(r2)[1:]
    server = None
    launcher("--language", "en", "--status")  # messages in English for the checks below; saved before the snapshot
    # The player's things that an update must never touch: the memory card (T5_TEST_CARD, a real one if given),
    # the game settings with the disc path, and a folder of the player's own.
    card = inst / "user" / "memcard1.ps2"
    if os.environ.get("T5_TEST_CARD"):
        shutil.copyfile(os.environ["T5_TEST_CARD"], card)
    elif not card.exists():
        card.write_bytes(hashlib.sha256(b"card").digest() * (8 * 1024 * 1024 // 32))
    (inst / "user" / "capturas").mkdir(exist_ok=True)
    (inst / "user" / "capturas" / "nota.txt").write_text("player file\n", encoding="utf-8")
    user0 = user_snapshot()
    record("user_files_present", "memcard1.ps2" in user0 and "tekken5.ini" in user0, ", ".join(sorted(user0)))
    game0 = sha(inst / "app" / v1 / "tekken5.exe")
    try:
        # 1. No GitHub at all.
        code, out = launcher("--check")
        record("offline", code == 2 and state()["current"] == v1, f"exit {code}; {out.strip().splitlines()[-1]}")
        code, out = launcher("--status")
        record("offline_status_game_ready", code == 0 and ready(out), out.strip().splitlines()[-1])

        serve()
        server = subprocess.Popen([sys.executable, "-I", str(HERE / "mock_github.py"), str(PORT), str(cfg)])
        time.sleep(1.5)
        # 2. Only the installed version is published.
        code, out = launcher("--check")
        record("up_to_date", code == 0 and "up to date" in out, out.strip().splitlines()[-1])

        rel2 = {"tag": tag(r2), "dir": str(r2), "prerelease": True}
        # 3. Signature of release.json made with another key.
        def badsig(d):
            other = work / "other-key"
            if not (other / "priv.txt").exists():
                other.mkdir(exist_ok=True)
                subprocess.run([str(SIGNER), "keygen", str(other / "priv.txt"), str(other / "pub.txt")], check=True)
            subprocess.run([str(SIGNER), "sign", str(other / "priv.txt"), str(d / "release.json")], check=True)
        d = craft("r2_badsig", badsig)
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, dict(rel2, dir=str(d))])
        code, out = launcher("--check")
        record("bad_signature_ignored", code == 0 and "up to date" in out and state()["current"] == v1, out.strip().splitlines()[-1])

        # 4. Stable channel does not see a preview release.
        launcher_ini = inst / "user" / "launcher.ini"
        ini_before = launcher_ini.read_text(encoding="utf-8") if launcher_ini.exists() else ""
        launcher_ini.write_text(ini_before + "\nchannel = stable\n", encoding="utf-8")
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, rel2])
        code, out = launcher("--check")
        record("stable_channel_skips_preview", code == 0 and "up to date" in out, out.strip().splitlines()[-1])
        launcher_ini.write_text(ini_before + "\nchannel = preview\n", encoding="utf-8")
        code, out = launcher("--check")
        record("preview_channel_sees_preview", code == 10 and v2 in out, out.strip().splitlines()[-1])

        # 5. Package corrupted in transit (served with a byte changed): refused twice, nothing installed.
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, rel2], corrupt=True)
        code, out = launcher("--update")
        record("corrupt_package_refused", code == 3 and state()["current"] == v1 and not leftovers(), f"exit {code}; left {leftovers()}; {out.strip().splitlines()[-1][:200]}")

        # 6. A package with a file files.json does not list (release.json re-signed, files.json untouched).
        def extra(d):
            z = d / json.loads((d / "release.json").read_text(encoding="utf-8"))["package"]["name"]
            with zipfile.ZipFile(z, "a") as f:
                f.writestr(f"app/{v2}/tools/extra.exe", b"MZ not listed")
            resign_package(d)
        d = craft("r2_extra", extra)
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, dict(rel2, dir=str(d))])
        code, out = launcher("--update")
        record("unlisted_file_refused", code == 3 and "unexpected" in out and state()["current"] == v1 and not (inst / "app" / v2).exists(),
               f"exit {code}; {out.strip().splitlines()[-1][:200]}")
        shutil.rmtree(inst / "downloads", ignore_errors=True)

        # 7. Install failures at three points: the version in use stays, nothing is left.
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, rel2])
        for point in ("extract", "generation", "switch"):
            code, out = launcher("--update", env={"T5_TEST_FAIL": point})
            ok = code == 3 and state()["current"] == v1 and not (inst / "app" / v2).exists() and not [x for x in leftovers() if x.endswith((".staging", ".old"))]
            record(f"install_failure_{point}_recovered", ok, f"exit {code}; current {state()['current']}; left {leftovers()}")
            code, out2 = launcher("--status")
            record(f"after_failure_{point}_game_ready", ready(out2) and sha(inst / "app" / v1 / "tekken5.exe") == game0, out2.strip().splitlines()[-1])

        # 8. Download cut after 3 MB, then the real update: resumes with Range and installs.
        shutil.rmtree(inst / "downloads", ignore_errors=True)
        (pathlib.Path(str(cfg) + ".log")).unlink(missing_ok=True)
        serve(releases=[{"tag": tag(r1), "dir": str(r1)}, rel2], cut_once=3_000_000)
        t0 = time.time()
        code, out = launcher("--update")
        took = time.time() - t0
        log = pathlib.Path(str(cfg) + ".log").read_text(encoding="utf-8")
        resumed = "range=bytes=3000000-" in log or "range=bytes=" in log
        st = state()
        root_ok = sha(inst / "Tekken5Launcher.exe") == sha(inst / "app" / v2 / "Tekken5Launcher.exe")
        gen = (inst / "app" / v2 / "generated.ini").read_text(encoding="utf-8") if (inst / "app" / v2 / "generated.ini").exists() else ""
        record("interrupted_download_resumed", resumed and "interrupted" in out, "Range request seen" if resumed else "no Range request")
        built = prebuilt(r2) and (inst / "app" / v2 / "tekken5.exe").exists()
        record("update_installed", code == 0 and st["current"] == v2 and st["previous"] == v1 and root_ok and (f"version = {v2}" in gen or built),
               f"exit {code} in {took:.0f} s; state {st}; root launcher swapped {root_ok}")
        record("user_files_kept", user_snapshot() == user0, f"{len(user0)} files compared")
        # Same kit and tools in both versions (only the launcher differs): the game is carried over, not compiled again.
        if os.environ.get("T5_EXPECT_REUSE") == "1":
            game2 = sha(inst / "app" / v2 / "tekken5.exe") if (inst / "app" / v2 / "tekken5.exe").exists() else ""
            record("game_reused_without_compiling", f"reused_from = {v1}" in gen and game2 == game0, f"{took:.0f} s; tekken5.exe {game2[:16]}")
        if prebuilt(r2):
            # Model A: the game came in the package; nothing was built, no build tools were prepared.
            made = [n for n in ("toolchain", "cache") if (inst / n).exists()] + [n for n in ("build", "gen", "src") if (inst / "work" / n).exists()]
            record("game_built_in_package_nothing_compiled", built and not made and not gen, f"{took:.0f} s; made {made}")
        code, out = launcher("--status")
        record("new_version_status", code == 0 and f"current {v2}" in out and ready(out), out.strip().splitlines()[-1])

        # 9. Back to the previous version, and the automatic check leaves the version gone back from alone.
        code, out = launcher("--rollback")
        st = state()
        ini = launcher_ini.read_text(encoding="utf-8")
        record("rollback", code == 0 and st["current"] == v1 and st["previous"] == v2 and f"skip_version = {v2}" in ini, f"state {st}")
        code, out = launcher("--status")
        record("rollback_game_ready", ready(out) and sha(inst / "app" / v1 / "tekken5.exe") == game0, out.strip().splitlines()[-1])
        record("user_files_kept_after_rollback", user_snapshot() == user0, f"{len(user0)} files compared")
        code, out = launcher("--rollback")
        record("roll_forward", state()["current"] == v2, f"state {state()}")
    finally:
        if server:
            server.terminate()
        (work / "results.json").write_text(json.dumps(results, indent=1), encoding="utf-8")
    print(f"{sum(r['ok'] for r in results)}/{len(results)} passed")
    return 0 if all(r["ok"] for r in results) else 1


sys.exit(main())

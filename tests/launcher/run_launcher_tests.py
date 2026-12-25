#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""run_launcher_tests.py <launcher build folder> <work>: LauncherTests.cs with the launcher's own sources.

<launcher build folder>: where tools/build_launcher.py left BuildInfo.cs and menu.tsv."""
import os
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import build_launcher  # noqa: E402

built, work = (pathlib.Path(a).resolve() for a in sys.argv[1:3])
work.mkdir(parents=True, exist_ok=True)
sources = [s for s in sorted((ROOT / "launcher").rglob("*.cs"))] + [built / "BuildInfo.cs", pathlib.Path(__file__).with_name("LauncherTests.cs")]
build_launcher.csc(work / "LauncherTests.exe", sources, "exe", ["-main:T5Launcher.LauncherTests", f"-resource:{ROOT / 'launcher' / 't5.ico'},t5.ico", f"-resource:{built / 'menu.tsv'},menu.tsv"])
sys.exit(subprocess.run([str(work / "LauncherTests.exe"), str(work / "w")], env=dict(os.environ, T5_UI=str(ROOT / "launcher" / "UI.cs"))).returncode)

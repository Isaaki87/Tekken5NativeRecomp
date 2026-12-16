# SPDX-License-Identifier: Apache-2.0
# Kills a process that stores memory cards at random moments: after each, the card must be the last one reported as
# stored or the one after it, whole. kill_test.py <play_test> <folder> [rounds]
import collections
import pathlib
import random
import shutil
import subprocess
import sys
import time

exe, folder, rounds = sys.argv[1], pathlib.Path(sys.argv[2]), int(sys.argv[3]) if len(sys.argv) > 3 else 40
shutil.rmtree(folder, ignore_errors=True)
folder.mkdir(parents=True)
card, found, bad = folder / "card.ps2", collections.Counter(), 0
random.seed(5)
for i in range(rounds):
    for f in folder.iterdir():
        f.unlink()
    p = subprocess.Popen([exe, "--write", str(card)], stdout=subprocess.PIPE, text=True)
    stored = int(p.stdout.readline())  # at least one whole card
    time.sleep(random.random() * 0.15)
    p.kill()
    stored = max([stored] + [int(x) for x in p.communicate()[0].split()])
    left = " ".join(sorted(f.name[8:] or "card" for f in folder.iterdir()))
    out = subprocess.run([exe, "--check", str(card)], capture_output=True).stdout.split()
    ok = int(out[0]) in (stored, stored + 1)
    found[left] += 1
    if not ok:
        bad += 1
        print(f"round {i}: stored {stored}, found {out[0]}, files {left}")
print(f"{rounds} kills, {bad} cards lost; files left: {dict(found)}")
sys.exit(bad != 0)

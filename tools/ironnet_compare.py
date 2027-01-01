#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""ironnet_compare.py <record> <record>: the two records of one online session (user/registros/online), side by side.

Says whether both consoles went through the same states, where they stopped doing so, how the method and the delay changed, what was repeated and how the line was."""
import re
import statistics
import sys


def read(path):
    r = {"about": [], "marks": {}, "delays": [], "fights": [], "play": [], "end": "", "total": "", "late": [], "role": "", "session": ""}
    for raw in open(path, encoding="utf-8-sig"):
        m = re.match(r"\s*([0-9.]+)  (.*)", raw.rstrip("\n"))
        if not m:
            continue
        t, s = float(m[1]), m[2]
        if s.startswith("@session "):
            r["session"] = s[9:]
        elif m2 := re.match(r"\[net\] mark (\d+) ([0-9a-f]+)", s):
            r["marks"][int(m2[1])] = m2[2]
        elif m2 := re.match(r"\[net\] frame (\d+): (delay .*|method .*|fight .*)", s):
            r["delays" if not m2[2].startswith("fight") else "fights"].append((int(m2[1]), m2[2]))
        elif s.startswith("@play "):
            r["play"].append([t] + [float(x) for x in s.split()[1:]])
        elif s.startswith("@end"):
            r["end"] = s[5:]
        elif re.match(r"\[net\] \d+ frames;", s):
            r["total"] = s[6:]
        elif s.startswith(("[net] late buttons", "[net] this computer")):
            r["late"].append(s[6:])
        elif re.match(r"(launcher|windows|processor|memory|power|network|setting) ", s):
            r["about"].append(s)
    return r


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    a, b = (read(p) for p in sys.argv[1:])
    if not a["session"] or a["session"] != b["session"]:
        print("WARNING: these two are not of the same session:", a["session"] or "?", b["session"] or "?")
    for name, r in zip("AB", (a, b)):
        print(f"[{name}]", *r["about"], sep="\n  ")
        if r["play"]:
            ping = [x[1] for x in r["play"]]
            print(f"  played {r['play'][-1][0] - r['play'][0][0]:.0f} s; ping {statistics.median(ping):.1f} ms (worst second {max(ping):.1f}); jitter {max(x[2] for x in r['play']):.1f} at most; "
                  f"lost {statistics.mean(x[3] for x in r['play']):.2f} % on average; {sum(x[6] for x in r['play']):.0f} late frames")
        print("  " + (r["total"] or "no summary: the game did not end by itself"))
        print(*("  " + x for x in r["late"]), sep="\n", end="\n" if r["late"] else "")
        print("  end:", r["end"] or "none")
    both = sorted(a["marks"].keys() & b["marks"].keys())
    wrong = [f for f in both if a["marks"][f] != b["marks"][f]]
    print(f"\nconsoles: {len(both) - len(wrong)} of {len(both)} marks equal" + (f"; DIFFERENT since frame {wrong[0]}" if wrong else ""))
    last = min((max(r["marks"], default=0) for r in (a, b)))
    for what in ("delays", "fights"):
        x, y = ([e for e in r[what] if e[0] <= last] for r in (a, b))
        print(f"{what}: {'the same in both' if x == y else 'NOT the same'}:", "; ".join(f"{f} {s}" for f, s in x) or "none")
    sys.exit(1 if wrong or not both else 0)


if __name__ == "__main__":
    main()

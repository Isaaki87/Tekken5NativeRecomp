#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Where the addresses of one edition are in another: region_map.py <a.elf> <b.elf> <hex address>...

Maintainer tool (IronRegion). Functions of both programs are paired by their code with the addresses left out; every
address that two paired functions build (lui + 16 bits, or a jump) is one vote for "a is at b". An address with no vote
of its own takes the displacement of its nearest neighbours, and is marked as a guess: it must be proved another way."""
import bisect
import collections
import struct
import sys


def segments(path):
    d = open(path, "rb").read()
    n, ph = struct.unpack_from("<H", d, 44)[0], struct.unpack_from("<I", d, 28)[0]
    for i in range(n):
        t, o, v, _, size, _, flags, _ = struct.unpack_from("<8I", d, ph + 32 * i)
        if t == 1 and size:
            yield v, struct.unpack("<%dI" % (size // 4), d[o:o + size // 4 * 4]), flags & 1


def functions(segs):
    starts = {((v + 4 * i + 4) & 0xF0000000) | ((x & 0x3FFFFFF) << 2) for v, w, _ in segs for i, x in enumerate(w) if x >> 26 == 3}
    out = {}
    for v, w, _ in segs:
        rets = [i for i, x in enumerate(w) if x == 0x03E00008]
        if not rets:
            continue
        cut = {0} | {(t - v) // 4 for t in starts if v <= t < v + 4 * len(w)}
        for i in rets:
            j = i + 2
            while j < len(w) and w[j] == 0:
                j += 1
            cut.add(j)
        cut = sorted(c for c in cut if c <= rets[-1]) + [rets[-1] + 2]
        for a, b in zip(cut, cut[1:]):
            c = list(w[a:b])
            while c and c[-1] == 0:
                c.pop()
            if len(c) >= 4:
                out[v + 4 * a] = c
    return out


LOADS = set(range(0x20, 0x30)) | {0x31, 0x39, 0x1E, 0x1F, 0x1A, 0x1B, 0x37, 0x3F, 0x36, 0x3E, 9, 0x0D, 0x19}


def shape(code):
    out = []
    for x in code:
        op = x >> 26
        if op in (2, 3):
            x = op << 26
        elif op == 0x0F or op in LOADS and (x >> 21) & 31 != 29:
            x &= 0xFFFF0000
        out.append(x)
    return tuple(out)


def addresses(at, code):
    """Index in the function -> address its instruction completes."""
    high, out = {}, {}
    for i, x in enumerate(code):
        op, rs, rt, low = x >> 26, (x >> 21) & 31, (x >> 16) & 31, x & 0xFFFF
        if op in (2, 3):
            out[i] = ((at + 4 * i) & 0xF0000000) | (x & 0x3FFFFFF) << 2
        elif op == 0x0F:
            high[rt] = low << 16
        elif op in LOADS and rs in high:
            out[i] = (high[rs] + (low if op == 0x0D else low - ((low & 0x8000) << 1))) & 0xFFFFFFFF
            if op in (9, 0x0D, 0x19) and rt != rs:
                high.pop(rt, None)
    return out


class Map:
    def __init__(self, a, b):
        self.fa, self.fb = functions(list(segments(a))), functions(list(segments(b)))
        ia, ib = collections.defaultdict(list), collections.defaultdict(list)
        for f, i in ((self.fa, ia), (self.fb, ib)):
            for s in sorted(f):
                i[shape(f[s])].append(s)
        self.pair, votes = {}, collections.defaultdict(collections.Counter)
        for k, xs in ia.items():
            if len(xs) == len(ib.get(k, ())):  # otherwise which is which is not known
                for x, y in zip(xs, ib[k]):
                    self.pair[x] = y
                    p, q = addresses(x, self.fa[x]), addresses(y, self.fb[y])
                    for i in p.keys() & q.keys():
                        votes[p[i]][q[i]] += 1
        self.votes, self.known = votes, sorted(v for v in votes if votes[v].most_common(1)[0][1] * 2 > sum(votes[v].values()))
        self.starts = sorted(self.fa)

    def code(self, a):
        s = self.starts[bisect.bisect_right(self.starts, a) - 1]
        return (self.pair[s] + a - s) if s in self.pair and a < s + 4 * len(self.fa[s]) else None

    def find(self, a):
        if a in self.votes:
            return "votes", self.votes[a].most_common(3)
        if self.code(a):
            return "code", [(self.code(a), 1)]
        i = bisect.bisect_left(self.known, a)
        near = [(k, self.votes[k].most_common(1)[0][0] - k) for k in self.known[max(0, i - 4):i + 4]]
        return "guess", [("%08X%+X" % (k, d), a + d) for k, d in near]


def main():
    m = Map(*sys.argv[1:3])
    print(len(m.fa), "functions,", len(m.fb), "functions,", len(m.pair), "paired,", len(m.known), "addresses")
    for h in sys.argv[3:]:
        kind, r = m.find(int(h, 16))
        print("%08X %s" % (int(h, 16), kind), ", ".join("%08X x%d" % x if kind != "guess" else "%s:%08X" % x for x in r))


if __name__ == "__main__":
    main()

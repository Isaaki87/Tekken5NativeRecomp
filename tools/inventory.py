#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Static inventory of the program image: inventory.py <dir made by t5disc extract> [<iso>]

Counts and addresses only, never game bytes. With the ISO it also looks for EE code outside the image.
Everything here is static evidence: a count is what the bytes decode to, not what the game runs."""
import bisect, collections, mmap, os, struct, sys

JR_RA = 0x03E00008


def segments(elf):
    d = open(elf, 'rb').read()
    n = struct.unpack_from('<H', d, 44)[0]
    out = []
    for i in range(n):
        _, off, va, _, fs, _, fl, _ = struct.unpack_from('<8I', d, 52 + 32 * i)
        out.append((va, d[off:off + fs], bool(fl & 1)))
    return out


def words(b):
    return struct.unpack('<%dI' % (len(b) // 4), b[:len(b) // 4 * 4])


def code_runs(va, w, gap=2048):
    """Maximal runs of "jr ra" no further apart than gap words, with at least 50 returns: where functions live."""
    at = [i for i, x in enumerate(w) if x == JR_RA]
    runs, start, count = [], None, 0
    for k, i in enumerate(at):
        if start is None:
            start, count = i, 0
        count += 1
        if k + 1 == len(at) or at[k + 1] - i > gap:
            if count >= 50:
                runs.append((va + 4 * start, va + 4 * (i + 2), count))
            start = None
    return runs


def syscalls(va, w):
    """addiu v1,zero,n ; syscall ; jr ra: the kernel's library stubs."""
    out = {}
    for i in range(len(w) - 2):
        if w[i] >> 16 == 0x2403 and w[i + 1] & 0xFC00003F == 0x0C and w[i + 2] == JR_RA:
            n = w[i] & 0xFFFF
            out[va + 4 * i] = n - 65536 if n & 0x8000 else n
    return out


def calls_to(seg, targets):
    """Direct calls and jumps to each target."""
    hit = collections.defaultdict(list)
    for va, w in seg:
        for i, x in enumerate(w):
            if x >> 26 in (2, 3):
                t = ((va + 4 * i + 4) & 0xF0000000) | ((x & 0x3FFFFFF) << 2)
                if t in targets:
                    hit[t].append(va + 4 * i)
    return hit


def irx(b, base):
    """IOP modules embedded in b: name and imported libraries with their function numbers."""
    out, at = [], b.find(b'\x7fELF')
    while at >= 0:
        if len(b) - at > 52 and struct.unpack_from('<HH', b, at + 16) in ((0xFF80, 8), (0xFF81, 8)):
            phoff, shoff = struct.unpack_from('<II', b, at + 28)
            phs, phn, shs, shn = struct.unpack_from('<4H', b, at + 42)
            size = shoff + shs * shn
            for i in range(phn):
                t, off, _, _, fs = struct.unpack_from('<5I', b, at + phoff + i * phs)
                size = max(size, off + fs)
            m = b[at:at + size]
            mod, name = '?', None
            for i in range(phn):
                t, off = struct.unpack_from('<II', m, phoff + i * phs)
                if t == 0x70000080:
                    name = off + 26
            if name:
                mod = m[name:m.index(b'\0', name)].decode('latin1')
            imp, k = {}, m.find(struct.pack('<I', 0x41E00000))
            while k >= 0:
                lib = m[k + 12:k + 20].rstrip(b'\0').decode('latin1')
                fn, p = [], k + 20
                while p + 8 <= len(m):
                    a, c = struct.unpack_from('<II', m, p)
                    if a != JR_RA or c >> 16 != 0x2400:
                        break
                    fn.append(c & 0xFFFF)
                    p += 8
                imp[lib] = fn
                k = m.find(struct.pack('<I', 0x41E00000), k + 4)
            out.append((base + at, size, mod, imp))
            at = b.find(b'\x7fELF', at + size)
        else:
            at = b.find(b'\x7fELF', at + 4)
    return out


UPPER_NOP, LOWER_NOP = 0x2FF, 0x8000033C


def vu_runs(b, va):
    """Runs of 64-bit VU pairs: lower word NOP or upper word NOP (with any of the I/E/M/D/T bits) is the marker."""
    n = len(b) // 8
    mark = []
    for i in range(n):
        lo, hi = struct.unpack_from('<II', b, i * 8)
        if hi & 0x07FFFFFF == UPPER_NOP or (lo == LOWER_NOP and hi & 0x07E00000 >= 0):
            mark.append(i)
    runs, s = [], 0
    for k in range(1, len(mark) + 1):
        if k == len(mark) or mark[k] - mark[k - 1] > 32:
            if k - s >= 64:
                runs.append((mark[s], mark[k - 1] + 1))
            s = k
    out = []
    for a, e in runs:
        ends = sum(1 for i in range(a, e) if struct.unpack_from('<I', b, i * 8 + 4)[0] & 0x40000000)
        kicks = sum(1 for i in range(a, e) if struct.unpack_from('<I', b, i * 8)[0] & 0xFE0007FF == 0x800006FC)
        efu = sum(1 for i in range(a, e) if (struct.unpack_from('<I', b, i * 8)[0] & 0xFE00003C) == 0x8000003C
                  and 0x1C <= (struct.unpack_from('<I', b, i * 8)[0] >> 6) & 31 <= 0x1F
                  and struct.unpack_from('<I', b, i * 8)[0] != LOWER_NOP)
        out.append((va + a * 8, va + e * 8, ends, kicks, efu))
    return out


def scan_iso(iso, known):
    """EE code elsewhere on the disc: ELF headers and dense "jr ra" in uncompressed data."""
    f = open(iso, 'rb')
    m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    root = struct.unpack_from('<I', m, 16 * 2048 + 158)[0] * 2048
    files, at = [], root
    while m[at]:
        n = m[at + 32]
        files.append((m[at + 33:at + 33 + n].split(b';')[0].decode('latin1'), struct.unpack_from('<I', m, at + 2)[0] * 2048, struct.unpack_from('<I', m, at + 10)[0]))
        at += m[at]
    needle = struct.pack('<I', JR_RA)
    for name, base, size in files[2:]:
        elf, i = [], m.find(b'\x7fELF\x01\x01', base, base + size)
        while i >= 0:
            elf.append((i - base, struct.unpack_from('<HH', m, i + 16), struct.unpack_from('<I', m, i + 24)[0]))
            i = m.find(b'\x7fELF\x01\x01', i + 4, base + size)
        hits, i = [], m.find(needle, base, base + size)
        while i >= 0:
            if (i - base) % 4 == 0:
                hits.append(i - base)
            i = m.find(needle, i + 4, base + size)
        dense = []
        for k, h in enumerate(hits):  # 50 returns within 256 KiB
            if k + 50 <= len(hits) and hits[k + 49] - h < 262144 and (not dense or h > dense[-1] + 262144):
                dense.append(h)
        print('  %-14s size %10d  ELF %3d (EE %d)  jr ra %6d  dense zones %s' % (
            name, size, len(elf), sum(1 for e in elf if e[1] == (2, 8)), len(hits), [hex(x) for x in dense[:12]]))
        head = struct.unpack_from('<6I', m, base)
        print('     first words %s' % ' '.join('%08X' % x for x in head))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    seg = segments(os.path.join(sys.argv[1], 'main_image.elf'))
    seg_w = [(va, words(b)) for va, b, _ in seg]
    print('== code runs (jr ra density)')
    for va, w in seg_w:
        for a, e, c in code_runs(va, w):
            print('  %08X-%08X  %7.1f KiB  %5d returns' % (a, e, (e - a) / 1024, c))
    print('== syscall stubs')
    for va, w in seg_w:
        s = syscalls(va, w)
        if not s:
            continue
        print('  segment %08X: %d stubs, %d distinct' % (va, len(s), len(set(s.values()))))
        used = calls_to(seg_w, set(s))
        for t, n in sorted(s.items(), key=lambda x: abs(x[1])):
            if used.get(t):
                callers = collections.Counter('boot' if c < 0x1F9F80 or c >= 0xD6ED00 else 'm5' if c < 0x4A8200 else 'm6' for c in used[t])
                print('    syscall %4d (0x%02X) at %08X  called from %s' % (n, abs(n), t, dict(callers)))
    print('== direct jal leaving the image')
    ranges = sorted((va, va + len(b)) for va, b, _ in seg)
    starts = [r[0] for r in ranges]
    for va, w in seg_w:
        runs = code_runs(va, w)
        out = collections.Counter()
        for i, x in enumerate(w):
            pc = va + 4 * i
            if x >> 26 == 3 and any(a <= pc < e for a, e, _ in runs):
                t = (x & 0x3FFFFFF) << 2
                k = bisect.bisect_right(starts, t) - 1
                if k < 0 or t >= ranges[k][1]:
                    out[t] += 1
        print('  segment %08X: %d targets %s' % (va, len(out), [(hex(t), n) for t, n in out.most_common(12)]))
    print('== VU microcode')
    for va, b, _ in seg:
        for a, e, ends, kicks, efu in vu_runs(b, va):
            print('  %08X-%08X  %6d bytes  %5d pairs  E-bit %3d  XGKICK %3d  EFU %3d' % (a, e, e - a, (e - a) // 8, ends, kicks, efu))
    print('== IOP modules')
    libs = collections.defaultdict(set)
    for va, b, _ in seg:
        for at, size, mod, imp in irx(b, va):
            print('  %08X %7d  %-24s %s' % (at, size, mod, ' '.join('%s(%d)' % (k, len(v)) for k, v in imp.items())))
            for k, v in imp.items():
                libs[k] |= set(v)
    print('  libraries: ' + ', '.join('%s=%s' % (k, sorted(v)) for k, v in sorted(libs.items())))
    if len(sys.argv) > 2:
        print('== rest of the disc')
        scan_iso(sys.argv[2], ranges)


if __name__ == '__main__':
    main()

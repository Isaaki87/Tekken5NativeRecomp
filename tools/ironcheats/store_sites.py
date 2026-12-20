#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""IronCheats research: the probe list (eerecomp --probes) of every store of an ELF's code, to find which instruction
writes a guest address (t5run with T5_WATCH). A store in a branch's delay slot is probed at the branch, which the
translator emits as one line with it; the watch handler looks at the next word too.

  store_sites.py <main_image.elf> <probes.txt> [sb,sh,sw,sd,sq,swc1]

Research only: the list and the code built from it are never shipped.
"""
import struct
import sys

STORES = {'sb': 0x28, 'sh': 0x29, 'sw': 0x2B, 'sd': 0x3F, 'sq': 0x1F, 'swc1': 0x39}


def is_branch(w):
    op = w >> 26
    if op in (0x02, 0x03) or op in range(0x04, 0x08) or op in range(0x14, 0x18):  # j jal beq bne blez bgtz + likely
        return True
    if op == 0x00 and (w & 0x3F) in (0x08, 0x09):  # jr jalr
        return True
    if op == 0x01 and ((w >> 16) & 0x1F) in (0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13):  # bltz bgez ... bltzal
        return True
    if op in (0x10, 0x11) and ((w >> 21) & 0x1F) == 0x08:  # bc0 bc1
        return True
    return False


def code_segments(data):
    assert data[:4] == b'\x7fELF' and data[4] == 1 and data[5] == 1, 'a 32-bit little-endian ELF'
    phoff, = struct.unpack_from('<I', data, 0x1C)
    phentsize, phnum = struct.unpack_from('<HH', data, 0x2A)
    for i in range(phnum):
        p_type, p_offset, p_vaddr, _, p_filesz, _, p_flags, _ = struct.unpack_from('<8I', data, phoff + i * phentsize)
        if p_type == 1 and p_flags & 1 and p_filesz:
            yield p_vaddr, data[p_offset:p_offset + p_filesz]


def main():
    elf, out = sys.argv[1], sys.argv[2]
    wanted = {STORES[n] for n in (sys.argv[3].split(',') if len(sys.argv) > 3 else ['sh', 'sw'])}
    sites = set()
    for base, seg in code_segments(open(elf, 'rb').read()):
        words = struct.unpack_from('<%dI' % (len(seg) // 4), seg)
        for i, w in enumerate(words):
            if (w >> 26) in wanted:
                sites.add(base + 4 * (i - 1) if i and is_branch(words[i - 1]) else base + 4 * i)
    with open(out, 'w') as f:
        f.write('# IronCheats research: stores of %s\n' % elf.replace('\\', '/').split('/')[-1])
        for a in sorted(sites):
            f.write('%08X\n' % a)
    print('%d probe sites' % len(sites))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""IronCheats research: disassemble a range of an ELF's code (capstone, MIPS little-endian).

  disasm.py <elf> <start hex> <end hex>

R5900-only instructions (MMI, sq/lq) show as raw words. Prints nothing from the game beyond what is asked; research only.
"""
import struct
import sys

import capstone

sys.path.insert(0, __file__.rsplit('/', 1)[0].rsplit('\\', 1)[0])
from store_sites import code_segments  # noqa: E402


def main():
    elf, start, end = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 + capstone.CS_MODE_LITTLE_ENDIAN)
    for base, seg in code_segments(open(elf, 'rb').read()):
        if not base <= start < base + len(seg):
            continue
        for a in range(start, min(end, base + len(seg)), 4):
            w, = struct.unpack_from('<I', seg, a - base)
            ins = next(md.disasm(struct.pack('<I', w), a), None)
            text = '%s %s' % (ins.mnemonic, ins.op_str) if ins else '.word 0x%08x' % w
            print('%08X  %08x  %s' % (a, w, text))


if __name__ == '__main__':
    main()

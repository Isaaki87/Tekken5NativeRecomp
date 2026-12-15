#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Write a synthetic EE program (an ELF) for the ISA-variant test: make_program.py <out.elf>

Random but fixed: integer, MMI, COP1, COP2 macro and memory instructions, in loops and functions, the families
where host SIMD matters. No game data."""
import random, struct, sys

BASE, DATA = 0x00100000, 0x00200000
R = random.Random(5)
MMI = [(0x08, s) for s in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27)] + \
      [(0x28, s) for s in (2, 3, 6, 7, 10, 16, 17, 18, 22, 24, 25, 26, 27)] + \
      [(0x09, s) for s in (14, 18, 19)] + [(0x29, s) for s in (14, 18, 19)]
COP1 = (0, 1, 2, 3, 0x18, 0x1A, 0x1C, 0x1D, 0x28, 0x29)
COP2 = list(range(0, 12)) + list(range(0x10, 0x1C)) + [0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2F]
ALU = (0x21, 0x23, 0x24, 0x25, 0x26, 0x2A, 0x2B, 0x2D, 0x2F)


def r(op, rs, rt, rd, sa, fn):
    return op << 26 | rs << 21 | rt << 16 | rd << 11 | sa << 6 | fn


def i(op, rs, rt, imm):
    return op << 26 | rs << 21 | rt << 16 | imm & 0xFFFF


def body(n):
    g = lambda: R.randrange(2, 16)  # general registers the program may change
    v = lambda: R.randrange(0, 32)
    out = []
    for _ in range(n):
        k = R.randrange(10)
        if k < 3:
            fn, sa = R.choice(MMI)
            out.append(r(0x1C, g(), g(), g(), sa, fn))
        elif k < 5:
            fn = R.choice(COP1)
            out.append(r(0x11, 0x10, v(), v(), 0 if fn in (0x18, 0x1A) else v(), fn))
        elif k < 8:
            out.append(0x12 << 26 | 1 << 25 | R.randrange(1, 16) << 21 | r(0, 0, v(), v(), v(), R.choice(COP2)))
        elif k < 9:
            out.append(r(0, g(), g(), g(), 0, R.choice(ALU)))
        else:
            op, reg = R.choice(((0x1E, g()), (0x1F, g()), (0x36, v()), (0x3E, v()), (0x31, v()), (0x39, v()), (0x37, g()), (0x3F, g())))
            out.append(i(op, 29, reg, R.randrange(256) * 16))
    return out


def main():
    functions, code = 12, []
    start = [i(0x0F, 0, 29, DATA >> 16), i(0x09, 0, 16, 40)]
    loop = len(start)
    size = 220
    first = 64  # words reserved for the main loop
    for f in range(functions):
        target = BASE + 4 * (first + f * (size + 2))
        start += [3 << 26 | target >> 2, 0]
    start += [i(0x09, 16, 16, -1)]
    start += [i(0x05, 16, 0, loop - len(start) - 1), 0, 0x0000000C, 0x03E00008, 0]
    code = start + [0] * (first - len(start))
    for f in range(functions):
        code += body(size) + [0x03E00008, 0]
    text = struct.pack('<%dI' % len(code), *code)
    # random data, with many values that are ordinary PS2 numbers
    data = b''.join(struct.pack('<I', R.getrandbits(32) if R.randrange(3) else (R.getrandbits(32) & 0x807FFFFF) | R.randrange(100, 150) << 23) for _ in range(1024))
    head = b'\x7fELF\x01\x01\x01' + bytes(9) + struct.pack('<HHIIIIIHHHHHH', 2, 8, 1, BASE, 52, 0, 0x20924001, 52, 32, 2, 40, 0, 0)
    off = 52 + 64
    ph = struct.pack('<8I', 1, off, BASE, BASE, len(text), len(text), 5, 16) + struct.pack('<8I', 1, off + len(text), DATA, DATA, len(data), len(data), 6, 16)
    open(sys.argv[1], 'wb').write(head + ph + text + data)


if __name__ == '__main__':
    main()

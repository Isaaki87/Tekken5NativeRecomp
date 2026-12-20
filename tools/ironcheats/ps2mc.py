#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""IronCheats research: read the files of a PS2 memory card image (8 MiB with ECC, as host/play/card_store keeps it).

  ps2mc.py <card> list
  ps2mc.py <card> get <dir/file> <out>

Read-only: the card is never written.
"""
import struct
import sys


class Card:
    def __init__(self, data):
        assert data[:28] == b'Sony PS2 Memory Card Format ', 'not a formatted card'
        self.data = data
        self.page_len, self.ppc = struct.unpack_from('<HH', data, 0x28)
        self.raw_page = self.page_len + (16 if len(data) % (self.page_len + 16) == 0 and len(data) != 8 << 20 else 0)
        self.cluster_size = self.page_len * self.ppc
        self.ifc = struct.unpack_from('<32I', data, 0x50)
        self.alloc_offset, = struct.unpack_from('<I', data, 0x34)
        self.root, = struct.unpack_from('<I', data, 0x3C)

    def cluster(self, n):
        out = b''
        for p in range(self.ppc):
            page = n * self.ppc + p
            out += self.data[page * self.raw_page:page * self.raw_page + self.page_len]
        return out

    def fat(self, n):
        per = self.cluster_size // 4
        ind = struct.unpack_from('<%dI' % per, self.cluster(self.ifc[(n // per) // per]))[(n // per) % per]
        return struct.unpack_from('<%dI' % per, self.cluster(ind))[n % per]

    def chain(self, first):
        n = first
        while True:
            yield n
            v = self.fat(n + 0) if False else self.fat(n)
            if v == 0xFFFFFFFF or not v & 0x80000000:
                return
            n = v & 0x7FFFFFFF

    def read(self, first, length):
        out = b''
        for c in self.chain(first):
            out += self.cluster(c + self.alloc_offset)
            if len(out) >= length:
                break
        return out[:length]

    def entries(self, first, count):
        raw = self.read(first, count * 512)
        for i in range(count):
            e = raw[i * 512:(i + 1) * 512]
            mode, = struct.unpack_from('<H', e, 0)
            length, = struct.unpack_from('<I', e, 4)
            cluster, = struct.unpack_from('<I', e, 0x10)
            name = e[0x40:0x60].split(b'\0')[0].decode('ascii', 'replace')
            if mode & 0x8000:
                yield name, mode, length, cluster

    def walk(self):
        root = self.read(self.root, 512)
        count, = struct.unpack_from('<I', root, 4)
        for name, mode, length, cluster in self.entries(self.root, count):
            if name in ('.', '..') or not mode & 0x20:
                continue
            for fname, fmode, flen, fcl in self.entries(cluster, length):
                if fname in ('.', '..'):
                    continue
                yield name + '/' + fname, flen, fcl


def main():
    card = Card(open(sys.argv[1], 'rb').read())
    if sys.argv[2] == 'list':
        for path, length, cluster in card.walk():
            print('%8d  %s' % (length, path))
    else:
        for path, length, cluster in card.walk():
            if path == sys.argv[3]:
                open(sys.argv[4], 'wb').write(card.read(cluster, length))
                return
        sys.exit('no such file')


if __name__ == '__main__':
    main()

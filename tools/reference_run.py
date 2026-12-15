#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Reference runs of the translated game.

  reference_run.py run <t5run> <scenario.txt> <out dir> --disc <iso> --boot <elf> --image <elf> --frames <n> [t5run options]
  reference_run.py compare <out dir A> <out dir B>      exit 1 at the first divergent frame, naming what diverged

Everything written holds only counters, hashes and the user's own game data: the output folder stays private."""
import hashlib, os, subprocess, sys, time


def run(args):
    exe, scenario, out, *rest = args
    exe = os.path.abspath(exe)
    os.makedirs(out)  # an existing run is never overwritten
    presses = [l.strip() for l in open(scenario, encoding='utf-8') if l.strip() and not l.startswith('#')]
    boot = rest.pop(rest.index('--boot') + 1)
    rest.remove('--boot')
    cmd = [exe, boot, '--audit', out, *rest]
    for p in presses:
        cmd += ['--press', p]
    start = time.time()
    with open(os.path.join(out, 'run.log'), 'wb') as log:
        code = subprocess.run(cmd, stdout=log, stderr=log).returncode
    digest = hashlib.sha256(open(os.path.join(out, 'frames.txt'), 'rb').read().replace(b'\r', b'')).hexdigest()
    with open(os.path.join(out, 'run.txt'), 'w', encoding='utf-8') as f:
        f.write('exit %d\nwall_seconds %.1f\nframes_sha256 %s\nexe_sha256 %s\ncommand %s\n' % (
            code, time.time() - start, digest, hashlib.sha256(open(exe, 'rb').read()).hexdigest(), ' '.join(cmd)))
    print('exit %d, %.1f s, frames.txt %s' % (code, time.time() - start, digest))
    return code


def compare(args):
    for d in args:
        if not os.path.exists(os.path.join(d, 'run.txt')):
            sys.exit('%s has not finished' % d)
    a, b = ([l.split() for l in open(os.path.join(d, 'frames.txt'))] for d in args)
    if a[0] != b[0]:
        sys.exit('different columns')
    for x, y in zip(a[1:], b[1:]):
        if x != y:
            print('DIVERGENCE at frame %s: %s' % (x[0], ', '.join(n for n, p, q in zip(a[0], x, y) if p != q)))
            return 1
    if len(a) != len(b):
        print('equal up to the shorter run: %d and %d frames' % (len(a) - 1, len(b) - 1))
        return 1
    for name in ('targets.txt', 'syscalls.txt'):
        if open(os.path.join(args[0], name)).read() != open(os.path.join(args[1], name)).read():
            print('DIVERGENCE in %s' % name)
            return 1
    print('IDENTICAL: %d frames, %d states each, dispatch targets and system calls' % (len(a) - 1, len(a[0]) - 1))
    return 0


if __name__ == '__main__':
    if len(sys.argv) < 4 or sys.argv[1] not in ('run', 'compare'):
        sys.exit(__doc__)
    sys.exit({'run': run, 'compare': compare}[sys.argv[1]](sys.argv[2:]))

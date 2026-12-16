#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""ISA gate: isa_gate.py <build dir> [--ee <objects dir>]

Disassembles every project object and fails when
  1. an object contains an instruction above the ISA its name declares (*_sse41*, *_avx2*; anything else is the
     SSE2 base path), or
  2. an ISA object defines a shared (weak/COMDAT) function whose name does not carry the ISA (isa_sse41, isa_avx2):
     the linker could keep that copy for the base path. Not applied to SINGLE_ISA: test executables built whole for
     one ISA, with no base path to leak into. Rule 1 still applies to them.
isa_gate.py --self-test <clang++> compiles one leak of each kind and fails unless both are found."""
import os, re, shutil, subprocess, sys, tempfile

VEX = re.compile(r'^v[a-z]')                      # every AVX/AVX2/AVX-512 mnemonic starts with v ...
NOT_VEX = {'verr', 'verw'}
BMI = {'andn', 'bextr', 'blsi', 'blsmsk', 'blsr', 'bzhi', 'mulx', 'pdep', 'pext', 'rorx', 'sarx', 'shlx', 'shrx', 'lzcnt'}
# tzcnt is left out on purpose: it is encoded as "rep bsf", older CPUs run it as bsf, and compilers emit it in
# baseline code only where the operand is not zero, where both give the same result. lzcnt has no such property.
SSE3_TO_42 = re.compile(
    r'^(addsub|hadd|hsub|lddqu|movddup|movshdup|movsldup|pabs|palignr|phadd|phsub|pmaddubsw|pmulhrsw|pshufb|psign|blend|dpp[ds]|'
    r'extractps|insertps|movntdqa|mpsadbw|packusdw|pblend|pcmpeqq|pextr[bdq]|phminposuw|pinsr[bdq]|pmaxs[bd]|pmaxu[wd]|pmins[bd]|'
    r'pminu[wd]|pmov[sz]x|pmuldq|pmulld|ptest|round[ps][sd]|pcmpgtq|pcmp[ei]str|crc32|popcnt)')
FMA = re.compile(r'^vf(n?m(add|sub)|m(addsub|subadd))')


def tool(name):
    for c in (name, name + '-18', r'C:\Program Files\LLVM\bin\%s.exe' % name):
        if shutil.which(c):
            return c
    sys.exit('isa_gate: %s not found' % name)


def level(m, operands):
    if '%zmm' in operands or '%k' in operands or re.search(r'%[xy]mm(1[6-9]|2\d|3[01])', operands):
        return 'avx512'
    if FMA.match(m):
        return 'fma'
    if VEX.match(m) and m not in NOT_VEX:
        return 'avx2'
    if m.rstrip('lqw') in BMI or m in BMI:
        return 'bmi'
    return 'sse41' if SSE3_TO_42.match(m) else 'base'


ALLOWED = {'base': {'base'}, 'sse41': {'base', 'sse41'}, 'avx2': {'base', 'sse41', 'avx2'}}


def declared(path):
    n = path.replace('\\', '/')
    return 'avx2' if '_avx2' in n else 'sse41' if '_sse41' in n else 'base'


SINGLE_ISA = re.compile(r'/cop2_diff_(sse41|avx2)\.dir/')


def has_code(path):
    """Whether any section holds machine code: an object with only tables (compiled shaders) has none to check."""
    out = subprocess.run([tool('llvm-readobj'), '--sections', path], capture_output=True, text=True, check=True).stdout
    for body in re.findall(r'Section \{(.*?)\n  \}', out, re.S):
        size = re.search(r'(?:RawDataSize|\n    Size): (\d+)', body)
        if ('IMAGE_SCN_CNT_CODE' in body or 'SHF_EXECINSTR' in body) and (not size or int(size[1])):
            return True
    return False


def check(path):
    want, errors, seen = declared(path), [], {}
    dis = subprocess.run([tool('llvm-objdump'), '-d', '--no-show-raw-insn', path], capture_output=True, text=True, check=True).stdout
    function = '?'
    for line in dis.splitlines():
        h = re.match(r'^[0-9a-f]+ <(.*)>:$', line)
        if h:
            function = h[1]
            continue
        i = re.match(r'^\s*[0-9a-f]+:\s+(?:(?:lock|rep|repne|data16)\s+)?(\S+)\s*(.*)$', line)
        if not i:
            continue
        lv = level(i[1], i[2])
        seen[lv] = seen.get(lv, 0) + 1
        if lv not in ALLOWED[want] and len(errors) < 5:
            errors.append('%s instruction in %s: %s' % (lv, function, i[1]))
    if not seen:
        if has_code(path):
            errors.append('no instruction decoded')
        else:
            seen['data only'] = 1
    if want != 'base' and not SINGLE_ISA.search(path.replace('\\', '/')):
        out = subprocess.run([tool('llvm-readobj'), '--symbols', '--sections', path], capture_output=True, text=True, check=True).stdout
        if 'Format: COFF' in out:
            comdat = {s for s, body in re.findall(r'Section \{\s*Number: (\d+)(.*?)\n  \}', out, re.S) if 'IMAGE_SCN_LNK_COMDAT' in body and 'IMAGE_SCN_CNT_CODE' in body}
            for name, body in re.findall(r'Symbol \{\s*Name: (.*?)\n(.*?)\n  \}', out, re.S):
                sec = re.search(r'Section: .*\((\d+)\)', body)
                if sec and sec[1] in comdat and 'StorageClass: External' in body and 'isa_' + want not in name:
                    errors.append('shared COMDAT function ' + name)
        else:
            for name, body in re.findall(r'Symbol \{\s*Name: (\S+).*?\n(.*?)\n  \}', out, re.S):
                if 'Binding: Weak' in body and 'Type: Function' in body and 'Section: Undefined' not in body and 'isa_' + want not in name:
                    errors.append('shared weak function ' + name)
    return want, seen, errors


def self_test(cxx):
    source = """#include <immintrin.h>
%s __attribute__((noinline)) void shared(int *p) {
    _mm256_storeu_si256((__m256i *)p, _mm256_add_epi32(_mm256_loadu_si256((const __m256i *)p), _mm256_set1_epi32(3))); }
void use(int *p) { shared(p); }
"""
    cases = [('plain.cpp', 'static', 'avx2 instruction'), ('kernel_avx2.cpp', 'inline', 'shared'), ('clean_avx2.cpp', 'static', None)]
    bad = 0
    with tempfile.TemporaryDirectory() as d:
        for name, linkage, expected in cases:
            src, obj = os.path.join(d, name), os.path.join(d, name[:-4] + '.o')
            open(src, 'w').write(source % linkage)
            subprocess.run([cxx, '-O2', '-mavx2', '-c', src, '-o', obj], check=True)
            errors = check(obj)[2]
            ok = not errors if expected is None else any(expected in e for e in errors)
            print('%s %s: %s' % ('ok  ' if ok else 'FAIL', name, errors or 'clean'))
            bad += not ok
    return 1 if bad else 0


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if sys.argv[1] == '--self-test':
        return self_test(sys.argv[2])
    root, bad, total = sys.argv[1], 0, {}
    for dp, _, files in os.walk(root):
        if 'CompilerId' in dp or 'ps2wr' in os.path.relpath(dp, root).split(os.sep)[0]:
            continue
        for f in sorted(files):
            if not f.endswith(('.obj', '.o')):
                continue
            want, seen, errors = check(os.path.join(dp, f))
            total[want] = total.get(want, 0) + 1
            print('%-4s %-6s %-28s %s' % ('FAIL' if errors else 'ok', want, f, ' '.join('%s=%d' % kv for kv in sorted(seen.items()))))
            for e in errors:
                print('       ' + e)
            bad += bool(errors)
    print('%s: %s, %d with errors' % ('FAIL' if bad or not total else 'PASS', total, bad))
    return 1 if bad or not total else 0


if __name__ == '__main__':
    sys.exit(main())

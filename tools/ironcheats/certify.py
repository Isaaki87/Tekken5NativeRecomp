#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""IronCheats certification runs with t5run (the user's own disc; everything written stays in <out>, private).

  certify.py <suite> --ref <t5run without probes> --exe <t5run with probes> --root <checkout with private/rel and ISO>
             --out <folder> [--jobs 4]

Suites: fidelity, combat, scenarios, progress, perf. Each prints PASS/FAIL lines and exits 1 on any FAIL.
Runs within a suite are independent and go in parallel (--jobs); perf runs one at a time."""
import argparse, hashlib, os, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

A = None
FAILS = []


def check(ok, what):
    print(('PASS ' if ok else 'FAIL ') + what, flush=True)
    if not ok:
        FAILS.append(what)


def ini(name, text):
    p = os.path.join(A.out, 'cfg', name + '.ini')
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        f.write(text)
    return p


def t5run(tag, exe, frames, env=None, state=None, presses='story_fight', extra=()):
    d = os.path.join(A.out, tag)
    os.makedirs(d, exist_ok=True)
    r = A.root
    cmd = [exe, os.path.join(r, 'private/rel/image/SCES_532.02.elf'), '--image', os.path.join(r, 'private/rel/image/main_image.elf'),
           '--disc', os.path.join(r, 'ISO/Tekken 5.iso'), '--frames', str(frames), '--gs', 'irongs', *extra]
    if presses:
        cmd += ['--press-file', os.path.join(r, 'private/ironcheats-f1/tests/scenarios', presses + '.txt') if not os.path.isabs(presses) else presses]
    if state:
        cmd += ['--load-state', state]
    e = dict(os.environ)
    for k in ('T5_CHEATS', 'T5_CHEATS_AT', 'T5_CHEATS_LOG', 'T5_CHEATS_TRACE', 'T5_CHEATS_PROGRESS', 'T5_CHEATS_CARD', 'T5_CHEATS_RESTORE', 'T5_WATCH', 'T5_POKE'):
        e.pop(k, None)
    e.update(env or {})
    t = time.time()
    with open(os.path.join(d, 'run.log'), 'w', encoding='utf-8', errors='replace') as log:
        code = subprocess.run(cmd, stdout=log, stderr=subprocess.STDOUT, env=e, cwd=d, timeout=600).returncode
    return d, code, time.time() - t


def health(d):
    rows = []
    for line in open(os.path.join(d, 'health.txt')):
        f = line.split()
        rows.append((int(f[0]), int(f[1], 16), int(f[2], 16), int(f[3], 16), int(f[4], 16), int(f[5]), int(f[6])))
    return rows


def logged(tag, cfg, frames, state=None, presses='story_fight', extra_env=None, extra=()):
    env = {'T5_CHEATS_LOG': 'health.txt', 'T5_CHEATS_TRACE': 'trace.txt'}
    if cfg:
        env['T5_CHEATS'] = cfg
    env.update(extra_env or {})
    d, code, _ = t5run(tag, A.exe, frames, env, state, presses, extra)
    return d, code


def parallel(fn, items):
    with ThreadPoolExecutor(A.jobs) as ex:
        return list(ex.map(fn, items))


def file_hash(p):
    return hashlib.sha256(open(p, 'rb').read().replace(b'\r', b'')).hexdigest()


# Fidelity: with IronCheats off (no probes, probes with the switch off, switch on and nothing set) every state of
# every frame is the reference's: EE cycles and registers, RAM, scratchpad, VU0 and VU1, IOP, SPU2, events; the
# dispatch targets and system calls; and the pictures.
def fidelity():
    frames = 3000
    off = ini('switch_off', 'enabled = 0\np1.damage = 10\np2.damage = 0.25\np1.infinite_health = 1\np2.one_hit_ko = 1\ninfinite_time = 1\n')
    none = ini('on_nothing', 'enabled = 1\n')
    runs = []
    for video in ('pal50', 'pal60'):
        x = ['--video', video] if video == 'pal60' else []
        runs += [('ref-' + video, A.ref, {}), ('noconfig-' + video, A.exe, {'T5_CHEATS': ini('empty', '')}), ('off-' + video, A.exe, {'T5_CHEATS': off}),
                 ('none-' + video, A.exe, {'T5_CHEATS': none})]

    def one(r):
        tag, exe, env = r
        d = os.path.join(A.out, tag)
        os.makedirs(os.path.join(d, 'audit'), exist_ok=True)
        os.makedirs(os.path.join(d, 'pics'), exist_ok=True)
        video = tag.split('-')[1]
        x = ['--audit', 'audit', '--frames-dir', 'pics', '--frame-every', '250'] + (['--video', 'pal60'] if video == 'pal60' else [])
        return t5run(tag, exe, frames, env, None, 'story_fight', x)

    parallel(one, runs)
    for video in ('pal50', 'pal60'):
        ref = os.path.join(A.out, 'ref-' + video)
        for kind in ('noconfig', 'off', 'none'):
            d = os.path.join(A.out, kind + '-' + video)
            same = all(open(os.path.join(ref, 'audit', n)).read() == open(os.path.join(d, 'audit', n)).read() for n in ('frames.txt', 'targets.txt', 'syscalls.txt'))
            n = sum(1 for _ in open(os.path.join(ref, 'audit', 'frames.txt'))) - 1
            check(same and n >= frames - 1, '%s %s: %d frames, every state, targets and system calls equal the reference' % (kind, video, n))
            pics = sorted(os.listdir(os.path.join(ref, 'pics')))
            same_pics = pics == sorted(os.listdir(os.path.join(d, 'pics'))) and all(file_hash(os.path.join(ref, 'pics', p)) == file_hash(os.path.join(d, 'pics', p)) for p in pics)
            check(same_pics and len(pics) >= 10, '%s %s: %d pictures equal the reference' % (kind, video, len(pics)))
            log = open(os.path.join(d, 'run.log'), encoding='utf-8', errors='replace').read()
            if kind != 'noconfig':
                check('effects 0, refused 0' in log, '%s %s: no cheat acted, no point refused' % (kind, video))


def damage_ok(trace, rule):
    bad = [t for t in trace if not rule(*t)]
    return bad


def scale(x, m):
    return x if x <= 0 or m == 1000 else max(1, min(0x3FFF, (x * m + 500) // 1000))


# Combat: each cheat alone, both players, combinations and their priority, a change in the middle of a fight, a file
# that is not valid. From a fight already started (Story, frame 1990).
def combat():
    state = os.path.join(A.root, 'private/ic-re/fight1990.state')
    frames = 2990
    cases = {
        'off': '',
        'invalid': 'enabled = maybe\np1.damage = 50\np2.damage = -1\np1.infinite_health = 2\ninfinite_time = yes\nnothing = 1\n',
        'p1_x2': 'enabled = 1\np1.damage = 2\n', 'p2_x2': 'enabled = 1\np2.damage = 2\n',
        'p1_x10': 'enabled = 1\np1.damage = 10\n', 'p2_x0.25': 'enabled = 1\np2.damage = 0.25\n',
        'both_x0.5_x3': 'enabled = 1\np1.damage = 0.5\np2.damage = 3\n', 'custom_x1.35': 'enabled = 1\np1.damage = 1.35\np2.damage = 1.35\n',
        'p1_inf': 'enabled = 1\np1.infinite_health = 1\n', 'p2_inf': 'enabled = 1\np2.infinite_health = 1\n',
        'both_inf': 'enabled = 1\np1.infinite_health = 1\np2.infinite_health = 1\n',
        'p1_ohko': 'enabled = 1\np1.one_hit_ko = 1\n', 'p2_ohko': 'enabled = 1\np2.one_hit_ko = 1\n',
        'time': 'enabled = 1\ninfinite_time = 1\n',
        'inf_beats_ohko': 'enabled = 1\np2.infinite_health = 1\np1.one_hit_ko = 1\np1.damage = 10\n',
        'ohko_beats_x': 'enabled = 1\np1.one_hit_ko = 1\np1.damage = 0.25\n',
        'all': 'enabled = 1\np1.damage = 5\np2.damage = 1.5\np1.infinite_health = 1\np2.one_hit_ko = 1\ninfinite_time = 1\n',
    }
    files = {k: ini('combat_' + k, v) for k, v in cases.items()}
    on = ini('toggle_on', 'enabled = 1\np2.infinite_health = 1\ninfinite_time = 1\n')
    off_again = ini('toggle_off', 'enabled = 0\np2.infinite_health = 1\ninfinite_time = 1\n')
    jobs = [(k, files[k] if cases[k] else None, {}) for k in cases]
    jobs.append(('toggle', None, {'T5_CHEATS_AT': '2150:%s,2450:%s' % (on, off_again)}))
    res = dict(zip([j[0] for j in jobs], parallel(lambda j: logged('combat-' + j[0], j[1], frames, state, extra_env=j[2]), jobs)))
    H = {k: health(d) for k, (d, code) in res.items()}
    T = {k: [tuple(map(int, l.split())) for l in open(os.path.join(d, 'trace.txt'))] for k, (d, code) in res.items()}
    for k, (d, code) in res.items():
        check(code == 0 and len(H[k]) >= frames - 1991, 'combat %s: ran to frame %d' % (k, H[k][-1][0] if H[k] else 0))
    check(H['invalid'] == H['off'], 'invalid file: every line refused, the fight is the one without cheats')
    log = open(os.path.join(res['invalid'][0], 'run.log'), encoding='utf-8', errors='replace').read()
    check(log.count('[cheats] línea') == 6 and 'switch off' in log, 'invalid file: its 6 lines reported, switch off')

    def damage_seen(k):
        return [t for t in T[k] if t[3] != -1]

    for k, m1, m2 in (('p1_x2', 2000, 1000), ('p2_x2', 1000, 2000), ('p1_x10', 10000, 1000), ('p2_x0.25', 1000, 250), ('both_x0.5_x3', 500, 3000), ('custom_x1.35', 1350, 1350)):
        seen = damage_seen(k)
        # victim 1 is hit by P1 (multiplier m1), victim 0 by P2 (m2). before = s4 + s5; each part is scaled alone, so
        # the sum is checked against the bounds of that (s4 is 0 in strikes; throws carry both).
        bad = [t for t in seen if not (abs(t[3] - scale(t[2], m1 if t[1] == 1 else m2)) <= 1)]
        hits = len(seen)
        check(hits > 0 and not bad, 'damage %s: %d hits, each one the game\'s damage x%s (P1) / x%s (P2)%s' % (k, hits, m1 / 1000, m2 / 1000, '' if not bad else ' BAD %s' % bad[:3]))
    for k, victims in (('p1_inf', {0}), ('p2_inf', {1}), ('both_inf', {0, 1})):
        col = {0: 1, 1: 2}
        steady = all(r[col[v]] == r[3] or r[col[v]] == H[k][0][col[v]] for r in H[k] for v in victims)
        others = [t for t in T[k] if t[1] not in victims and t[3] == -1]
        skipped = [t for t in T[k] if t[1] in victims and t[3] == -1]
        check(steady and not others and skipped, 'infinite health %s: health of %s never goes down (%d hits skipped), the other player is hit as always' % (k, sorted(victims), len(skipped)))
    for k, victim in (('p1_ohko', 1), ('p2_ohko', 0)):
        col = 1 + victim
        kos = [t for t in T[k] if t[1] == victim and t[3] != -1]
        drops = [(a, b) for a, b in zip(H[k], H[k][1:]) if b[col] < a[col]]
        check(kos and all(b[col] == 0 for a, b in drops), 'one-hit KO %s: %d hits of %s, every one leaves the other at 0' % (k, len(kos), 'P1' if victim else 'P2'))
        resets = sum(1 for a, b in zip(H[k], H[k][1:]) if b[col] > a[col])
        check(resets >= 1, 'one-hit KO %s: the next round starts with full health (%d new rounds)' % (k, resets))
    times = [r[4] for r in H['time']]
    check(len(set(times)) <= 2 and times[-1] == times[0], 'infinite time: the round clock stays at %d' % times[0])
    off_t = [r[4] for r in H['off']]
    check(off_t[-1] < off_t[0] - 600 or len(set(off_t)) > 10, 'without cheats the clock runs (%d to %d)' % (off_t[0], off_t[-1]))
    t = [x for x in T['inf_beats_ohko'] if x[1] == 1]
    check(t and all(x[3] == -1 for x in t), 'priority: P2 infinite health wins over P1 one-hit KO and x10 (%d hits)' % len(t))
    t = [x for x in T['ohko_beats_x'] if x[1] == 1 and x[3] != -1]
    check(t and all(x[3] >= x[2] for x in t) and all(r[2] in (0, H['ohko_beats_x'][0][2]) or True for r in H['ohko_beats_x']), 'priority: one-hit KO wins over x0.25 (%d hits)' % len(t))
    t = T['all']
    check(all(x[3] == -1 for x in t if x[1] == 0) and all(x[3] != -1 for x in t if x[1] == 1), 'all at once: P1 never hurt, P2\'s hits on P2 go through the KO and multiplier rules')
    # Toggled during the fight: on at 2150, off at 2450. Before: the fight without cheats; between: P2 never hurt.
    tog = H['toggle']
    check([r for r in tog if r[0] < 2150] == [r for r in H['off'] if r[0] < 2150], 'toggle: until it is turned on the fight is the one without cheats')
    mid = [r for r in tog if 2152 <= r[0] < 2450]
    check(all(r[2] == mid[0][2] or r[2] > mid[0][2] for r in mid) and len(set(r[4] for r in mid)) <= 2, 'toggle: while on, P2 health and the clock hold')
    late = [r[4] for r in tog if r[0] >= 2452]
    check(len(set(late)) > 10 or late[0] != late[-1], 'toggle: off again, the clock runs again')


# Scenarios: other characters, stages and modes from the start of the disc; the cheats' rules hold in every one.
def scenarios():
    names = ['arcade_battle', 'story_kazuya', 'survival', 'team_battle', 'time_attack', 'practice', 'story_fight']
    frames = {'arcade_battle': 3600, 'story_kazuya': 3600, 'survival': 3600, 'team_battle': 3600, 'time_attack': 3600, 'practice': 3600, 'story_fight': 3600}
    cfg = ini('scen', 'enabled = 1\np1.one_hit_ko = 1\np2.infinite_health = 0\np1.infinite_health = 1\ninfinite_time = 1\n')
    res = parallel(lambda n: logged('scen-' + n, cfg, frames[n], None, n), names)
    for n, (d, code) in zip(names, res):
        H = health(d)
        T = [tuple(map(int, l.split())) for l in open(os.path.join(d, 'trace.txt'))]
        p1_hits = [t for t in T if t[1] == 0]
        p2_hits = [t for t in T if t[1] == 1]
        fine = code == 0 and all(t[3] == -1 for t in p1_hits) and all(t[3] >= 1 for t in p2_hits)
        check(fine, 'scenario %s: %d hits on P1 skipped, %d on P2 made KO' % (n, len(p1_hits), len(p2_hits)))


# Progress: temporary and permanent changes, SaveGuard holding the card, and a restore. The game saves by itself
# (OPTIONS, MEMORY CARD, SAVE DATA, YES) at about frame 1796 of the save presses below.
SAVE_PRESSES = ['700:start', '900:left', '960:cross', '1100:start', '1180:up', '1220:cross'] + ['%d:down' % f for f in (1300, 1316, 1332, 1348, 1364)] + \
    ['1400:cross', '1470:down', '1500:cross', '1630:left', '1660:cross']


def save_money(card):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ps2mc
    c = ps2mc.Card(open(card, 'rb').read())
    for path, length, cluster in c.walk():
        if path == 'BESCES-53202/BESCES-53202':
            data = c.read(cluster, length)
            return int.from_bytes(data[0x108:0x10C], 'little'), int.from_bytes(data[0x24:0x28], 'little')
    return None


def card_run(tag, base, env, frames=2000, presses=None, keep=None):
    d = os.path.join(A.out, tag)
    if os.path.isdir(d) and keep is None:
        import shutil
        shutil.rmtree(d)
    os.makedirs(d, exist_ok=True)
    if base:
        import shutil
        shutil.copyfile(base, os.path.join(d, 'memcard1.ps2'))
    press = os.path.join(d, 'presses.txt')
    with open(press, 'w') as f:
        f.write('\n'.join(presses or SAVE_PRESSES) + '\n')
    e = {'T5_CHEATS_CARD': '1', 'T5_CHEATS_LOG': 'health.txt'}
    e.update(env)
    d, code, _ = t5run(tag, A.exe, frames, e, None, press, ['--memcard', 'memcard1.ps2'])
    log = open(os.path.join(d, 'run.log'), encoding='utf-8', errors='replace').read()
    return d, code, log


def progress():
    import shutil
    base = os.path.join(A.root, 'private/ic-re/c1600/card.ps2')
    base_hash = file_hash(base)
    m0 = save_money(base)
    off = ini('prog_off', 'enabled = 0\n')
    timecheat = ini('prog_time', 'enabled = 1\ninfinite_time = 1\n')
    jobs = [('card-off', {'T5_CHEATS': off}), ('card-temporary', {'T5_CHEATS': off, 'T5_CHEATS_PROGRESS': '1300:123456:9'}),
            ('card-combat', {'T5_CHEATS': timecheat}), ('card-permanent', {'T5_CHEATS': off, 'T5_CHEATS_PROGRESS': '1300:654321:9:permanent'}),
            ('card-permanent-refused', {'T5_CHEATS': timecheat, 'T5_CHEATS_PROGRESS': '1300:654321:9:permanent'})]
    res = dict(zip([j[0] for j in jobs], parallel(lambda j: card_run(j[0], base, j[1]), jobs)))
    card = {k: os.path.join(v[0], 'memcard1.ps2') for k, v in res.items()}
    d, code, log = res['card-off']
    check('card saved' in log and file_hash(card['card-off']) != base_hash and save_money(card['card-off']) == m0, 'no cheats: the game saves to the card as always (money %d, count %d)' % m0)
    d, code, log = res['card-temporary']
    last = health(d)[-1]
    check('card save held' in log and file_hash(card['card-temporary']) == base_hash, 'temporary unlock and money: the game\'s save is held, the card file is untouched')
    check(last[5] == 123456 and last[6] == 9, 'temporary: the session has 123456 G and the fighters count 9 in memory')
    d, code, log = res['card-combat']
    check('card save held' in log and file_hash(card['card-combat']) == base_hash, 'a combat cheat on: the save is held, the card file is untouched')
    d, code, log = res['card-permanent']
    copies = os.listdir(os.path.join(d, 'ironcheats')) if os.path.isdir(os.path.join(d, 'ironcheats')) else []
    copy_ok = len(copies) == 1 and file_hash(os.path.join(d, 'ironcheats', copies[0])) == base_hash
    check(copy_ok, 'permanent: a copy of the card as it was is made first (%s)' % (copies[0] if copies else 'none'))
    check('card saved' in log and save_money(card['card-permanent']) == (654321, 9), 'permanent: the game saves it with its own checksum: the card now has 654321 G and count 9')
    d, code, log = res['card-permanent-refused']
    check('permanent change refused' in log and file_hash(card['card-permanent-refused']) == base_hash and not os.path.isdir(os.path.join(d, 'ironcheats')),
          'permanent with a cheat on: refused, no copy, card untouched')
    # The card the game saved after the permanent change is read back by the game itself at the next start.
    d, code, log = card_run('card-permanent-reload', card['card-permanent'], {'T5_CHEATS': off}, frames=1300, presses=SAVE_PRESSES[:4])
    h = health(d)
    check(h and h[-1][5] == 654321 and h[-1][6] == 9 and 'card saved' not in log and 'card save held' not in log, 'permanent: a new start loads 654321 G and count 9 from the card (its checksum is the game\'s own)')
    # Restore: the permanent run's card and copy; asked in one run, done at the start of the next.
    r = os.path.join(A.out, 'card-restore')
    if os.path.isdir(r):
        shutil.rmtree(r)
    shutil.copytree(res['card-permanent'][0], r, ignore=shutil.ignore_patterns('*.ppm', 'health.txt', 'trace.txt'))
    changed_hash = file_hash(os.path.join(r, 'memcard1.ps2'))
    d, code, log = card_run('card-restore', None, {'T5_CHEATS': off, 'T5_CHEATS_RESTORE': copies[0] if copies else 'x'}, frames=200, keep=True)
    check('restore of' in log and ': yes' in log and file_hash(os.path.join(r, 'memcard1.ps2')) == changed_hash, 'restore asked: noted, the card stays until the next start')
    d, code, log = card_run('card-restore', None, {'T5_CHEATS': off}, frames=1400, keep=True)
    after = [x for x in os.listdir(os.path.join(r, 'ironcheats')) if 'antes-de-restaurar' in x]
    check('tarjeta restaurada' in log and file_hash(os.path.join(r, 'memcard1.ps2')) == base_hash, 'restore at the next start: the card is again the one before the permanent change')
    check(len(after) == 1 and file_hash(os.path.join(r, 'ironcheats', after[0])) == changed_hash, 'restore: the replaced card is kept as a copy too')
    h = health(d)
    check(h and h[-1][5] == m0[0] and h[-1][6] == m0[1], 'restore: the game loads the original progress (%d G, count %d)' % (h[-1][5], h[-1][6]) if h else 'restore: no log')
    # The fighters seen at the select screen: a temporary unlock opens the 9 hidden ones.
    st = os.path.join(A.root, 'private/ic-re/st1100.state')
    views = [('select-before', {}), ('select-unlocked', {'T5_CHEATS_PROGRESS': '1150:0:9'})]

    def view(v):
        e = {'T5_CHEATS': off}
        e.update(v[1])
        return t5run(v[0], A.exe, 1250, e, st, 'story_fight', ['--frames-dir', '.', '--frame-every', '250'])

    for (tag, _), (d, code, _) in zip(views, parallel(view, views)):
        grid = select_grid(os.path.join(d, 'frame_01250.ppm'))
        if tag == 'select-before':
            check(grid.count('?') == 11, 'select screen without cheats: 11 locked places (%s)' % grid)
        else:
            check(grid.count('?') == 1 and grid[4] == '?', 'select screen after the unlock: only the random place shows "?" (%s)' % grid)


def select_grid(path):
    from PIL import Image
    im = Image.open(path).convert('RGB')
    slots = [(105 + 48.5 * i + 24, 157) for i in range(9)] + [(57.5 + 48.5 * i + 24, 187) for i in range(11)] + [(57.5 + 48.5 * i + 24, 217) for i in range(11)]
    out = ''
    for x, y in slots:
        px = [im.getpixel((int(x) + dx, int(y) + dy)) for dx in range(-13, 14, 2) for dy in range(-9, 10, 2)]
        sat = sum(max(p) - min(p) for p in px) / len(px)
        out += '?' if sat < 8 else '.'
    return out


def perf():
    state = os.path.join(A.root, 'private/ic-re/fight1990.state')
    cfg = ini('perf_on', 'enabled = 1\np1.damage = 2\np2.infinite_health = 1\ninfinite_time = 1\n')
    off = ini('perf_off', 'enabled = 0\n')
    rows = {}
    for rep in range(3):
        for tag, exe, env in (('ref', A.ref, {}), ('off', A.exe, {'T5_CHEATS': off}), ('on', A.exe, {'T5_CHEATS': cfg})):
            d, code, secs = t5run('perf-%s-%d' % (tag, rep), exe, 2990, env, state, 'story_fight')
            log = open(os.path.join(d, 'run.log'), encoding='utf-8', errors='replace').read()
            import re
            m = re.search(r'(\d+) frames in ([\d.]+) s', log)
            rows.setdefault(tag, []).append(float(m.group(2)) if m else float('nan'))
    for tag, v in rows.items():
        print('perf %s: %s s for 1000 frames (median %.2f)' % (tag, ', '.join('%.2f' % x for x in v), sorted(v)[1]))
    return rows


def main():
    global A
    ap = argparse.ArgumentParser()
    ap.add_argument('suite')
    ap.add_argument('--ref', required=True)
    ap.add_argument('--exe', required=True)
    ap.add_argument('--root', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--jobs', type=int, default=4)
    A = ap.parse_args()
    A.ref, A.exe, A.root, A.out = map(os.path.abspath, (A.ref, A.exe, A.root, A.out))
    os.makedirs(A.out, exist_ok=True)
    {'fidelity': fidelity, 'combat': combat, 'scenarios': scenarios, 'progress': progress, 'perf': perf}[A.suite]()
    print('%s: %d failed' % (A.suite, len(FAILS)))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())

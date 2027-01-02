#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026-2027 Tekken 5 Native Recomp contributors
"""readme_art.py [<name>...]: draws the pictures of the READMEs in docs/assets/readme. Nothing of any game is in them."""
import math
import pathlib
import random
import sys

from iron_art import AMBER, GLOW, STEEL, Art, Iso, n, pts, width

OUT = pathlib.Path(__file__).resolve().parents[2] / "docs" / "assets" / "readme"
DRAW = {}


def art(name):
    def keep(f):
        DRAW[name] = f
        return f
    return keep


def dots(a, points, r=5, color="glow"):
    for x, y in points:
        a.pad(x, y, r, color)


@art("native-recomp-header")
def header():
    a = Art(1280, 590, "Tekken 5 Native Recomp", 11)
    a.halo(640, 470, 620, 210, .55)
    a.text("TEKKEN 5", 640, 54, 92, "silver", anchor="middle")
    a.text("NATIVE RECOMP", 640, 172, 54, "glow", anchor="middle", gap=3)
    a.add(f'<path d="M120 199H300M980 199H1160" stroke="{STEEL["edge"]}" stroke-width="2"/><path d="M240 199H300M980 199H1040" stroke="{GLOW["main"]}" stroke-width="4"/>')
    # Left: a console of no make, its lid open and its disc.
    i = Iso(215, 398, 1)
    a.shade(i, -92, -72, 208, 168)
    a.box(i, -90, -75, 0, 180, 150, 26, "dark")
    a.box(i, -90, -75, 30, 180, 150, 20, "steel")
    for k in range(7):
        x, y = i.at(-70 + k * 11, 75, 44)
        a.add(f'<path d="M{n(x)} {n(y)}v10" stroke="#1a2530" stroke-width="4"/>')
    x, y = i.at(46, 75, 42)
    a.pad(x, y + 2, 4)
    a.disc(i, -2, -4, 56, 62)
    # The code leaves it in blocks and goes through the engine.
    rnd = random.Random(4)
    for row in range(5):
        y = 396 + row * 22
        x = 352
        while x < 500:
            w = rnd.choice((8, 14, 22, 34))
            o = .25 + .6 * (x - 352) / 150
            a.add(f'<rect x="{x}" y="{y}" width="{w}" height="9" fill="{STEEL["silver"] if rnd.random() < .6 else GLOW["main"]}" opacity="{o:.2f}"/>')
            x += w + 7
    for row in range(5):
        a.trace(f"M512 {400 + row * 22}H606", 2, o=.9)
        y = 400 + row * 19
        a.trace(f"M660 {y}H{800 + row * 9}L{812 + row * 9} {y - 12}H926", 2.4)
    a.halo(640, 450, 190, 130, .9)
    a.chip(Iso(640, 364, 1), 0, 0, 0, 142, "NR", 22)
    # Right: the same program in a window of today, beside its computer.
    j = Iso(1046, 434, 1)
    a.shade(j, -95, -40, 200, 112)
    a.box(j, 36, -98, 0, 62, 96, 142, "dark")
    for k in range(3):
        x, y = j.at(98, -76 + k * 27, 0)
        a.add(f'<path d="M{n(x)} {n(y - 124)}v104" stroke="{GLOW["main"]}" stroke-width="5" opacity="{.35 + .25 * k}"/>')
    g = a.screen(j, -112, 22, 0, 168, 104)
    a.add(f'<g transform="{g}"><rect x="10" y="9" width="134" height="72" fill="{GLOW["deep"]}" stroke="{GLOW["main"]}" stroke-width="2"/><rect x="10" y="9" width="134" height="13" fill="{GLOW["main"]}"/><path d="M126 15.500h12" stroke="#fff" stroke-width="3"/><path d="M62 34L96 51.500L62 69Z" fill="{STEEL["white"]}"/></g>')
    return a


@art("dual-edition")
def dual():
    a = Art(1200, 400, "Dual Edition: PAL and NTSC-U", 21)
    a.name(["DUAL", "EDITION"], cap=68, tags=("PAL", "NTSC-U"), tag=30)
    a.halo(960, 230, 270, 190, .8)
    for y, tint, name, code in ((112, "silver", "PAL", "SCES-53202"), (286, "glow", "NTSC-U", "SLUS-21059")):
        i = Iso(618, y, 1)
        a.disc(i, 0, 0, 0, 74, tint=tint)
        a.text(name, 740, y - 50, 26, "silver" if tint == "silver" else "glow")
        a.text(code, 740, y - 14, 15, STEEL["soft"], shadow=False)
    a.trace("M716 138H844L890 184", 4)
    a.trace("M716 312H876L926 262", 4)
    for p in ((744, 138), (776, 138), (744, 312), (776, 312)):
        a.pad(*p, 5)
    i = Iso(994, 176, 1)
    a.shade(i, -70, -66, 196, 192, -14)
    a.box(i, -72, -72, -14, 190, 190, 14, "dark")
    for k in (0, 1):
        a.box(i, -56 + 84 * k, -52, 0, 74, 150, 26, "steel" if k == 0 else "glow")
        x = -56 + 84 * k
        a.text("PAL" if k == 0 else "US", 0, 0, 30, "#1b2733" if k == 0 else GLOW["dark"], shadow=False, transform=i.flat(x + 8, 78, 26).replace("matrix(0.866 0.500 -0.866 0.500", "matrix(0.866 -0.500 0.866 0.500"))
    return a


@art("ironcheats")
def cheats():
    a = Art(1200, 400, "IronCheats", 31)
    a.name(["IRON", "CHEATS"], cap=68)
    a.halo(1010, 205, 210, 190, .8)
    a.panel(520, 62, 360, 276, 22)
    a.add(f'<path d="M542 104H858" stroke="{STEEL["edge"]}" stroke-width="2"/>')
    for k in range(3):
        a.add(f'<circle cx="{556 + k * 20}" cy="84" r="5" fill="{(GLOW["main"], STEEL["soft"], STEEL["edge"])[k]}"/>')
    for k, (on, icon) in enumerate(((True, "M0 -5C-5 -15 -19 -11 -17 1C-15 11 -5 15 0 21C5 15 15 11 17 1C19 -11 5 -15 0 -5Z"), (True, "M4 -19L-13 4H-1L-5 21L14 -5H2Z"), (False, "M-12 -18H12M-12 20H12M-9 -18C-9 -3 9 4 9 20M9 -18C9 -3 -9 4 -9 20"))):
        y = 140 + k * 48
        c = GLOW["light"] if on else STEEL["soft"]
        a.add(f'<path d="{icon}" transform="translate(566 {y}) scale(.86)" fill="{"none" if k == 2 else c}" stroke="{c}" stroke-width="{3.500 if k == 2 else 0}"/>')
        a.toggle(604, y - 14, on)
    for k, (v, on) in enumerate(((.72, True), (.38, False))):
        a.slider(692, 140 + k * 48, 160, v, on)
    a.text("P1", 692, 222, 18, GLOW["light"], shadow=False)
    a.text("P2", 760, 222, 18, STEEL["soft"], shadow=False)
    for k in range(10):
        a.add(f'<rect x="{556 + k * 30}" y="278" width="20" height="32" fill="{GLOW["main"] if k < 7 else "#111a23"}" opacity="{.35 + .09 * k if k < 7 else 1:.2f}" stroke="{STEEL["edge"]}" stroke-width="1"/>')
    a.trace("M880 200H908", 4)
    a.shield(1018, 58, 232)
    a.card(1018 - 46 * 1.08, 130, 1.08)
    return a


@art("ironnet")
def net():
    a = Art(1200, 400, "IronNet", 41)
    a.name(["IRON", "NET"], cap=76)
    a.halo(800, 215, 400, 190, .75)
    l, r = Iso(560, 236, 1), Iso(1060, 236, 1)
    for i, x in ((l, 0), (r, 1)):
        a.shade(i, -80, -30, 180, 96)
        if x == 0:
            g = a.screen(i, -70, 20, 0, 160, 104)
            cx, cy = 70, 42
        else:
            g = a.screen(i, 20, -84, 0, 160, 104, "y")
            cx, cy = 70, 42
        a.add(f'<g transform="{g}"><path d="M8 {cy + 34}H138" stroke="{GLOW["mid"]}" stroke-width="2"/><path d="M{cx - 44} {cy + 30}V{cy - 4}L{cx - 34} {cy - 14}L{cx - 24} {cy - 4}V{cy + 30}Z" fill="{GLOW["main"]}"/><path d="M{cx + 24} {cy + 30}V{cy - 4}L{cx + 34} {cy - 14}L{cx + 44} {cy - 4}V{cy + 30}Z" fill="{STEEL["silver"]}"/><path d="M14 10H62M78 10H126" stroke="{GLOW["light"]}" stroke-width="6"/></g>')
    # Buttons travel both ways, and both keep the same time.
    a.trace("M664 168H742L770 140H850L878 168H960", 4)
    a.trace("M664 262H742L770 290H850L878 262H960", 4, "silver")
    for k, x in enumerate((690, 786, 826, 900, 934)):
        y = 140 if 770 <= x <= 850 else 168
        a.add(f'<path d="M{x - 9} {y - 11}H{x + 5}L{x + 15} {y}L{x + 5} {y + 11}H{x - 9}Z" fill="{GLOW["light"]}" stroke="#05080b"/>')
    for k, x in enumerate((690, 724, 794, 834, 912)):
        y = 290 if 770 <= x <= 850 else 262
        a.add(f'<path d="M{x + 9} {y - 11}H{x - 5}L{x - 15} {y}L{x - 5} {y + 11}H{x + 9}Z" fill="{STEEL["silver"]}" stroke="#05080b"/>')
    a.clock(810, 215, 48, 60, 300)
    return a


@art("ironnet-sync")
def sync():
    a = Art(1200, 470, "Delay, Rollback and Adaptive", 43)
    rows = (("DELAY", 62), ("ROLLBACK", 194), ("ADAPTIVE", 326))
    for name, y in rows:
        a.panel(44, y, 1112, 112, 18, "#0c131aCC")
        a.text(name, 72, y + 41, 29, "glow" if name == "DELAY" else "silver")
    cell = lambda x, y, w, fill, edge, o=1: a.add(f'<rect x="{x}" y="{y}" width="{w}" height="38" fill="{fill}" stroke="{edge}" stroke-width="2" opacity="{o}"/>')
    full, late = GLOW["mid"], AMBER
    # Delay: every frame waits for the other's button, which arrives before it is needed.
    y = 62
    for k in range(9):
        x = 372 + k * 80
        a.add(f'<path d="M{x + 8} {y + 24}L{x + 56} {y + 50}" stroke="{GLOW["light"]}" stroke-width="2.5"/><circle cx="{x + 8}" cy="{y + 24}" r="5.500" fill="{GLOW["light"]}"/>')
        cell(x + 34, y + 54, 68, full, GLOW["light"])
    # Rollback: it goes on; a late button makes it go back and repeat.
    y = 194
    for k in range(9):
        x = 372 + k * 80
        cell(x + 34, y + 54, 68, AMBER if k in (4, 5) else full, "#ffe3b5" if k in (4, 5) else GLOW["light"])
    a.add(f'<path d="M{372 + 6 * 80 + 24} {y + 48}C{372 + 5.500 * 80 + 34} {y + 14} {372 + 4.500 * 80 + 34} {y + 14} {372 + 4 * 80 + 50} {y + 44}" fill="none" stroke="{AMBER}" stroke-width="4"/><path d="M{372 + 4 * 80 + 38} {y + 34}L{372 + 4 * 80 + 48} {y + 50}L{372 + 4 * 80 + 62} {y + 36}" fill="none" stroke="{AMBER}" stroke-width="4"/><circle cx="{372 + 6 * 80 + 24}" cy="{y + 46}" r="6" fill="{AMBER}"/>')
    # Adaptive: the method is chosen between two fights only.
    y = 326
    for g, (x, count, kind) in enumerate(((406, 3, 0), (686, 3, 1), (966, 2, 0))):
        for k in range(count):
            cell(x + k * 74, y + 54, 62, full, GLOW["light"])
            if kind and k == 1:
                cell(x + k * 74, y + 54, 62, AMBER, "#ffe3b5")
        if g:
            cx = x - 35
            a.add(f'<path d="M{cx} {y + 18}V{y + 100}" stroke="{STEEL["soft"]}" stroke-width="2" stroke-dasharray="5 5"/><path d="M{cx} {y + 58}l14 15l-14 15l-14 -15Z" fill="{STEEL["silver"]}" stroke="#05080b"/>')
        w = count * 74 - 12
        a.add(f'<path d="M{x} {y + 40}v-10h{w}v10" fill="none" stroke="{AMBER if kind else GLOW["main"]}" stroke-width="3"/>')
    return a


@art("integrated-launcher")
def launcher():
    a = Art(1200, 400, "Integrated launcher", 51)
    a.name(["INTEGRATED", "LAUNCHER"], cap=54)
    cx, cy = 862, 200
    a.halo(cx, cy, 330, 210, .85)
    icons = [  # one for each thing it keeps together
        f'<circle r="20" fill="none" stroke="#c3ced8" stroke-width="4"/><circle r="6" fill="{GLOW["main"]}"/>',
        f'<rect x="-22" y="-16" width="44" height="28" fill="none" stroke="#c3ced8" stroke-width="4"/><path d="M-10 20H10" stroke="{GLOW["main"]}" stroke-width="5"/>',
        f'<path d="M-20 12A22 22 0 1 1 20 12" fill="none" stroke="#c3ced8" stroke-width="4"/><path d="M0 4L12 -10" stroke="{GLOW["main"]}" stroke-width="5"/>',
        f'<path d="M0 -21L19 -14V3C19 13 9 19 0 23C-9 19 -19 13 -19 3V-14Z" fill="none" stroke="#c3ced8" stroke-width="4"/><path d="M-8 1L-2 7L9 -6" fill="none" stroke="{GLOW["main"]}" stroke-width="5"/>',
        f'<circle cx="-16" cy="12" r="6" fill="{GLOW["main"]}"/><circle cx="16" cy="12" r="6" fill="{GLOW["main"]}"/><circle cy="-15" r="6" fill="{GLOW["main"]}"/><path d="M-12 5L-4 -9M12 5L4 -9M-9 12H9" stroke="#c3ced8" stroke-width="4"/>',
        f'<path d="M-15 -20H15V20H-15Z" fill="none" stroke="#c3ced8" stroke-width="4"/><path d="M-7 -10H7" stroke="{GLOW["main"]}" stroke-width="6"/><path d="M-7 20V10M0 20V10M7 20V10" stroke="#c3ced8" stroke-width="3"/>',
        f'<path d="M-18 5A19 19 0 1 1 -8 17" fill="none" stroke="#c3ced8" stroke-width="4"/><path d="M-27 -1L-18 9L-8 -2" fill="none" stroke="{GLOW["main"]}" stroke-width="5"/>',
        f'<path d="M-21 -11H21M-21 0H21M-21 11H21" stroke="#c3ced8" stroke-width="4"/><path d="M-10 -17V-5M8 -6V6M-3 5V17" stroke="{GLOW["main"]}" stroke-width="7"/>']
    places = [(-224, -106), (-96, -126), (96, -126), (224, -106), (224, 106), (96, 126), (-96, 126), (-224, 106)]
    for dx, dy in places:
        kx = cx + dx * .42
        a.trace(f"M{n(cx + dx)} {n(cy + dy)}V{n(cy + dy * .55)}L{n(kx)} {n(cy + dy * .2)}", 2.6)
    for (dx, dy), icon in zip(places, icons):
        a.panel(cx + dx - 42, cy + dy - 36, 84, 72, 14, "url(#dt)", STEEL["soft"], 2)
        a.add(f'<g transform="translate({cx + dx} {cy + dy}) scale(1.05)">{icon}</g>')
    # The middle: one button.
    a.add(f'<path d="M{cx - 118} {cy}L{cx - 78} {cy - 62}H{cx + 78}L{cx + 118} {cy}L{cx + 78} {cy + 62}H{cx - 78}Z" fill="url(#l)" stroke="#e8f0f7" stroke-width="2"/><path d="M{cx - 100} {cy}L{cx - 68} {cy - 49}H{cx + 68}L{cx + 100} {cy}L{cx + 68} {cy + 49}H{cx - 68}Z" fill="url(#g2)" stroke="{GLOW["main"]}" stroke-width="4"/><path d="M{cx - 20} {cy - 30}L{cx + 34} {cy}L{cx - 20} {cy + 30}Z" fill="{STEEL["white"]}"/>')
    return a


@art("original-content")
def content():
    a = Art(1200, 360, "Original content", 61)
    a.name(["ORIGINAL", "CONTENT"], cap=56)
    a.halo(850, 215, 360, 170, .8)
    a.add(f'<path d="M500 318H1150L1130 336H480Z" fill="#03060a" opacity=".5"/><path d="M512 292H1138L1154 316H496Z" fill="url(#dt)" stroke="{STEEL["edge"]}" stroke-width="1.5"/><path d="M496 316H1154V326H496Z" fill="#0b1118"/>')
    a.trace("M526 305H1124", 3)
    marks = (("1", 560, 62), ("2", 664, 62), ("3", 768, 62), ("5", 900, 90), ("DW", 1050, 78))
    for m, x, r in marks:  # capsules of glass: what is in them is kept as it was
        h, main = (196, True) if m == "5" else (150, False)
        w = r * 1.18
        top, low = 296 - h, 292
        a.add(f'<ellipse cx="{x}" cy="{low}" rx="{n(w / 2 + 9)}" ry="12" fill="url(#l)" stroke="#dbe6ef" stroke-width="1.2"/><path d="M{n(x - w / 2)} {top + 18}V{low - 2}A{n(w / 2)} 9 0 0 0 {n(x + w / 2)} {low - 2}V{top + 18}A{n(w / 2)} {n(w * .42)} 0 0 0 {n(x - w / 2)} {top + 18}Z" fill="{GLOW["main"]}" fill-opacity=".13" stroke="{GLOW["light"]}" stroke-width="2"/>')
        k = r * .62
        cy = (top + low) / 2 + 8
        hexa = pts([(x + k * math.cos(math.radians(d)), cy + k * math.sin(math.radians(d))) for d in range(30, 390, 60)])
        a.add(f'<polygon points="{hexa}" fill="{"url(#bt)" if main else "url(#t)"}" stroke="#05080b" stroke-width="2"/>')
        cap = k * (.95 if len(m) == 1 else .58)
        a.text(m, x, cy - cap / 2, cap, GLOW["dark"] if main else "#1b2733", anchor="middle", shadow=False)
        a.add(f'<path d="M{n(x - w * .36)} {top + 26}V{low - 26}" stroke="#fff" stroke-width="{n(w * .07)}" opacity=".35" stroke-linecap="round"/><path d="M{n(x - w * .5 - 3)} {top + 20}H{n(x + w * .5 + 3)}" stroke="{STEEL["silver"]}" stroke-width="5"/>')
    return a


@art("native-recomp-engine")
def engine():
    a = Art(1200, 560, "Native Recomp Engine", 71)
    a.text("NATIVE RECOMP ENGINE", 600, 44, 42, "silver", anchor="middle")
    a.halo(880, 330, 300, 230, .8)
    src = (("EE", 134), ("VU0", 232), ("VU1", 330), ("SYSTEM", 428))
    for name, y in src:
        a.panel(54, y, 190, 72, 14, "url(#dt)", STEEL["silver"], 2)
        a.text(name, 149, y + 23, 26, "silver", anchor="middle")
    routes = (("RECOMPILED", 158, 104, "glow"), ("HLE", 300, 70, "silver"), ("INTERPRETER", 408, 70, "amber"))
    a.trace("M244 170H340L366 196H430", 5)
    a.trace("M244 262H334L372 224H430", 5)
    a.trace("M244 358H322L384 240", 5)
    a.trace("M384 240H430", 5)
    a.trace("M288 282V484", 2.2, "amber", dash="9 7")
    a.trace("M244 446H346L386 406V352L404 334H430", 3.5, "silver")
    a.trace("M244 282H288", 2.2, "amber", dash="9 7")
    a.trace("M244 380H288", 2.2, "amber", dash="9 7")
    a.trace("M244 484H288", 2.2, "amber", dash="9 7")
    a.trace("M288 464H430", 2.2, "amber", dash="9 7")
    dots(a, ((288, 282), (288, 380), (288, 464), (288, 484)), 4.5, "amber")
    for name, y, h, c in routes:
        edge = {"glow": GLOW["main"], "silver": STEEL["silver"], "amber": AMBER}[c]
        a.panel(430, y, 290, h, 16, "url(#g2)" if c == "glow" else "url(#g)", edge, 3)
        a.text(name, 575, y + (h - 25) / 2, 25, {"glow": "glow", "silver": "silver", "amber": AMBER}[c], anchor="middle")
    a.trace("M720 210H790L822 242V262", 6)
    a.trace("M720 335H796", 3.5, "silver")
    a.trace("M720 443H790L822 411V394", 2.4, "amber", dash="9 7")
    a.chip(Iso(900, 226, 1), 0, 0, 0, 176, "NR", 26)
    a.trace("M1006 328H1078", 6)
    a.add(f'<path d="M1070 306L1098 328L1070 350" fill="none" stroke="{GLOW["light"]}" stroke-width="7"/>')
    a.add(f'<rect x="1106" y="278" width="58" height="100" fill="url(#g2)" stroke="{STEEL["silver"]}" stroke-width="3"/><path d="M1122 306L1152 328L1122 350Z" fill="{STEEL["white"]}"/>')
    return a


@art("irongs")
def irongs():
    a = Art(1200, 360, "IronGS", 81)
    a.name(["IRONGS"], cap=80)
    a.halo(740, 190, 210, 170, .9)
    for y, t in ((78, "DIRECTX 11"), (180, "DIRECTX 12"), (282, "VULKAN")):
        a.trace(f"M800 180H850L{850 + abs(y - 180) * .5:g} {y}H930" if y != 180 else "M800 180H930", 5)
        a.panel(930, y - 33, 214, 66, 14, "url(#g2)", GLOW["main"], 2.5)
        a.text(t, 1037, y - 11, 22, "silver", anchor="middle")
    hexa = lambda r, o=0: pts([(740 + r * math.cos(math.radians(d + o)), 180 + r * math.sin(math.radians(d + o))) for d in range(30, 390, 60)])
    a.add(f'<polygon points="{hexa(122)}" fill="none" stroke="{GLOW["main"]}" stroke-width="2" stroke-dasharray="26 12"/><polygon points="{hexa(104)}" fill="url(#l)" stroke="#e8f0f7" stroke-width="2"/><polygon points="{hexa(86)}" fill="url(#g2)" stroke="{GLOW["main"]}" stroke-width="4"/>')
    c = [(740 + 54 * math.cos(math.radians(d)), 180 + 54 * math.sin(math.radians(d))) for d in range(-90, 270, 60)]
    o = (740, 180)
    a.add(f'<polygon points="{pts([c[0], c[1], o, c[5]])}" fill="url(#t)"/><polygon points="{pts([c[5], o, c[3], c[4]])}" fill="{GLOW["mid"]}"/><polygon points="{pts([o, c[1], c[2], c[3]])}" fill="{GLOW["right"]}"/><path d="M{pts([c[5]])}L{pts([o])}L{pts([c[1]])}M{pts([o])}L{pts([c[3]])}" stroke="{GLOW["rim"]}" stroke-width="2.5" fill="none"/>')
    return a


@art("image-scaling")
def scaling():
    a = Art(1200, 360, "Image scaling", 91)
    a.name(["IMAGE", "SCALING"], cap=60)
    a.halo(870, 185, 340, 170, .7)

    def inside(x, y):  # an emblem of our own: a hexagon with a stroke cut in it
        x, y = abs(x), abs(y)
        h = max(x, x * .5 + y * .866)
        if h > .92:
            return 0
        if h > .70:
            return 1
        return 2 if abs(x - y * .0) < .17 and y < .5 or y < .15 and x < .5 else 0
    size = 196
    for step, (x0, count) in enumerate(((506, 10), (722, 24))):
        k = size / count
        a.add(f'<rect x="{x0}" y="82" width="{size}" height="{size}" fill="#09111a"/>')
        a.add('<g shape-rendering="crispEdges">')
        for v in range(count):
            run = None
            for u in range(count + 1):
                if u == count:
                    look = None
                    hits = []
                else:
                    hits = [inside((u + (p + .5) / 3) / count * 2 - 1, (v + (q + .5) / 3) / count * 2 - 1) for p in range(3) for q in range(3)]
                    lit, core = sum(h == 1 for h in hits) / 9, sum(h == 2 for h in hits) / 9
                    look = (GLOW["main"] if lit >= core else STEEL["silver"], round(min(1, lit + core) * 4) / 4) if lit + core > .12 else None
                if run and run[1] != look:
                    a.add(f'<path d="M{n(x0 + run[0] * k)} {n(82 + v * k)}h{n((u - run[0]) * k)}v{n(k)}h-{n((u - run[0]) * k)}Z" fill="{run[1][0]}" opacity="{run[1][1]:g}"/>')
                    run = None
                if look and not run:
                    run = (u, look)
        a.add("</g>")
        a.add(f'<rect x="{x0}" y="82" width="{size}" height="{size}" fill="none" stroke="{STEEL["edge"]}" stroke-width="2.5"/>')
    x0 = 938
    c, r = (x0 + size / 2, 82 + size / 2), size / 2
    hexa = lambda q: pts([(c[0] + r * q * math.cos(math.radians(d)) * 1.1, c[1] + r * q * math.sin(math.radians(d)) * 1.1) for d in range(30, 390, 60)][::-1])
    a.add(f'<rect x="{x0}" y="82" width="{size}" height="{size}" fill="#09111a"/><polygon points="{hexa(.78)}" fill="none" stroke="{GLOW["main"]}" stroke-width="20"/><polygon points="{hexa(.87)}" fill="none" stroke="{GLOW["light"]}" stroke-width="2"/><path d="M{c[0]} {c[1] - r * .5}V{c[1] + r * .5}M{c[0] - r * .5} {c[1]}H{c[0] + r * .5}" stroke="url(#s3)" stroke-width="30"/><path d="M{c[0] - 15} {c[1] - r * .5}h30v{r * .5 - 15}h{r * .5 - 15}v30h-{r * .5 - 15}v{r * .5 - 15}h-30v-{r * .5 - 15}h-{r * .5 - 15}v-30h{r * .5 - 15}Z" fill="{STEEL["silver"]}" stroke="#fff" stroke-width="2"/><rect x="{x0}" y="82" width="{size}" height="{size}" fill="none" stroke="{GLOW["main"]}" stroke-width="4"/>')
    for x in (712, 928):
        a.add(f'<path d="M{x - 5} 168L{x + 7} 180L{x - 5} 192" fill="none" stroke="{GLOW["light"]}" stroke-width="5"/>')
    return a


@art("multi-simd")
def simd():
    a = Art(1200, 360, "Multi-SIMD", 101)
    a.name(["MULTI-", "SIMD"], cap=68)
    a.halo(620, 190, 190, 160, .8)
    a.chip(Iso(600, 100, 1), 0, 0, 0, 158, "CPU", 24)
    for y, t, lanes in ((76, "SSE2", 4), (178, "SSE4.1", 4), (280, "AVX2", 8)):
        a.trace(f"M712 178H752L{752 + abs(y - 178) * .4:g} {y}H826" if y != 178 else "M712 178H826", 5)
        a.text(t, 838, y - 12, 25, "silver")
        for k in range(lanes):
            x = 972 + k * 23
            a.add(f'<path d="M{x} {y - 17}h17v34h-17Z" fill="{GLOW["main"]}" opacity="{.62 + .09 * (k % 4):.2f}" stroke="{GLOW["light"]}" stroke-width="1.4"/>')
    return a


@art("pgo")
def pgo():
    a = Art(1200, 360, "Profile guided optimization", 111)
    a.name(["PGO"], cap=92)
    a.text("PROFILE GUIDED", 66, 262, 19, STEEL["silver"], shadow=False)
    a.text("OPTIMIZATION", 66, 292, 19, STEEL["silver"], shadow=False)
    a.halo(800, 180, 360, 170, .6)
    level = [[180], [110, 250], [66, 146, 214, 294], [96, 180, 264], [180]]
    at = [(500 + i * 138, ys) for i, ys in enumerate(level)]
    hot = [0, 0, 1, 1, 0]
    for i in range(4):
        for p, y in enumerate(at[i][1]):
            for q, z in enumerate(at[i + 1][1]):
                if abs(y - z) > 125:
                    continue
                if not (p == hot[i] and q == hot[i + 1]):
                    a.add(f'<path d="M{at[i][0] + 28} {y}C{at[i][0] + 74} {y} {at[i + 1][0] - 74} {z} {at[i + 1][0] - 28} {z}" fill="none" stroke="{STEEL["edge"]}" stroke-width="2.5"/>')
    for i in range(4):
        y, z = at[i][1][hot[i]], at[i + 1][1][hot[i + 1]]
        a.trace(f"M{at[i][0] + 28} {y}C{at[i][0] + 74} {y} {at[i + 1][0] - 74} {z} {at[i + 1][0] - 28} {z}", 9)
    for i, (x, ys) in enumerate(at):
        for p, y in enumerate(ys):
            on = p == hot[i]
            a.panel(x - 28, y - 20, 56, 40, 10, "url(#bt)" if on else "url(#dt)", GLOW["rim"] if on else STEEL["edge"], 2)
            bars = (30, 20, 26) if on else (22, 14, 0)
            for k, w in enumerate(bars):
                if w:
                    a.add(f'<path d="M{x - 15} {y - 9 + k * 9}h{w}" stroke="{GLOW["dark"] if on else STEEL["soft"]}" stroke-width="4"/>')
    a.add(f'<path d="M1052 212V318H500V216" fill="none" stroke="{GLOW["main"]}" stroke-width="3" stroke-dasharray="10 8"/><path d="M486 232L500 212L514 232" fill="none" stroke="{GLOW["main"]}" stroke-width="5"/>')
    a.trace("M1080 180H1142", 9)
    return a


@art("ironadvisor")
def advisor():
    a = Art(1200, 360, "IronAdvisor", 121)
    a.name(["IRON", "ADVISOR"], cap=62)
    cx, cy, r = 690, 196, 128
    a.halo(cx, cy, 220, 190, .7)
    arc = lambda q, a0, a1: f"M{n(cx + q * math.cos(math.radians(a0)))} {n(cy + q * math.sin(math.radians(a0)))}A{q} {q} 0 {1 if a1 - a0 > 180 else 0} 1 {n(cx + q * math.cos(math.radians(a1)))} {n(cy + q * math.sin(math.radians(a1)))}"
    a.add(f'<circle cx="{cx}" cy="{cy}" r="{r + 16}" fill="url(#l)" stroke="#e8f0f7" stroke-width="2"/><circle cx="{cx}" cy="{cy}" r="{r}" fill="url(#g2)" stroke="#05080b" stroke-width="3"/>')
    for k in range(25):
        d = 150 + k * 10
        u, v = math.cos(math.radians(d)), math.sin(math.radians(d))
        q = 92 if k % 4 == 0 else 100
        a.add(f'<path d="M{n(cx + 112 * u)} {n(cy + 112 * v)}L{n(cx + q * u)} {n(cy + q * v)}" stroke="{GLOW["light"] if k <= 17 else STEEL["edge"]}" stroke-width="{4 if k % 4 == 0 else 2}"/>')
    a.add(f'<path d="{arc(78, 150, 320)}" fill="none" stroke="{GLOW["main"]}" stroke-width="13"/><path d="{arc(78, 322, 390)}" fill="none" stroke="#1b2a38" stroke-width="13"/>')
    u, v = math.cos(math.radians(320)), math.sin(math.radians(320))
    a.add(f'<path d="M{n(cx - 20 * u - 8 * v)} {n(cy - 20 * v + 8 * u)}L{n(cx + 104 * u)} {n(cy + 104 * v)}L{n(cx - 20 * u + 8 * v)} {n(cy - 20 * v - 8 * u)}Z" fill="{STEEL["white"]}" stroke="#05080b"/><circle cx="{cx}" cy="{cy}" r="15" fill="url(#t)" stroke="#05080b" stroke-width="2"/>')
    # What it measured, and the one it recommends.
    for k, (y, w) in enumerate(((94, 150), (180, 232), (266, 186))):
        best = k == 1
        a.trace(f"M836 196H856L868 {y}H884" if not best else f"M836 196H850L862 {y}H884", 3, "glow" if best else "silver", 1 if best else .6)
        a.panel(884, y - 32, 264, 64, 13, "url(#g2)" if best else "url(#g)", GLOW["main"] if best else STEEL["edge"], 4 if best else 2)
        a.add(f'<path d="M902 {y}H{902 + 196}" stroke="#05080b" stroke-width="18"/><path d="M902 {y}H{n(902 + w * .8)}" stroke="{GLOW["main"] if best else STEEL["soft"]}" stroke-width="12"/>')
        if best:
            a.check(1122, y, .85)
    return a


@art("audio-sync")
def audio():
    a = Art(1200, 360, "Audio and synchronisation", 131)
    a.name(["AUDIO", "SYNC"], cap=68)
    a.halo(820, 180, 380, 160, .65)
    a.clock(570, 180, 92, 60, 300)
    a.clock(1052, 180, 92, 60, 300, "silver")
    a.add(f'<path d="M570 62V46H1052V62" fill="none" stroke="{STEEL["soft"]}" stroke-width="3"/><path d="M558 54L570 70L582 54M1040 54L1052 70L1064 54" fill="none" stroke="{STEEL["silver"]}" stroke-width="4"/>')
    wave = "M678 180" + "".join(f"L{678 + k * 3} {n(180 - math.sin(k / 82 * math.tau * 4) * 62 * math.sin(k / 82 * math.pi) ** .6)}" for k in range(1, 82)) + "L944 180"
    a.trace(wave, 5)
    for k in range(9):
        a.add(f'<path d="M{690 + k * 30} 288v{18 if k % 4 else 30}" stroke="{GLOW["main"] if k % 4 == 0 else STEEL["edge"]}" stroke-width="3"/>')
    return a


@art("updates")
def updates():
    a = Art(1200, 360, "Updates and data protection", 141)
    a.name(["SAFE", "UPDATES"], cap=64)
    a.halo(840, 190, 360, 170, .7)
    i = Iso(620, 128, 1)
    a.shade(i, -8, -8, 128, 128)
    a.box(i, 0, 0, 0, 112, 112, 92, "steel")
    a.add(f'<polygon points="{pts([i.at(42, 0, 92), i.at(70, 0, 92), i.at(70, 112, 92), i.at(42, 112, 92)])}" fill="{GLOW["main"]}"/><polygon points="{pts([i.at(42, 112, 92), i.at(70, 112, 92), i.at(70, 112, 44), i.at(42, 112, 44)])}" fill="{GLOW["mid"]}"/>')
    a.add(f'<path d="M620 34V84M598 66L620 90L642 66" fill="none" stroke="{GLOW["light"]}" stroke-width="8"/>')
    a.trace("M734 190H786", 5)
    a.shield(890, 62, 196)
    a.card(890 - 46 * .92, 124, .92)
    a.trace("M994 190H1040", 5)
    cx, cy, r = 1094, 190, 46
    a.add(f'<path d="M{cx - 36} {cy - 29}A{r} {r} 0 1 1 {cx - r} {cy + 6}" fill="none" stroke="url(#s3)" stroke-width="13"/><path d="M{cx - 56} {cy - 50}L{cx - 50} {cy - 12}L{cx - 14} {cy - 24}Z" fill="{STEEL["silver"]}"/><path d="M{cx} {cy - 22}V{cy + 2}L{cx + 16} {cy + 12}" fill="none" stroke="{GLOW["main"]}" stroke-width="6"/>')
    return a


@art("performance")
def performance():
    """Measured figures only: those of the table under it (v1.0.0, main thread, median of a frame)."""
    a = Art(1200, 410, "Main thread work per frame, v1.0.0", 151)
    x0, k = 378, 44.0
    full = 16.67
    a.halo(x0 + 160, 190, 330, 150, .5)
    for name, tag, y, v in (("PAL", "DIRECTX 12 / AVX2", 88, 5.30), ("PAL", "DIRECTX 11 / SSE2", 174, 5.53), ("NTSC-U", "VULKAN / AVX2", 260, 3.86)):
        a.text(name, 62, y, 28, "silver")
        a.text(tag, 62, y + 41, 14, STEEL["soft"], shadow=False)
        a.add(f'<path d="M{x0} {y}H{n(x0 + full * k)}V{y + 50}H{x0}Z" fill="#070c11" stroke="{STEEL["edge"]}" stroke-width="1.5"/><path d="M{x0 + 4} {y + 4}H{n(x0 + v * k)}V{y + 46}H{x0 + 4}Z" fill="url(#bt)"/>')
        a.text(f"{v:.2f}", n_to(x0 + v * k + 16), y + 12, 26, "glow")
    end = x0 + full * k
    a.add(f'<path d="M{n(end)} 70V330" stroke="{AMBER}" stroke-width="4"/>')
    for t in range(0, 17, 4):
        x = x0 + t * k
        a.add(f'<path d="M{n(x)} 324v12" stroke="{STEEL["soft"]}" stroke-width="2"/>')
        a.text(str(t), x, 346, 17, STEEL["soft"], anchor="middle", shadow=False)
    a.text("16.67 MS = 60 HZ", end + 2, 40, 19, AMBER, anchor="end", shadow=False)
    return a


def n_to(v):
    return round(v, 1)


# Linux and Android Previews: amber, never the red of what is stable.
PREVIEW = "#8f5a12"


def badge(name, left, right, color):
    @art(name)
    def draw():
        cap = 12
        w1, w2 = width(left, cap) + 24, width(right, cap) + 26
        a = Art(round(w1 + w2), 32, f"{left} {right}".strip(), plate=False)
        a.add(f'<path d="M7 1H{a.w - 1}V25L{a.w - 7} 31H1V7Z" fill="#18222d" stroke="{STEEL["soft"]}" stroke-width="1.5"/><path d="M{n(w1)} 2H{a.w - 2}V24.500L{a.w - 7.500} 30H{n(w1)}Z" fill="{color}"/>')
        a.text(left, 12, 10, cap, STEEL["silver"], shadow=False)
        a.text(right, n_to(w1 + 13), 10, cap, "#ffffff", shadow=False)
        return a


badge("badge-version", "WINDOWS X64 PREVIEW", "V1.0.1", GLOW["badge"])
badge("badge-platform", "LINUX X64 PREVIEW", "1", PREVIEW)
badge("badge-android", "ANDROID ARM64 BETA", "1", PREVIEW)
badge("badge-pal", "PAL", "SCES-53202", "#46586a")
badge("badge-ntsc", "NTSC-U", "SLUS-21059", "#46586a")
badge("badge-license", "LICENSE", "APACHE-2.0", "#46586a")


@art("download")
def download():
    a = Art(560, 96, "Download v1.0.1 (preview) for Windows x64", plate=False)
    a.add(f'<path d="M20 3H557V76L540 93H3V20Z" fill="url(#bt2)" stroke="{GLOW["rim"]}" stroke-width="3"/><path d="M20 3H557V44H3V20Z" fill="#fff" opacity=".13"/><path d="M62 20V54M42 38L62 58L82 38M36 72H88" fill="none" stroke="#fff" stroke-width="9"/>')
    a.text("V1.0.1", 118, 31, 34, "#ffffff", shadow=False)
    a.add('<path d="M288 20V76" stroke="#fff" stroke-opacity=".45" stroke-width="2"/>')
    a.text("WINDOWS X64", 308, 24, 24, "#ffffff", shadow=False)
    a.text("PREVIEW - PAL + NTSC-U", 308, 58, 15, "#ffffff", shadow=False)
    return a


@art("download-linux")
def download_linux():  # the second door, smaller and amber: a preview, not the main download
    a = Art(420, 56, "Linux x64 Preview 1, experimental", plate=False)
    a.add(f'<path d="M12 2H418V44L406 54H2V12Z" fill="#18222d" stroke="{AMBER}" stroke-width="2"/><path d="M26 14V34M16 26L26 36L36 26M14 44H38" fill="none" stroke="{AMBER}" stroke-width="4"/>')
    a.text("LINUX X64 PREVIEW 1", 56, 13, 15, "#ffffff", shadow=False)
    a.text("EXPERIMENTAL - NOT TESTED ON REAL HARDWARE YET", 56, 35, 9, AMBER, shadow=False)
    return a


@art("download-android")
def download_android():  # the third door, the same size and amber as Linux: a beta, never the red of what is stable
    a = Art(420, 56, "Android ARM64 Beta 1 (v1.0.1), experimental", plate=False)
    a.add(f'<path d="M12 2H418V44L406 54H2V12Z" fill="#18222d" stroke="{AMBER}" stroke-width="2"/><path d="M26 14V34M16 26L26 36L36 26M14 44H38" fill="none" stroke="{AMBER}" stroke-width="4"/>')
    a.text("ANDROID ARM64 BETA 1 - V1.0.1", 56, 13, 15, "#ffffff", shadow=False)
    a.text("EXPERIMENTAL - PERFORMANCE NOT OPTIMISED YET", 56, 35, 9, AMBER, shadow=False)
    return a


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or DRAW:
        text = DRAW[name]().svg().replace("url(#bt2)", GLOW["mid"])
        (OUT / (name + ".svg")).write_text(text, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()

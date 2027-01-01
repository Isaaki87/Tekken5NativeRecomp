# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026-2027 Tekken 5 Native Recomp contributors
"""iron_art: the drawing kit of the Iron family, for any Native Recomp project. Plain SVG: no scripts, fonts, filters or outside files.

Art(w, h) is a picture on a plate of brushed steel. It has an alphabet of its own (text), lit circuit lines (trace), isometric
blocks (Iso) and small parts (chip, bolt, toggle...). readme_art.py shows how they are put together."""
import math
import random

STEEL = {"ink": "#0a0f15", "deep": "#101820", "dark": "#18222d", "mid": "#263341", "edge": "#465666", "soft": "#7d8c9b", "silver": "#c3ced8", "white": "#f3f8fc"}
# The light of each project: the same drawings in another colour. use("blue") before drawing changes it.
GLOWS = {
    "red": {"main": "#ff4632", "mid": "#d92d1f", "deep": "#5c1410", "light": "#ffc6b4", "hot": "#ff9a78", "rim": "#ffe4da", "left": "#a82318", "right": "#6b120c", "well": "#33100f", "on": "#6a1712", "pit": "#150809", "dark": "#33100c", "badge": "#b3241a", "t0": "#ffe9e1", "t1": "#ff7a5f", "t2": "#dc2f20", "t3": "#ffb9a5"},
    "blue": {"main": "#35a8ff", "mid": "#1b7fd4", "deep": "#0c3a66", "light": "#a9dfff", "hot": "#a6deff", "rim": "#dff3ff", "left": "#125fa6", "right": "#0b3c6d", "well": "#0c2b4a", "on": "#0d3c69", "pit": "#07111c", "dark": "#08243f", "badge": "#1266ad", "t0": "#dcf3ff", "t1": "#58b8ff", "t2": "#1c84dd", "t3": "#a5dcff"},
}
GLOW = dict(GLOWS["red"])


def use(name):
    GLOW.update(GLOWS[name])


AMBER = "#ffb44d"

# The alphabet: centre lines on a grid 10 high, drawn with a stroke of 1.7. Only M, L, H, V and Z, absolute.
GLYPHS = {
    "A": (6.6, "M .85 10 V 2.6 L 2.6 .85 H 4 L 5.75 2.6 V 10 M 2.5 6.2 H 5"), "B": (6.6, "M .85 5 V .85 H 4.3 L 5.4 1.9 V 3.8 L 4.3 4.9 L 5.75 6.2 V 7.8 L 4.4 9.15 H .85 V 5 M 2.5 4.9 H 4.4"),
    "C": (6.3, "M 6.2 .85 H 2.6 L .85 2.6 V 7.4 L 2.6 9.15 H 6.2"), "D": (6.6, "M .85 5 V .85 H 4 L 5.75 2.6 V 7.4 L 4 9.15 H .85 V 5"), "E": (6.1, "M 6 .85 H .85 V 9.15 H 6 M 2.5 5 H 5.4"),
    "F": (6, "M 6 .85 H .85 V 10 M 2.5 5 H 5.3"), "G": (6.6, "M 6.2 .85 H 2.6 L .85 2.6 V 7.4 L 2.6 9.15 H 5.75 V 5 H 3.4"), "H": (6.6, "M .85 0 V 10 M 5.75 0 V 10 M 2.5 5 H 5"), "I": (1.7, "M .85 0 V 10"),
    "J": (6, "M 5.15 0 V 7.4 L 3.4 9.15 H .2"), "K": (6.6, "M .85 0 V 10 M 5.75 0 V 2.7 L 3.5 5 L 5.75 7.3 V 10 M 2.5 5 H 3.6"), "L": (5.8, "M .85 0 V 9.15 H 5.8"),
    "M": (8, "M .85 10 V .85 H 1.7 L 4 4.6 L 6.3 .85 H 7.15 V 10"), "N": (6.6, "M .85 10 V .85 H 1.6 L 5 9.15 H 5.75 V 0"), "O": (6.6, "M 3.3 .85 H 4 L 5.75 2.6 V 7.4 L 4 9.15 H 2.6 L .85 7.4 V 2.6 L 2.6 .85 Z"),
    "P": (6.5, "M .85 10 V .85 H 4.1 L 5.65 2.4 V 4.4 L 4.1 5.95 H 2.5"), "Q": (6.6, "M 3.3 .85 H 4 L 5.75 2.6 V 7.4 L 4 9.15 H 2.6 L .85 7.4 V 2.6 L 2.6 .85 Z M 3.8 6.6 L 6.5 10"),
    "R": (6.6, "M .85 10 V .85 H 4.1 L 5.65 2.4 V 4.3 L 4.1 5.85 H 2.5 M 4.1 5.85 L 5.75 7.5 V 10"), "S": (6.5, "M 6 .85 H 2.3 L .85 2.3 V 3.5 L 2.3 4.95 H 4.2 L 5.65 6.4 V 7.7 L 4.2 9.15 H .5"),
    "T": (6.6, "M .2 .85 H 6.4 M 3.3 .85 V 10"), "U": (6.6, "M .85 0 V 8.3 L 1.7 9.15 H 4.9 L 5.75 8.3 V 0"), "V": (6.8, "M .75 0 L 3.4 7.1 L 6.05 0"), "W": (8.6, "M .85 0 V 7.6 L 2.3 9.15 H 2.9 L 4.3 7.4 L 5.7 9.15 H 6.3 L 7.75 7.6 V 0 M 4.3 7.4 V 3"),
    "X": (6.6, "M .85 0 V 2.6 L 5.75 7.4 V 10 M 5.75 0 V 2.6 L .85 7.4 V 10"), "Y": (6.6, "M .85 0 V 3 L 3.3 5.5 L 5.75 3 V 0 M 3.3 5.5 V 10"), "Z": (6.4, "M .5 .85 H 5.7 V 2.4 L .95 7.6 V 9.15 H 6.1"),
    "0": (6.6, "M 3.3 .85 H 4 L 5.75 2.6 V 7.4 L 4 9.15 H 2.6 L .85 7.4 V 2.6 L 2.6 .85 Z"), "1": (3.6, "M .5 2.3 L 2 .85 H 2.7 V 10"), "2": (6.4, "M .5 .85 H 4.1 L 5.55 2.3 V 3.6 L .95 7.4 V 9.15 H 6.1"),
    "3": (6.4, "M .5 .85 H 4.1 L 5.55 2.3 V 3.6 L 4.2 4.95 L 5.55 6.3 V 7.7 L 4.1 9.15 H .5 M 2.2 4.95 H 4.2"), "4": (6.7, "M .85 0 V 6.5 H 6.6 M 4.7 3.2 V 10"), "5": (6.5, "M 6 .85 H .85 V 4.5 H 4.2 L 5.65 5.95 V 7.7 L 4.2 9.15 H .5"),
    "6": (6.5, "M 5.6 .85 H 2.4 L .85 2.4 V 7.6 L 2.4 9.15 H 4.1 L 5.65 7.6 V 6.1 L 4.3 4.75 H 2.5"), "7": (6.3, "M .3 .85 H 5.6 V 2.6 L 2.8 6.6 V 10"), "8": (6.6, "M 2.4 4.95 L 1.05 3.6 V 2.2 L 2.4 .85 H 4.2 L 5.55 2.2 V 3.6 L 4.2 4.95 H 2.4 L .85 6.4 V 7.7 L 2.3 9.15 H 4.3 L 5.75 7.7 V 6.4 L 4.2 4.95"),
    "9": (6.5, "M .9 9.15 H 4.1 L 5.65 7.6 V 2.4 L 4.1 .85 H 2.4 L .85 2.4 V 3.9 L 2.2 5.25 H 4"), ".": (1.7, "M .85 8.3 V 10"), "-": (3.8, "M .3 5 H 3.5"), "/": (5, "M .6 10 L 4.4 0"), "+": (5.4, "M .3 5 H 5.1 M 2.7 2.6 V 7.4"),
    "=": (5.4, "M .3 3.5 H 5.1 M .3 6.5 H 5.1"), ">": (4.6, "M .7 2 L 3.7 5 L .7 8"), ":": (1.7, "M .85 2.3 V 4 M .85 6.9 V 8.6"), "%": (7, "M .9 1 V 3.6 M 6.1 6.4 V 9 M 1.2 9.6 L 5.8 .4"), " ": (3.4, ""),
}


def n(v):
    return f"{round(v, 1):g}"


def pts(points):
    return " ".join(f"{n(x)},{n(y)}" for x, y in points)


def width(text, cap, gap=1.8):
    return (sum(GLYPHS[c][0] + gap for c in text) - gap) * cap / 10


def letters(text, gap=1.8):
    """The text as one path, on the grid of the alphabet."""
    out, at = [], 0.0
    for c in text:
        wide, path = GLYPHS[c]
        verb = ""
        axis = 0
        for t in path.split():
            if t in "MLHVZ":
                verb, axis = t, 0
                out.append(t)
            else:
                v = float(t) + (at if verb == "H" or verb in "ML" and axis % 2 == 0 else 0)
                axis += 1
                out.append(f"{round(v, 2):g}")
        at += wide + gap
    return " ".join(out)


class Iso:
    """Isometric space: x goes down to the right, y down to the left, z up."""

    def __init__(self, x, y, s=1.0):
        self.x, self.y, self.s = x, y, s

    def at(self, x, y, z=0):
        return self.x + (x - y) * .866 * self.s, self.y + (x + y) * .5 * self.s - z * self.s

    def flat(self, x, y, z=0):
        """Transform for what lies on a horizontal face, its origin at that point."""
        a, b = self.at(x, y, z)
        return f"matrix({.866 * self.s:.3f} {.5 * self.s:.3f} {-.866 * self.s:.3f} {.5 * self.s:.3f} {n(a)} {n(b)})"

    def front(self, x, y, z=0):
        """The same for the face that looks down to the left (along x)."""
        a, b = self.at(x, y, z)
        return f"matrix({.866 * self.s:.3f} {.5 * self.s:.3f} 0 {self.s:.3f} {n(a)} {n(b)})"

    def side(self, x, y, z=0):
        """The same for the face that looks down to the right (along -y)."""
        a, b = self.at(x, y, z)
        return f"matrix({.866 * self.s:.3f} {-.5 * self.s:.3f} 0 {self.s:.3f} {n(a)} {n(b)})"


class Art:
    def __init__(self, w, h, title, seed=5, plate=True):
        self.w, self.h, self.title, self.body, self.rnd = w, h, title, [], random.Random(seed)
        if plate:
            self.plate()

    def add(self, *parts):
        self.body += parts

    # ---- the plate
    def plate(self):
        w, h = self.w, self.h
        spans = [(self.rnd.uniform(0, 420), self.rnd.uniform(0, 90), self.rnd.uniform(90, 400)) for _ in range(34)]
        lines = '<path d="' + "".join(f"M{n(x)} {n(y)}h{n(long)}" + (f"M{n(x - 420)} {n(y)}h{n(long)}" if x + long > 420 else "") for x, y, long in spans) + '"/>'
        self.defs = (f'<clipPath id="c"><rect width="{w}" height="{h}" rx="20"/></clipPath>'
                     f'<pattern id="b" width="420" height="90" patternUnits="userSpaceOnUse"><g stroke="#dfeaf5" stroke-width=".7" opacity=".075">{lines}</g></pattern>')
        c, m = 34, 14
        frame = f"M{m + c} {m}H{w - m - c}L{w - m} {m + c}V{h - m - c}L{w - m - c} {h - m}H{m + c}L{m} {h - m - c}V{m + c}Z"
        self.add(f'<rect width="{w}" height="{h}" fill="url(#p)"/><rect width="{w}" height="{h}" fill="url(#b)"/>',
                 f'<path d="M{n(w * .30)} 0H{n(w * .46)}L{n(w * .46 - h * .7)} {h}H{n(w * .30 - h * .7)}Z" fill="#fff" opacity=".022"/><path d="M{n(w * .49)} 0H{n(w * .52)}L{n(w * .52 - h * .7)} {h}H{n(w * .49 - h * .7)}Z" fill="#fff" opacity=".022"/>',
                 f'<path d="{frame}" fill="none" stroke="#06090d" stroke-width="3"/><path d="{frame}" fill="none" stroke="{STEEL["edge"]}" stroke-width="1.2"/>',
                 f'<path d="M{m} {m + c + 90}V{m + c}L{m + c} {m}H{m + c + 150}" fill="none" stroke="{GLOW["main"]}" stroke-width="3.5"/><path d="M{w - m} {h - m - c - 50}V{h - m - c}L{w - m - c} {h - m}H{w - m - c - 90}" fill="none" stroke="{GLOW["mid"]}" stroke-width="3.5"/>')
        for x, y in ((26, 26), (w - 26, 26), (26, h - 26), (w - 26, h - 26)):
            self.bolt(x, y, 6.5)

    def halo(self, x, y, rx, ry=None, o=.55):
        self.add(f'<ellipse cx="{n(x)}" cy="{n(y)}" rx="{n(rx)}" ry="{n(ry or rx)}" fill="url(#h)" opacity="{o}"/>')

    # ---- small parts
    def bolt(self, x, y, r):
        hexa = pts([(x + r * math.cos(math.radians(a)), y + r * math.sin(math.radians(a))) for a in range(15, 375, 60)])
        self.add(f'<polygon points="{hexa}" fill="url(#t)" stroke="#05080b"/>')

    def text(self, text, x, y, cap, fill="silver", gap=1.8, anchor="start", shadow=True, weight=1.7, transform=""):
        w = width(text, cap, gap)
        x -= {"start": 0, "middle": w / 2, "end": w}[anchor]
        k, d = cap / 10, letters(text, gap)
        ink = {"silver": "url(#s)", "glow": "url(#e)"}.get(fill, fill)
        body = ""
        if shadow:
            body += f'<path d="{d}" transform="translate({n(x)} {n(y + max(2, cap * .06))}) scale({k:g})" stroke="#04070a" stroke-width="{weight + .5}"/>'
        body += f'<path d="{d}" transform="translate({n(x)} {n(y)}) scale({k:g})" stroke="{ink}" stroke-width="{weight}"/>'
        turn = f' transform="{transform}"' if transform else ""
        self.add(f'<g fill="none"{turn}>{body}</g>')
        return x + w

    def rule(self, x, y, w):
        self.add(f'<path d="M{x} {y}H{x + w}" stroke="{STEEL["edge"]}" stroke-width="2"/><path d="M{x} {y}H{n(x + w * .32)}" stroke="{GLOW["main"]}" stroke-width="4"/>')

    def name(self, lines, x=66, y=None, cap=60, tags=(), tag=26):
        """The name of a technology, and its short marks under a rule."""
        step = cap * 1.42
        high = step * (len(lines) - 1) + cap + (30 + tag + 16 if tags else 26)
        y = (self.h - high) / 2 if y is None else y
        wide = 0
        for i, line in enumerate(lines):
            self.text(line, x, y + i * step, cap, "silver" if i == 0 else "glow")
            wide = max(wide, width(line, cap))
        y += step * (len(lines) - 1) + cap + 26
        self.rule(x, n(y), round(max(wide, 240)))
        for t in tags:
            x = self.text(t, x, y + 24, tag, STEEL["silver"], shadow=False) + 22
            if t != tags[-1]:
                self.add(f'<path d="M{n(x - 11)} {n(y + 24)}v{tag}" stroke="{GLOW["main"]}" stroke-width="2.5"/>')

    def trace(self, d, w=3, color="glow", o=1, dash=""):
        c, l = (GLOW["main"], GLOW["light"]) if color == "glow" else (AMBER, "#ffe3b5") if color == "amber" else (STEEL["soft"], STEEL["silver"])
        dash = f' stroke-dasharray="{dash}"' if dash else ""
        self.add(f'<g fill="none" stroke-linejoin="round" opacity="{o}"{dash}><path d="{d}" stroke="{c}" stroke-width="{n(w * 4.5)}" opacity=".10"/><path d="{d}" stroke="{c}" stroke-width="{n(w * 2.3)}" opacity=".22"/><path d="{d}" stroke="{c}" stroke-width="{n(w)}"/><path d="{d}" stroke="{l}" stroke-width="{n(w * .38)}"/></g>')

    def pad(self, x, y, r=6, color="glow"):
        c, l = (GLOW["main"], GLOW["light"]) if color == "glow" else (AMBER, "#ffe3b5") if color == "amber" else (STEEL["soft"], STEEL["silver"])
        self.add(f'<circle cx="{n(x)}" cy="{n(y)}" r="{n(r * 2.1)}" fill="{c}" opacity=".16"/><circle cx="{n(x)}" cy="{n(y)}" r="{n(r)}" fill="{STEEL["ink"]}" stroke="{c}" stroke-width="{n(r * .5)}"/><circle cx="{n(x)}" cy="{n(y)}" r="{n(r * .32)}" fill="{l}"/>')

    def panel(self, x, y, w, h, c=12, fill="url(#g)", edge=STEEL["edge"], sw=1.6):
        self.add(f'<path d="M{n(x + c)} {n(y)}H{n(x + w)}V{n(y + h - c)}L{n(x + w - c)} {n(y + h)}H{n(x)}V{n(y + c)}Z" fill="{fill}" stroke="{edge}" stroke-width="{sw}"/>')

    # ---- isometric parts
    def box(self, iso, x, y, z, dx, dy, dz, kind="steel", edge=True):
        """A block. Its top at z + dz. kind: steel, dark, glow, glass or amber."""
        top, left, right, line = {"steel": ("url(#t)", "url(#l)", "url(#r)", "#dbe6ef"), "dark": ("url(#dt)", "#121b24", "#0b1118", "#627486"), "glow": ("url(#bt)", GLOW["left"], GLOW["right"], GLOW["rim"]),
                                  "glass": (GLOW["main"] + "2e", GLOW["main"] + "1c", GLOW["main"] + "12", GLOW["light"]), "amber": ("#ffcb80", "#c47a1f", "#7d4a0e", "#fff0d6")}[kind]
        p = iso.at
        a, b, c, d = p(x, y, z + dz), p(x + dx, y, z + dz), p(x + dx, y + dy, z + dz), p(x, y + dy, z + dz)
        e, f, g = p(x, y + dy, z), p(x + dx, y + dy, z), p(x + dx, y, z)
        self.add(f'<polygon points="{pts([d, c, f, e])}" fill="{left}"/><polygon points="{pts([c, b, g, f])}" fill="{right}"/><polygon points="{pts([a, b, c, d])}" fill="{top}"/>')
        if edge:
            self.add(f'<path d="M{pts([d])}L{pts([c])}L{pts([b])}M{pts([c])}V{n(f[1])}" fill="none" stroke="{line}" stroke-width="1.3" opacity=".75"/>')

    def shade(self, iso, x, y, dx, dy, z=0, o=.45):
        p = iso.at
        self.add(f'<polygon points="{pts([p(x, y, z), p(x + dx, y, z), p(x + dx, y + dy, z), p(x, y + dy, z)])}" fill="#03060a" opacity="{o}"/>')

    def chip(self, iso, x, y, z, size, mark="", high=16, cap=None, lit=True):
        """A processor: legs, a steel lid and a lit inlay with its mark."""
        s, k = size, size / 7
        self.shade(iso, x - 8, y + 6, s + 18, s + 12, z)
        for i in range(6):
            o = k * (i + .7)
            for a, b in ((iso.at(x + o, y + s, z + 4), iso.at(x + o, y + s + 15, z)), (iso.at(x + s, y + o, z + 4), iso.at(x + s + 15, y + o, z))):
                self.add(f'<path d="M{pts([a])}L{pts([b])}" stroke="{STEEL["silver"]}" stroke-width="{n(5 * iso.s)}"/>')
        self.box(iso, x, y, z + 2, s, s, high, "dark")
        m = s * .13
        self.box(iso, x + m, y + m, z + 2 + high, s - 2 * m, s - 2 * m, 7, "steel")
        q = s * .22
        t = z + 9 + high
        self.add(f'<g transform="{iso.flat(x + q, y + q, t)}"><rect width="{n(s - 2 * q)}" height="{n(s - 2 * q)}" rx="6" fill="{GLOW["well"] if lit else "#131b24"}" stroke="{GLOW["main"] if lit else STEEL["edge"]}" stroke-width="3"/></g>')
        if mark:
            inner = s - 2 * q
            cap = cap or min(inner * .42, inner * .8 / (width(mark, 10) / 10))
            self.text(mark, (inner - width(mark, cap)) / 2, (inner - cap) / 2, cap, GLOW["light"] if lit else STEEL["silver"], shadow=False, transform=iso.flat(x + q, y + q, t))

    def disc(self, iso, x, y, z, r, mark="", tint="silver"):
        """A disc lying on the ground, with its rings and its glints. Nobody's label."""
        g = iso.flat(x, y, z)
        ring = "".join(f'<circle r="{n(r * k)}" fill="none" stroke="#fff" stroke-width="1" opacity=".16"/>' for k in (.95, .86, .77, .68, .59, .5))
        glint = "".join(f'<path d="M0 0L{n(r * math.cos(math.radians(a)))} {n(r * math.sin(math.radians(a)))}A{n(r)} {n(r)} 0 0 1 {n(r * math.cos(math.radians(a + w)))} {n(r * math.sin(math.radians(a + w)))}Z" fill="{c}" opacity="{o}"/>'
                        for a, w, c, o in ((20, 26, "#fff", .42), (52, 10, GLOW["light"], .5), (200, 26, "#fff", .42), (232, 10, GLOW["light"], .5), (110, 14, "#fff", .14), (290, 14, "#fff", .14)))
        fill = "url(#s2)" if tint == "silver" else "url(#e2)"
        a, b = iso.at(x, y, z)
        self.add(f'<ellipse cx="{n(a)}" cy="{n(b + 13 * iso.s)}" rx="{n(r * 1.26 * iso.s)}" ry="{n(r * .73 * iso.s)}" fill="#03060a" opacity=".5"/>')
        self.add(f'<g transform="{iso.flat(x, y, z - 5)}"><circle r="{n(r)}" fill="#56636f"/></g><g transform="{g}"><circle r="{n(r)}" fill="{fill}"/>{glint}{ring}<circle r="{n(r)}" fill="none" stroke="#f3f8fc" stroke-width="2"/>'
                 f'<circle r="{n(r * .36)}" fill="#1a2530" stroke="{GLOW["main"]}" stroke-width="3"/><circle r="{n(r * .13)}" fill="#070b10" stroke="{STEEL["silver"]}" stroke-width="2"/></g>')

    def screen(self, iso, x, y, z, w, h, along="x", t=10):
        """A monitor standing up. Returns the transform of its glass; (0, 0) is its upper left corner."""
        if along == "x":
            self.box(iso, x + w * .38, y - 16, z, w * .24, 42, 5, "dark")
            self.box(iso, x + w * .45, y, z, w * .1, t, 30, "steel", False)
            self.box(iso, x, y, z + 26, w, t, h, "steel")
            g = iso.front(x + 7, y + t, z + 26 + h - 7)
        else:
            self.box(iso, x - 16, y + w * .38, z, 42, w * .24, 5, "dark")
            self.box(iso, x, y + w * .45, z, t, w * .1, 30, "steel", False)
            self.box(iso, x, y, z + 26, t, w, h, "steel")
            g = iso.side(x + t, y + w - 7, z + 26 + h - 7)
        self.add(f'<g transform="{g}"><rect width="{n(w - 14)}" height="{n(h - 14)}" fill="url(#g2)" stroke="#05080b" stroke-width="2"/></g>')
        return g

    def card(self, x, y, k=1.0, color="glow"):
        """A memory card, upright. k = 1: 92 x 118."""
        c = GLOW["main"] if color == "glow" else STEEL["soft"]
        self.add(f'<g transform="translate({n(x)} {n(y)}) scale({k:g})"><path d="M8 0H84L92 8V110L84 118H8L0 110V8Z" fill="url(#dt)" stroke="{STEEL["silver"]}" stroke-width="2.4"/><path d="M14 12H78V58H14Z" fill="{GLOW["well"]}" stroke="{c}" stroke-width="2.4"/>'
                 f'<path d="M22 24H56M22 35H70M22 46H46" stroke="{GLOW["light"]}" stroke-width="4"/>' + "".join(f'<path d="M{13 + i * 12} 90h7v22h-7Z" fill="url(#s3)"/>' for i in range(6)) + f'<path d="M14 72H78" stroke="{STEEL["edge"]}" stroke-width="3"/></g>')

    def shield(self, x, y, w, fill="url(#g)", edge=GLOW["main"]):
        """A shield as wide as w, its top in the middle at (x, y)."""
        k = w / 200
        d = "M0 0L100 30V118C100 178 54 216 0 244C-54 216 -100 178 -100 118V30Z"
        i = "M0 20L82 44V118C82 166 46 198 0 222C-46 198 -82 166 -82 118V44Z"
        self.add(f'<g transform="translate({n(x)} {n(y)}) scale({k:g})"><path d="{d}" fill="none" stroke="{edge}" stroke-width="26" opacity=".10"/><path d="{d}" fill="url(#l)" stroke="#dfe9f2" stroke-width="2.5"/><path d="{i}" fill="{fill}" stroke="{edge}" stroke-width="4"/><path d="M0 20V222C-46 198 -82 166 -82 118V44Z" fill="#fff" opacity=".05"/></g>')

    def toggle(self, x, y, on=True, k=1.0):
        c = GLOW["main"] if on else STEEL["edge"]
        self.add(f'<g transform="translate({n(x)} {n(y)}) scale({k:g})"><rect width="58" height="28" rx="14" fill="{GLOW["on"] if on else "#0d141b"}" stroke="{c}" stroke-width="2.5"/><circle cx="{44 if on else 14}" cy="14" r="10" fill="url(#s3)"/></g>')

    def slider(self, x, y, w, at, on=True):
        c = GLOW["main"] if on else STEEL["soft"]
        k = x + w * at
        self.add(f'<path d="M{n(x)} {n(y)}H{n(x + w)}" stroke="#070b10" stroke-width="9" stroke-linecap="round"/><path d="M{n(x)} {n(y)}H{n(k)}" stroke="{c}" stroke-width="5" stroke-linecap="round"/><path d="M{n(k - 8)} {n(y - 15)}H{n(k + 8)}V{n(y + 15)}H{n(k - 8)}Z" fill="url(#s3)" stroke="#05080b"/><path d="M{n(k)} {n(y - 9)}V{n(y + 9)}" stroke="{c}" stroke-width="2.5"/>')

    def check(self, x, y, k=1.0, color=None):
        self.add(f'<path d="M{n(x - 16 * k)} {n(y)}L{n(x - 4 * k)} {n(y + 12 * k)}L{n(x + 18 * k)} {n(y - 13 * k)}" fill="none" stroke="{color or GLOW["light"]}" stroke-width="{n(8 * k)}"/>')

    def clock(self, x, y, r, minute, hour, color="glow"):
        c = GLOW["main"] if color == "glow" else STEEL["silver"]
        ticks = "".join(f'<path d="M{n(x + r * .80 * math.sin(a))} {n(y - r * .80 * math.cos(a))}L{n(x + r * (.66 if i % 3 == 0 else .73) * math.sin(a))} {n(y - r * (.66 if i % 3 == 0 else .73) * math.cos(a))}" stroke="{STEEL["silver"]}" stroke-width="{4 if i % 3 == 0 else 2}"/>' for i, a in enumerate(math.radians(30 * i) for i in range(12)))
        hand = lambda a, l, w, k: f'<path d="M{n(x)} {n(y)}L{n(x + r * l * math.sin(math.radians(a)))} {n(y - r * l * math.cos(math.radians(a)))}" stroke="{k}" stroke-width="{w}" stroke-linecap="round"/>'
        self.add(f'<circle cx="{x}" cy="{y}" r="{n(r * 1.16)}" fill="{c}" opacity=".10"/><circle cx="{x}" cy="{y}" r="{r}" fill="url(#l)" stroke="#e8f0f7" stroke-width="2"/><circle cx="{x}" cy="{y}" r="{n(r * .86)}" fill="url(#g2)" stroke="{c}" stroke-width="3"/>{ticks}{hand(hour, .40, 7, STEEL["white"])}{hand(minute, .62, 4.5, c)}<circle cx="{x}" cy="{y}" r="6" fill="{STEEL["white"]}"/>')

    # ---- the file
    def svg(self):
        w, h = self.w, self.h
        grad = lambda i, stops, more="": f'<linearGradient id="{i}" {more}>' + "".join(f'<stop offset="{o}" stop-color="{c}"/>' for o, c in stops) + "</linearGradient>"
        down, units = 'x2="0" y2="1"', 'gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="0" y2="10"'
        defs = {"p": grad("p", ((0, "#2a3642"), (.5, "#151e27"), (1, "#0c1218")), down), "s": grad("s", ((0, "#ffffff"), (.46, "#c9d4de"), (.52, "#7f8e9c"), (1, "#eaf1f7")), units), "e": grad("e", ((0, GLOW["t0"]), (.46, GLOW["t1"]), (.52, GLOW["t2"]), (1, GLOW["t3"])), units),
                "t": grad("t", ((0, "#e9f0f6"), (.5, "#aebbc7"), (1, "#8593a1"))), "l": grad("l", ((0, "#8794a2"), (1, "#3e4b59"))), "r": grad("r", ((0, "#2b3744"), (1, "#566574"))), "dt": grad("dt", ((0, "#3a4958"), (1, "#1f2b37"))), "bt": grad("bt", ((0, GLOW["hot"]), (1, GLOW["main"]))),
                "g": grad("g", ((0, "#1d2934"), (1, "#0e151c")), down), "g2": grad("g2", ((0, GLOW["well"]), (1, GLOW["pit"])), 'x2="1" y2="1"'), "s2": grad("s2", ((0, "#e9f0f6"), (.5, "#8c9aa8"), (1, "#dbe5ee")), 'x2="1" y2="1"'), "e2": grad("e2", ((0, GLOW["t3"]), (.5, GLOW["mid"]), (1, GLOW["t3"])), 'x2="1" y2="1"'),
                "s3": grad("s3", ((0, "#f4f8fb"), (1, "#8b99a7")), down), "h": f'<radialGradient id="h"><stop stop-color="{GLOW["main"]}" stop-opacity=".55"/><stop offset=".55" stop-color="{GLOW["mid"]}" stop-opacity=".16"/><stop offset="1" stop-color="{GLOW["mid"]}" stop-opacity="0"/></radialGradient>'}
        body = "".join(self.body)
        used = set()
        text = body + getattr(self, "defs", "")
        for k in defs:
            if f"url(#{k})" in text:
                used.add(k)
        inner = f'<g clip-path="url(#c)">{body}</g>' if hasattr(self, "defs") else body
        return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img"><title>{self.title}</title><defs>{getattr(self, "defs", "")}{"".join(defs[k] for k in defs if k in used)}</defs>{inner}</svg>\n'

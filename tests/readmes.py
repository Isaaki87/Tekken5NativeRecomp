#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""readmes.py [<folder>]: the five READMEs say the same things in the same places, and their links lead somewhere.

Their pictures too: the same ones in the same order, each with its text, and files that hold nothing but a drawing or a screenshot.

With the folder of an extracted package, only the links are looked at there; absolute links to this repository are looked up in the sources."""
import pathlib
import re
import sys
import xml.dom.minidom

ROOT = pathlib.Path(__file__).resolve().parents[1]
WHERE = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT
FILES = {"en": "README.md", "es": "README.es.md", "fr": "README.fr.md", "de": "README.de.md", "it": "README.it.md"}
SELECTOR = "[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)"
BLOB = "https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/"
IMAGE = re.compile(r'<img src="([^"]+)"')
bad = []


def slug(heading):
    return re.sub(r"[^\w\- ]", "", heading.strip().lower()).replace(" ", "-")


def shape(text):
    """What has to be the same in the five: the kinds of lines in order, the targets of the links, the numbers and hashes."""
    lines = []
    for line in text.splitlines():
        lines.append("#" * (len(line) - len(line.lstrip("#"))) if line.startswith("#") else "-" if line.startswith("- ") else "|" if line.startswith("|") else "<" if line.startswith("<") else ">" if line.startswith(">") else "1" if re.match(r"\d\. ", line) else "p" if line else "")
    links = [u for u in re.findall(r"\]\(([^)]+)\)", text) if not u.startswith("#")]
    marks = re.findall(r"`([0-9a-f]{64}|S[CL][EU]S-\d+|[\w.-]+\.(?:exe|zip|txt)|user[\w/-]*)`", text)
    numbers = re.findall(r"(?<![\w.])\d+\.\d+\.\d+(?!\w|\.\d)", text)
    figures = [x.replace(",", ".") for x in re.findall(r"\d+[.,]\d+ ms|x\d[.,]\d+", text)]
    anchors = [[slug(h) for h in re.findall(r"^#+ (.*)$", text, re.M)].index(u) if u in [slug(h) for h in re.findall(r"^#+ (.*)$", text, re.M)] else -1 for u in re.findall(r"\]\(#([^)]+)\)", text)]
    return {"lines": lines, "links": links, "pictures": IMAGE.findall(text), "link tags": re.findall(r'<a href="([^"]+)"', text), "inner links": anchors, "figures": figures, "names": marks, "versions": sorted(numbers), "bold": text.count("**")}


texts = {code: (WHERE / name).read_text(encoding="utf-8") for code, name in FILES.items()}
first = shape(texts["en"])
for code, text in texts.items():
    if SELECTOR not in "\n".join(text.splitlines()[:10]):
        bad.append(code + ": no language selector at the top")
    for what, value in shape(text).items():
        if value != first[what]:
            bad.append(f"{code}: {what} differ from the English one: {[x for x in zip(first[what], value) if x[0] != x[1]][:3] if isinstance(value, list) else (first[what], value)}")
    anchors = {slug(h) for h in re.findall(r"^#+ (.*)$", text, re.M)}
    for url in re.findall(r"\]\(([^)]+)\)", text):
        if url.startswith("#"):
            ok = url[1:] in anchors
        elif url.startswith(BLOB):
            ok = (ROOT / url[len(BLOB):].split("#")[0]).is_file()
        else:
            ok = url.startswith("https://") or (WHERE / url).is_file()
        if not ok:
            bad.append(code + ": broken link " + url)
    for tag in re.findall(r"<img [^>]*>", text):
        src, alt = re.search(r'src="([^"]+)"', tag), re.search(r'alt="([^"]{8,})"', tag)
        if not src or not alt:
            bad.append(code + ": picture without its text: " + tag[:90])
        elif not (WHERE / src[1]).is_file():
            bad.append(code + ": missing picture " + src[1])
pictures = first["pictures"]
if len(set(pictures)) != len(pictures):
    bad.append("a picture is used twice")
for src in pictures:
    file = WHERE / src
    if not file.is_file():
        continue
    if file.suffix == ".jpg":  # a screenshot: only the picture, without data about who made it or where
        data = file.read_bytes()
        if data[:2] != b"\xff\xd8" or b"Exif" in data[:4096] or b"xap" in data[:4096] or len(data) > 300000:
            bad.append("not a clean screenshot: " + src)
        continue
    drawing = file.read_text(encoding="utf-8")
    xml.dom.minidom.parseString(drawing.encode())
    if re.search(r"<script|<foreignObject|<image|<style|<text|\bon\w+=|href=|@import|url\((?!#)|https?://(?!www\.w3\.org/2000/svg)", drawing):
        bad.append("not only a drawing: " + src)
    if len(drawing) > 60000:
        bad.append("heavy picture: " + src)
if WHERE == ROOT:
    for file in (ROOT / "docs/assets/readme").glob("*"):
        if "docs/assets/readme/" + file.name not in pictures:
            bad.append("picture nobody uses: " + file.name)
print("\n".join(bad) if bad else f"the five READMEs match: {len(first['lines'])} lines, {len(first['links'])} links and {len(pictures)} pictures each, all good")
sys.exit(bool(bad))

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The website, from site/, the docs, and the browser version of Zoomies. Python alone, nothing to install.

    ./build.sh --web && python3 site/build.py            # -> app/build/site
    python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site

    --out DIR            somewhere else
    --base-url URL       site.toml's base_url, for this build
    --repo-public        as if site.toml said repo_public = true: how the links to the source and the feedback form will look
    --package F.fwsc --version X.Y
                         a release package: adds fm1-base's installer page and opens the install route (docs/RELEASING.md).
                         Without it, the release site.toml names, if it names one: tools/get_release.py fetches it first

Every link inside it is relative, so it works wherever it is put."""
import argparse
import hashlib
import html
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import tomllib
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
APP, BASE = ROOT / "app", ROOT / "base"
sys.path.insert(0, str(BASE / "tools"))
import manual_html  # noqa: E402  (fm1-base's Markdown, for the docs)
sys.path.insert(0, str(ROOT / "tools"))
import get_release  # noqa: E402  (the release site.toml names)

NAV = [("play/", "Play"), ("creations/", "Creations"), ("guide/", "Guide"), ("install/", "Install"), ("about/", "About")]
DOCS = {"MANUAL.md": "guide/", "INSTALL.md": "install/", "SUPPORT.md": "support/"}
IMG = {"room": "docs/img/room.png", "caught": "docs/img/caught.png", "boxes": "docs/img/boxes.png",
       "crew": "docs/img/crew.png", "help": "docs/img/help-yarn.png"}


# ------------------------------------------------------------- the firmware's own drawings and colours ---
def rgb(s):
    return "#%02x%02x%02x" % tuple(int(x) for x in s)


def rooms():
    """each vibe's ground, soft and yarn, from app/vibes.h"""
    src = (APP / "vibes.h").read_text()
    hue = r"HUE\((\d+), (\d+), (\d+)\)"
    return {m[0]: (rgb(m[1:4]), rgb(m[4:7]), rgb(m[7:10]))
            for m in re.findall(r'^    \{"([^"]+)".*?' + hue + r", " + hue + r", " + hue, src, re.S | re.M)}


def sprites():
    """name -> its rows, from app/ui/sprites.h"""
    src = (APP / "ui" / "sprites.h").read_text()
    out = {}
    for name, frames, body in re.findall(r"SPR_(\w+)((?:\[\w[^\]]*\])+) = \{(.*?)\n?\};", src, re.S):
        rows = re.findall(r'"([^"]+)"', body)
        n = re.match(r"\[(\d)\]\[", frames)                    # a few pictures in one
        k = len(rows) // int(n[1]) if n else 0
        out[name] = [rows[i:i + k] for i in range(0, len(rows), k)] if n else rows
    return out


def coats():
    src = (APP / "ui" / "room.h").read_text()
    body = re.search(r"PET_COAT\[NPETS\] = \{(.*?)\n\};", src, re.S).group(1)
    c = [rgb(x) for x in re.findall(r"RGB\((\d+), (\d+), (\d+)\)", body)]
    keys = ("coat", "mark", "patch", "eye", "muzzle", "chest", "feet", "rim")
    return {who: dict(zip(keys, c[i * 8:i * 8 + 8])) for i, who in enumerate(("G", "PANCAKE", "ZED", "PICKLES"))}


def fur(t, who, c):
    """a sprite's letter -> its colour, as app/ui/room.h fur_of has it"""
    if t == "l":
        return {"PANCAKE": c["chest"], "PICKLES": "#744cd6"}.get(who, "#ff6864")
    return {"s": c["mark"], "o": c["patch"], "i": "#845260" if who == "G" else "#d6828c", "r": c["rim"], "u": c["mark"], "e": c["eye"],
            "p": "#000", "n": {"PANCAKE": "#cc6854", "ZED": "#e27882"}.get(who, "#000"), "m": c["muzzle"], "c": c["chest"], "f": c["feet"],
            "t": "#f06e82", "k": "#1e1a1e", "w": "#f8f2e8", "y": "#ece6be",
            "L": c["chest"] if who == "PANCAKE" else "#e25ca8"}.get(t, c["coat"])


POSE = {"G": "G, a small black panther of a cat, sitting", "PANCAKE": "Pancake, a round tabby cat, sitting", "ZED": "Zed, a small torbie cat, sitting",
        "PICKLES": "Mr. Pickles, a black and white dog, wagging", "G_SOFT": "G with his eyes shut, very content",
        "PANCAKE_LOVE": "Pancake, delighted", "ZED_BACK": "Zed, seen from behind", "PICKLES_NAP": "Mr. Pickles, flat out",
        "G_NAP": "G, asleep", "ZED_NAP": "Zed, curled up asleep", "PANCAKE_NAP": "Pancake, asleep on his back",
        "G_RUN": "G, running", "ZED_RUN": "Zed, running", "PANCAKE_RUN": "Pancake, running", "PICKLES_RUN": "Mr. Pickles, doing a lap",
        "G_BOX": "G in a cardboard box", "PANCAKE_BOX": "Pancake in a cardboard box", "ZED_BOX": "Zed in a cardboard box",
        "PICKLES_BOX": "Mr. Pickles in a cardboard box", **{f"{w}_PEEK": "" for w in ("G", "PANCAKE", "ZED", "PICKLES")}}
CARD, EDGE = "#bc8e60", "#86603e"                         # the boxes, as app/ui/room.h has them


class Canvas:
    """pixels on one grid, and out as an SVG: everything drawn on the site is one of these, so nothing is ever half a pixel off"""
    def __init__(self, w, h):
        self.w, self.h, self.at = w, h, {}

    def rect(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.at[i, j] = c

    def art(self, x, y, rows, colours):
        for j, r in enumerate(rows):
            for i, t in enumerate(r):
                if t in colours:
                    self.at[x + i, y + j] = colours[t]

    def pet(self, x, y, rows, who, coat):
        """with the one-pixel rim that makes black fur read in a dark room"""
        on = {(i, j): t for j, r in enumerate(rows) for i, t in enumerate(r) if t != "."}
        for i, j in on:
            for a, b in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                if (i + a, j + b) not in on:
                    self.at[x + i + a, y + j + b] = coat["rim"]
        for (i, j), t in on.items():
            self.at[x + i, y + j] = fur(t, who, coat)

    def body(self):
        """runs of one colour as rectangles, and one element for each colour: a page has thousands of runs and a few dozen colours"""
        runs = {}
        for y in range(self.h):
            x = 0
            while x < self.w:
                k, n = self.at.get((x, y)), 1
                while x + n < self.w and self.at.get((x + n, y)) == k:
                    n += 1
                if k:
                    runs.setdefault(k, []).append(f"M{x} {y}h{n}v1h-{n}z")
                x += n
        return "".join(f'<path fill="{k}" d="{"".join(d)}"/>' for k, d in runs.items())

    def png(self, n, w=None, h=None, ground=None):
        """n screen pixels to one, for whoever can't take an SVG: icons, and the card other sites show with a link. w, h: cut to that size"""
        w, h = w or self.w * n, h or self.h * n
        px = {k: bytes((*bytes.fromhex(k[1:] if len(k) == 7 else "".join(t * 2 for t in k[1:])), 255)) for k in {*self.at.values()} - {None}}
        none = px.setdefault(ground, bytes((*bytes.fromhex(ground[1:]), 255))) if ground else bytes(4)
        lines = [b"\0" + b"".join(px.get(self.at.get((x // n, y)), none) for x in range(w)) for y in range(-(-h // n))]
        def part(name, data):
            return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))
        return (b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + part(b"IDAT", zlib.compress(b"".join(lines[y // n] for y in range(h)), 9)) + part(b"IEND", b""))


def svg(frames, cls, label=None, style=""):
    w, h = frames[0].w, frames[0].h
    body = "".join(f'<g class="f{i}">{c.body()}</g>' if len(frames) > 1 else c.body() for i, c in enumerate(frames))
    said = f'role="img" aria-label="{html.escape(label)}"' if label else 'aria-hidden="true"'
    return f'<svg class="{cls}" style="--w:{w};--h:{h}{style}" viewBox="0 0 {w} {h}" shape-rendering="crispEdges" {said}>{body}</svg>'


def frames_of(pose, spr):
    """a pose's pictures, whole: one, or two that take turns"""
    who, _, how = pose.partition("_")
    if pose == "PICKLES":
        return [spr[pose] + t for t in spr["PICKLES_TAIL"]]
    if pose == "PICKLES_NAP":
        return [spr[pose] + [spr["PICKLES_KICK"][0][0]], spr[pose] + [spr["PICKLES_KICK"][1][0]]]
    if pose == "PANCAKE_NAP":
        return [p + spr[pose] for p in spr["PANCAKE_PAWS"]]
    if how == "PEEK":                                      # (out of something: the site draws what)
        return [spr[who][:15 if who == "PICKLES" else 12]]
    if how == "RUN":
        legs = spr["PICKLES_LEGS" if who == "PICKLES" else "LEGS"]
        return [spr[pose] + legs[0], spr[pose] + legs[2]]
    return [spr[pose]]


def box_on(c, x, y, who, spr, coat, stripe):
    """somebody in a box, as on the instrument's shelf. x, y: where the flaps are; 30 wide, 18 down from there"""
    head = spr[who][:15 if who == "PICKLES" else 12]
    c.pet(x + (30 - max(map(len, head))) // 2, y - len(head) + 1, head, who, coat[who])
    c.rect(x, y, 30, 3, EDGE)
    c.rect(x + 2, y + 2, 26, 16, CARD)
    c.rect(x + 2, y + 8, 26, 4, stripe)


def pet(pose, spr, coat, said=True):
    who, _, how = pose.partition("_")
    out = []
    if how == "BOX":
        up = 16 if who == "PICKLES" else 13
        c = Canvas(30, up + 17)
        box_on(c, 0, up - 1, who, spr, coat, {"G": "#96ccf0", "PANCAKE": "#ffa884", "ZED": "#ffd654", "PICKLES": "#ff3c56"}[who])
        out = [c]
    else:
        for rows in frames_of(pose, spr):
            while not rows[0].strip("."):
                rows = rows[1:]
            c = Canvas(max(map(len, rows)) + 2, len(rows) + 1)        # (no rim under the feet: they are on something)
            c.pet(1, 1, rows, who, coat[who])
            out.append(c)
        h = max(c.h for c in out)                                      # (two pictures of one height, feet together)
        for c in out:
            c.at = {(x, y + h - c.h): k for (x, y), k in c.at.items()}
            c.h = h
    return svg(out, "pet", POSE[pose] if said else None)


def scene(spr, coat):
    """the front page's room: one drawing, one grid"""
    a, b = Canvas(112, 62), Canvas(112, 62)
    night, pane, ink, soft = "#141b38", "#2a3560", "#080c1a", "#7080b0"
    for c, kick in ((a, 0), (b, 1)):
        c.rect(5, 3, 34, 27, soft)                                     # the window, with a moon in it
        c.rect(7, 5, 30, 23, night)
        c.rect(21, 5, 2, 23, soft)
        for x, y in ((10, 8), (17, 12), (12, 18), (26, 21), (34, 17)):
            c.rect(x, y, 1, 1, "#f8f2e8")
        c.art(30, 6, ("..##..", ".###..", "###...", "###...", ".###..", "..##.."), {"#": "#f4ca68"})
        c.rect(2, 30, 40, 2, soft)
        c.pet(12, 30 - len(spr["ZED_BACK"]), spr["ZED_BACK"], "ZED", coat["ZED"])
        c.rect(46, 39, 26, 21, pane)                                   # an amplifier, which is warm
        c.rect(47, 40, 24, 19, "#1a2142")
        c.rect(49, 45, 20, 13, ink)
        for y in range(46, 58, 2):
            for x in range(50 + (y // 2) % 2, 69, 2):
                c.rect(x, y, 1, 1, "#55649a")
        c.rect(49, 42, 2, 1, "#ff3c56")
        for x in (56, 60, 64):
            c.rect(x, 41, 2, 2, "#a9b4d6")
        c.pet(49, 39 - len(spr["G"]), spr["G"], "G", coat["G"])
        box_on(c, 80, 42, "PANCAKE", spr, coat, "#48e2ce")
        nap = frames_of("PICKLES_NAP", spr)[kick]
        c.pet(7, 60 - len(nap), nap, "PICKLES", coat["PICKLES"])
        thread_on(c, 46, 112, 9, "#48e2ce")
        c.art(73, 54, (".wwww.", "wwwsww", "wwswws", "wswwsw", "swwsww", ".wsww."), {"w": "#f8f2e8", "s": "#a9b4d6"})        # yarn, Pancake's
        c.rect(0, 60, 112, 2, soft)
    return a, b


HOUSEHOLD = ("The household: Zed on the windowsill with her back to us, Mr. Pickles asleep on the floor, G on top of an amplifier, "
             "and Pancake in a cardboard box")


TUNE = (6, 3, 4, 1, 2, 7, 5, 3, 0, 2, 6, 4)                             # how high the balls hang on the thread


def thread_on(c, x0, x1, y0, colour, step=8):
    """the tune, as the instrument draws it: a thread with balls on it, in whole pixels"""
    def y(x):
        i, f = divmod(x, step)
        a, b = TUNE[i % len(TUNE)], TUNE[(i + 1) % len(TUNE)]
        f /= step
        return round(a + (b - a) * f * f * (3 - 2 * f))
    was = None
    for x in range(x0, x1):
        now = y(x - x0)
        lo, hi = (now, now) if was is None else (min(now, was), max(now, was))
        c.rect(x, y0 + lo + (was is not None and lo < hi and was < now), 1, max(1, hi - lo), colour)
        was = now
    for i, x in enumerate(range(x0, x1 - 1, step)):
        t = TUNE[i % len(TUNE)]
        c.rect(x - 1, y0 + t - 1, 3, 3, colour)


def wordmark(colour="currentColor"):
    """ZOOMIES, with somebody in it"""
    letters = {"Z": ("#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"),
               "M": ("#.....#", "##...##", "#..#..#", "#..#..#", "#.....#", "#.....#", "#.....#"),
               "I": ("#",) * 7, "E": ("####", "#...", "#...", "###.", "#...", "#...", "####"),
               "S": (".####", "#....", "#....", ".###.", "....#", "....#", "####.")}
    cat = ("#......#", "##....##", "########", "##....##", "#.o..o.#", "#......#", "#..oo..#", "##....##", ".######.")
    c, x = Canvas(62, 9), 0
    for ch in "ZOOMIES":
        if ch == "O":
            c.art(x, 0, cat, {"#": colour, "o": "#f8f2e8"})
            x += 9
            continue
        for j, r in enumerate(letters[ch]):
            for i, t in enumerate(r):
                if t == "#":
                    c.rect(x + i, j + 2, 2, 1, colour)
        x += len(letters[ch][0]) + 2
    c.w = x - 1
    return c


def social_card(spr, coat):
    """1200 by 630, eight to a pixel: the name over the front page's room"""
    c = Canvas(150, 79)
    for part, x, y in ((wordmark("#48e2ce"), 19, 4), (scene(spr, coat)[0], 19, 16)):
        c.at.update({(x + i, y + j): k for (i, j), k in part.at.items() if k})
    return c.png(8, 1200, 630, "#080c1a")


# ------------------------------------------------------------------------------------------------ pages ---
def whole(s):
    """names with a hyphen stay on one line, and so does a control with the comma after it"""
    s = re.sub(r"(<kbd>[^<]*</kbd>[,.;:?!)]+)", r'<span class="one">\1</span>', s)
    return re.sub(r">[^<]+", lambda m: re.sub(r"\b(FM-1s?|M-VAVE|M-UPGRADE)\b", r'<span class="one">\1</span>', m[0]), s)


# ------------------------------------------------------------------------------------- words and sources ---
def keep_words(archive, current, out):
    """Every words file there ever was, into the site: an FM-1 asks for its own by name for as long as it lives. The name is the start of
    the content's SHA-256 (base/tools/gen_words.py), so a file that was changed no longer fits its name. CURRENT is the one this build asks for."""
    files = sorted(f for f in archive.iterdir() if f.name != ".DS_Store")
    for f in files:
        if f.name != hashlib.sha256(f.read_bytes()).hexdigest()[:10] + ".json":
            raise SystemExit(f"{f}: its name and its content don't belong together. A words file never changes: put the old one back")
    if current not in [f.name for f in files]:
        raise SystemExit(f"{archive}: {current} is not there, and this build of the firmware asks for it")
    out.mkdir()
    for f in files:
        shutil.copy(f, out)


def git(*args, cwd=ROOT):
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True).stdout.strip()


def changed():
    """what the site is made from that isn't as committed. Only that: a host may leave files of its own beside it (Vercel does)"""
    return [x.split(maxsplit=1)[1] for x in git("status", "--porcelain", "--", "app", "base", "docs", "site", "tests", "tools", "LICENSE").splitlines()]


def sources(archived, repo=None, release=None):
    """licences/SOURCES.txt: what the browser version is made of, at which commit, and where its source is"""
    pins = {x[0]: x[1:] for x in (line.split() for line in (BASE / "tools" / "toolchain.lock").read_text().splitlines()) if x and x[0] != "#"}
    readme = (APP / "build" / "emu" / "reader" / "espeak" / "README.md")
    espeak = re.search(r"commit `([0-9a-f]{40})`", readme.read_text()) if readme.exists() else None
    bsp = git("rev-parse", "HEAD:bsp", cwd=BASE)
    new = changed()
    here = git("rev-parse", "HEAD") + (f"\n  with changes that are not committed: {', '.join(new[:8])}{' and more' * (len(new) > 8)}" if new else "")
    zoomies = f"{repo} at {git('rev-parse', 'HEAD')}" if repo else "source/zoomies-source.tar.gz on this site" if archived else "not public yet"
    return f"""What the Zoomies website and its browser instrument are made of, and where the source is.

Zoomies
  GNU General Public License, version 3 only (zoomies.txt)
  Built from commit {here}
  Source: {zoomies}
{f"""
Zoomies {release} for the FM-1 (firmware)
  The same licences
  Source: {repo}/tree/v{release}
""" if release and repo else ""}
fm1-base
  Mozilla Public License 2.0 (fm1-base.txt), used unchanged
  Source: https://github.com/tidelands/fm1-base at {git("rev-parse", "HEAD", cwd=BASE)}

felucca-bsp
  Mozilla Public License 2.0, used unchanged
  Source: https://github.com/hugelton/felucca-bsp at {bsp}

fm1-reader (emu/reader)
  MIT License
  Source: {pins["fm1-reader"][3]} at {pins["fm1-reader"][2]}

eSpeak NG, compiled to WebAssembly (emu/reader/espeak)
  GNU General Public License, version 3 or later (espeak-ng.txt)
  Source: https://github.com/espeak-ng/espeak-ng at {espeak[1] if espeak else "(the reader is not in this build)"}
  Its wrapper and build script are in fm1-reader, at the commit above.

Barlow (fonts)
  SIL Open Font License 1.1 (fonts/OFL.txt). Where each file came from: fonts/FROM.txt
"""


class Site:
    def __init__(self, out, base_url, package, version, public=False):
        self.conf = tomllib.loads((HERE / "site.toml").read_text())
        named = None if package else get_release.named(self.conf)
        if named:
            version, package = named[0], get_release.kept(*named)
        self.out, self.package, self.version = out, package, version
        if package:
            self.release_only()
        self.fw = tomllib.loads((APP / "fm1.toml").read_text())
        self.base_url = self.conf["base_url"] if base_url is None else base_url
        if self.base_url and not re.fullmatch(r"https?://[^\s\"'<>]+/", self.base_url):
            raise SystemExit(f"base_url {self.base_url!r}: an address with a / at the end")
        self.repo = self.fw["repo"] if public or self.conf["repo_public"] else None
        self.archive = self.conf["source_archive"]
        self.rooms, self.spr, self.coat = rooms(), sprites(), coats()
        self.listed = []                          # the pages a search engine is told about
        self.examples = json.loads((HERE / "examples" / "examples.json").read_text())

    def page(self, path, title, description, room, body, script=None):
        """path: "" the front page, "play/" ..: a folder each, so that no address ends in .html. title: whole, as a search result shows it.
        404.html is the exception: the host shows it at any depth, so its links start from the top, and it isn't for finding"""
        lost = path == "404.html"
        root = "/" if lost else "../" * path.count("/") or "./"
        ground, soft, yarn_ = self.rooms[room]
        here = ' aria-current="page"'
        nav = "".join(f'<li><a href="{root}{p}"{here if p == path else ""}>{t}</a></li>' for p, t in NAV)
        head = ""
        if lost:
            head = '<meta name="robots" content="noindex">'
        elif self.base_url:
            u = html.escape(self.base_url)
            head = (f'<link rel="canonical" href="{u}{path}"><meta property="og:url" content="{u}{path}">'
                    f'<meta property="og:image" content="{u}img/card.png"><meta property="og:image:width" content="1200"><meta property="og:image:height" content="630">'
                    f'<meta property="og:image:alt" content="{html.escape(HOUSEHOLD)}"><meta name="twitter:card" content="summary_large_image">')
            self.listed.append(self.base_url + path)
            if not path:                          # (what a search result calls the site: without it, the domain. Google reads it from the front page only)
                head += '<script type="application/ld+json">' + json.dumps(
                    {"@context": "https://schema.org", "@type": "WebSite", "name": "Zoomies", "url": self.base_url}).replace("<", "\\u003c") + "</script>"
        if script:
            head += f'<script type="module" src="{root}js/{script}"></script>'
        text = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title)}</title>
<meta name="description" content="{html.escape(description)}">
<meta property="og:type" content="website"><meta property="og:site_name" content="Zoomies"><meta property="og:title" content="{html.escape(title)}"><meta property="og:description" content="{html.escape(description)}">
<meta name="theme-color" content="{ground}">
<link rel="icon" href="{root}favicon.ico" sizes="32x32"><link rel="icon" href="{root}icon.svg" type="image/svg+xml"><link rel="icon" href="{root}icon-120.png" sizes="120x120" type="image/png">
<link rel="apple-touch-icon" href="{root}apple-touch-icon.png">
<link rel="preload" href="{root}fonts/zoomies-pixel.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="{root}fonts/fonts.css"><link rel="stylesheet" href="{root}style.css">
{head}
</head>
<body style="--ground:{ground};--soft:{soft};--yarn:{yarn_}">
<a class="skip" href="#main">Skip to the page</a>
<header>
<a class="name" href="{root}"{here if not path else ""}>{pet("PANCAKE_BOX", self.spr, self.coat, False)}{svg([wordmark()], "mark")}<span class="sr">Zoomies home</span></a>
<nav aria-label="Pages"><ul>{nav}</ul></nav>
</header>
<div class="thread" aria-hidden="true"></div>
<main id="main" class="{Path(path).stem or "home"}" tabindex="-1">
{whole(self.fill(body, root))}
</main>
<footer>
<div><p>A little thing from If It Fits, It Sits.</p>
<ul><li><a href="{root}about/">About</a></li><li><a href="{root}about/#credits">Credits</a></li><li><a href="{root}licences/zoomies.txt">License</a></li></ul></div>
</footer>
</body>
</html>
"""
        left = re.findall(r"\{\{[^}]*\}\}", text)
        if left:
            raise SystemExit(f"{path or 'index'}: {left[0]} means nothing")
        to = self.out / path / ("" if lost else "index.html")
        to.parent.mkdir(parents=True, exist_ok=True)
        to.write_text(text, encoding="utf-8")

    def fill(self, s, root):
        for k, v in (("scene", svg(scene(self.spr, self.coat), "room", HOUSEHOLD)), ("examples", self.example_list()), ("example_buttons", self.example_buttons()),
                     ("install_short", self.install_short()), ("feedback", self.feedback()), ("source", self.source())):
            if "{{" + k + "}}" in s:
                s = s.replace("{{" + k + "}}", v)
        s = re.sub(r"\{\{pet:(\w+)\}\}", lambda m: pet(m[1], self.spr, self.coat), s)
        s = re.sub(r"\{\{sit:(\w+)\}\}", lambda m: pet(m[1], self.spr, self.coat, False), s)       # (only there to be there)
        s = re.sub(r"\{\{shot:([^|}]+)\|([^}]*)\}\}",
                   lambda m: f'<img class="shot" src="{root}{m[1]}" alt="{html.escape(m[2])}" width="240" height="240">', s)
        return s.replace("{{root}}", root)

    def example_list(self):
        """a shelf of boxes, with whoever fits"""
        return '<ul class="crates">' + "".join(
            f'<li style="--stripe:{self.rooms[e["vibe"]][2]}">{{{{sit:{e["who"]}}}}}<div class="crate">'
            f'{{{{shot:examples/{e["slug"]}.png|The room as this one starts, in the vibe called {e["vibe"].title()}}}}}'
            f'<div><h3>{e["name"].title()}</h3><p class="mood">{e["mood"]}</p><p>{html.escape(e["line"])}</p>'
            f'<p class="buttons"><a class="button" href="{{{{root}}}}play/?try={e["slug"]}">Try it<span class="sr">: {e["name"].title()}</span></a> '
            f'<a href="{{{{root}}}}examples/{e["slug"]}.zoomies" download>Download<span class="sr"> {e["name"].title()}</span></a></p></div></div></li>'
            for e in self.examples) + "</ul>"

    def example_buttons(self):
        return " ".join(f'<button type="button" data-try="{e["slug"]}">{e["mood"]}</button>' for e in self.examples)

    def install_short(self):
        if self.package:
            return ('<h2>Got an FM-1?</h2><p>Zoomies runs on it. ' + ("It's a beta, so expect a rough edge or two. " if "-" in self.version else "") +
                    'Back up what you have on there first, then use the installer.</p>'
                    '<p><a class="button" href="{{root}}install/">Install Zoomies</a></p>')
        return ('<h2>Got an FM-1?</h2><p>Zoomies runs on a real one now, and <strong>we\'re still testing it</strong>, '
                'so there\'s nothing to install yet. The browser version runs the same music code and draws the same screen.</p>'
                '<p><a href="{{root}}install/">What installing will involve</a></p>')

    def feedback(self):
        if self.repo:
            return (f'<p><a class="button" href="{self.repo}/issues/new/choose">Tell us on GitHub</a></p><p>There\'s a short form for problems and another '
                    'for ideas. Tell us what you did, what happened, and what you were hoping for. If it\'s about one creation, the file helps.</p>')
        return "<p>There's nowhere public to leave feedback yet. That opens along with the source.</p>"

    def source(self):
        if self.repo:
            return f'<p><a class="button" href="{self.repo}">Read the source on GitHub</a></p><p>There\'s a guide to building it and joining in.</p>'
        if self.archive:
            return '<p><a class="button" href="{{root}}source/zoomies-source.tar.gz" download>Download the source</a></p><p>It\'s what this site was built from.</p>'
        return "<p>The code isn't public yet. When it is, the link will be here.</p>"

    ASIDES = {"G": "G", "Pancake": "PANCAKE_LOVE", "Zed": "ZED", "Mr. Pickles": "PICKLES"}
    KEYS = re.compile(r"\b(KNOBS? [1-4](?: to 4)?|ALGORITHM|PRESETS|SELECT|MASTER|OCT[-+]|PLAY|ARP|SEQ|HOME|SAVE|EDIT|ENV|LFO|FX|SEL|GLO|REC)(?![A-Za-z-])")

    def dress(self, body, art):
        """what only the site does to a doc: keys that look like keys, pets that say things, and somebody on some of the shelves"""
        body = re.sub(r"(<(h[1-6]|a|code|summary)\b.*?</\2>|<[^>]+>)|([^<]+)",
                      lambda m: m[1] or self.KEYS.sub(r"<kbd>\1</kbd>", m[3]), body, flags=re.S)
        body = re.sub(r"<div class=\"callout\"><p><strong>([^<]+):</strong> (.*?)</p></div>",
                      lambda m: f'<div class="says">{{{{sit:{self.ASIDES[m[1]]}}}}}<p><b>{m[1]}</b> {m[2]}</p></div>' if m[1] in self.ASIDES else m[0], body, flags=re.S)
        return re.sub(r'<h2 id="([^"]+)">(.*?)</h2>', lambda m: f'<div class="shelf"><h2 id="{m[1]}">{m[2]}</h2>' +
                      (f'{{{{sit:{art[m[1]]}}}}}' if m[1] in art else "") + "</div>", body)

    # the docs that are pages too: one text, read here and in the repository
    def doc(self, name, path, title, description, room, heading, top, art):
        md = (ROOT / "docs" / name).read_text(encoding="utf-8")
        md = re.sub(r"\A# .*\n", "", md)
        # (without an installer the page's own opening says so, louder)
        md = re.sub(r"<!-- no installer -->.*?<!-- /no installer -->", "{{installer}}" if self.package else "", md, flags=re.S)
        md = re.sub(r"<!--.*?-->\n?", "", md, flags=re.S)
        body = manual_html.convert(md)
        root = "../" * path.count("/")

        def link(m):
            to, text = m[1], m[2]
            if re.match(r"https?:|#", to):
                return m[0]
            file, _, part = to.partition("#")
            part = "#" + part if part else ""
            if Path(file).name in DOCS:
                return f'<a href="{root}{DOCS[Path(file).name]}{part}">{text}</a>'
            if self.repo:
                rel = os.path.relpath(ROOT / "docs" / file, ROOT)
                return f'<a href="{self.repo}/blob/main/{rel}{part}">{text}</a>'
            return text                               # (nowhere anyone could go)
        body = re.sub(r'<a href="([^"]*)">(.*?)</a>', link, body)
        body = body.replace("The website's Play page", f'<a href="{root}play/#keep">The Play page</a>')       # (after link: it isn't one of the repository's)

        def image(m):
            src = ROOT / "docs" / m[1]
            (self.out / "img").mkdir(exist_ok=True)
            shutil.copy(src, self.out / "img" / src.name)
            return f'src="{root}img/{src.name}"'
        body = re.sub(r'src="(img/[^"]+)"', image, body)
        body = body.replace("<p>{{installer}}</p>", '<p class="go"><a class="button" href="../installer/">Open the installer</a> '
                            f'It installs Zoomies {html.escape(self.version or "")}.</p>' + self.beta())
        body = re.sub(r"<ul>(?:<li><a href=\"#[^\"]*\">[^<]*</a></li>)+</ul>", "", body, count=1)         # (the repository's list: here it is made)
        found = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', body)
        index = "".join(f'<li><a href="#{i}">{t}</a></li>' for i, t in found)
        self.page(path, title, description, room, f"""<div class="top"><div><h1>{heading}</h1>{top}</div></div>
<div class="field"><details class="index" open><summary>On this page</summary><nav aria-label="On this page"><ol>{index}</ol></nav></details>
<div class="doc">{self.dress(body, art)}</div></div>""", "index.js")

    def beta(self):
        """a beta says so where people install it, and where to read what has been tried"""
        if "-" not in (self.version or ""):
            return ""
        notes = f' <a href="{self.repo}/releases/tag/v{html.escape(self.version)}">What\'s in this version</a>.' if self.repo else ""
        return ("<p><strong>This is a beta.</strong> Please install it only if you've changed firmware before and have your way back "
                f'downloaded.{notes} <a href="../support/">Known limits, and what hasn\'t been checked yet</a>.</p>')

    def release_only(self):
        """said before anything is built: fm1-base's installer page takes release packages, and a push makes a development one"""
        prefix = tomllib.loads((APP / "fm1.toml").read_text())["id_prefix"]
        from make_site import product_of
        who = product_of(self.package.read_bytes())
        if who == prefix + "00":
            raise SystemExit(f"{self.package}: {who} is a development package, and the installer page only takes a release. To try it on your own "
                             "FM-1, use base/tools/fm1_install.py (docs/TESTING.md)")

    def installer(self):
        """fm1-base's own installer page with this package, made by its own tool"""
        with tempfile.TemporaryDirectory() as t:
            app = Path(t) / "zoomies"
            (app / "site").mkdir(parents=True)
            shutil.copy(APP / "fm1.toml", app)
            (app / "site" / "landing.md").write_text("# ZOOMIES\n")
            (app / "build").symlink_to(APP / "build")
            r = subprocess.run([sys.executable, str(BASE / "tools" / "make_site.py"), str(app), str(self.package), self.version,
                                str(Path(t) / "out")], capture_output=True, text=True)
            if r.returncode:
                raise SystemExit(f"the installer: {r.stderr or r.stdout}")
            shutil.copytree(Path(t) / "out" / "install", self.out / "installer")
            shutil.copytree(Path(t) / "out" / "firmware", self.out / "firmware")

    def build(self):
        emu = APP / "build" / "emu"
        if not (emu / "app.wasm").exists():
            raise SystemExit("no browser version yet: ./build.sh --web")
        out = self.out
        if out.exists():
            if any(out.iterdir()) and not (out / "style.css").exists():
                raise SystemExit(f"{out} has something else in it")
            shutil.rmtree(out)
        out.mkdir(parents=True)
        # the instrument, dressed for this house, and what it looks for beside it: its words and its fonts
        shutil.copytree(emu, out / "emu", ignore=shutil.ignore_patterns("o2", "web", "live.html"))
        index = out / "emu" / "index.html"
        s = index.read_text()
        for mark, more in (("</head>", '<meta name="robots" content="noindex"><link rel="stylesheet" href="../emu.css">\n</head>'),
                           ("</body>", '<script type="module" src="./zoomies-port.js"></script>\n</body>')):
            if s.count(mark) != 1:
                raise SystemExit(f"fm1-base's emulator page has changed: {mark} is not there once")
            s = s.replace(mark, more)
        index.write_text(s)
        shutil.copy(HERE / "js" / "emu-port.js", out / "emu" / "zoomies-port.js")
        shutil.copy(HERE / "emu.css", out)
        link = re.search(r'ANN_WORDS_URL "[^"]*/([^"/]+)"', (APP / "build" / "gen" / "ann_words.h").read_text())
        keep_words(APP / "web" / "words", link[1], out / "words")
        shutil.copytree(BASE / "web" / "fonts", out / "fonts")
        (out / "companion").mkdir()
        for f in ("companion.js", "zip.js"):
            shutil.copy(BASE / "web" / "companion" / f, out / "companion")
        shutil.copy(BASE / "web" / "fm1ports.js", out)
        shutil.copytree(HERE / "js", out / "js", ignore=shutil.ignore_patterns("emu-port.js"))
        shutil.copytree(HERE / "examples", out / "examples")
        shutil.copytree(HERE / "sounds", out / "sounds", ignore=shutil.ignore_patterns("*.md"))
        shutil.copy(HERE / "style.css", out)
        (out / "img").mkdir()
        for name, src in IMG.items():
            shutil.copy(ROOT / src, out / "img" / f"{name}.png")
        (out / "licences").mkdir()
        for name, src in (("zoomies", ROOT / "LICENSE"), ("fm1-base", BASE / "LICENSE")):
            shutil.copy(src, out / "licences" / f"{name}.txt")
        # (eSpeak NG's again, with an ending: a host can't tell what a file called LICENSE is, and browsers then download it)
        shutil.copy(out / "emu" / "reader" / "espeak" / "LICENSE", out / "licences" / "espeak-ng.txt")
        about = sources(self.archive, self.repo, self.version if self.package else None)
        (out / "licences" / "SOURCES.txt").write_text(about)
        if self.archive:                          # (exactly the commit: git archive takes nothing else)
            if changed():
                raise SystemExit("source_archive: commit first, so that the source is what the site was built from")
            (out / "source").mkdir()
            subprocess.run(["git", "archive", "--prefix=zoomies/", f"--add-file={out / 'licences' / 'SOURCES.txt'}", "-o",
                            str(out / "source" / "zoomies-source.tar.gz"), "HEAD"], cwd=ROOT, check=True)
        for f in (HERE / "fonts").iterdir():
            shutil.copy(f, out / "fonts")
        x = 'xmlns="http://www.w3.org/2000/svg" shape-rendering="crispEdges"'
        c = Canvas(30, 30)
        box_on(c, 0, 12, "PANCAKE", self.spr, self.coat, "#48e2ce")
        (out / "icon.svg").write_text(f'<svg {x} viewBox="0 0 30 30">{c.body()}</svg>')
        c = Canvas(96, 10)
        thread_on(c, 0, 97, 1, "#000")
        c.rect(0, TUNE[0], 2, 3, "#000")
        c.rect(95, TUNE[0], 1, 3, "#000")
        (out / "img" / "thread.svg").write_text(f'<svg {x} viewBox="0 0 96 10" width="96" height="10">{c.body()}</svg>')
        for name, middle in (("ring", "."), ("dot", "#")):                  # a choice, and the one that is made
            m = middle
            c = Canvas(9, 9)
            c.art(0, 0, ("..#####..", ".#.....#.", f"#..{m * 3}..#", f"#.{m * 5}.#", f"#.{m * 5}.#", f"#.{m * 5}.#", f"#..{m * 3}..#", ".#.....#.", "..#####.."),
                  {"#": "#000", ".": None})
            (out / "img" / f"{name}.svg").write_text(f'<svg {x} viewBox="0 0 9 9" width="27" height="27">{c.body()}</svg>')
        (out / ".nojekyll").write_text("")
        c = Canvas(30, 30)
        box_on(c, 0, 12, "PANCAKE", self.spr, self.coat, "#48e2ce")
        (out / "icon-120.png").write_bytes(c.png(4))                         # (search engines and older browsers take no SVG)
        (out / "apple-touch-icon.png").write_bytes(c.png(6, ground="#080c1a"))
        small = Canvas(32, 32)
        small.at = {(x + 1, y + 1): k for (x, y), k in c.at.items()}
        small = small.png(1)
        (out / "favicon.ico").write_bytes(struct.pack("<HHHBBBBHHII", 0, 1, 1, 32, 32, 0, 0, 1, 32, len(small), 22) + small)
        (out / "img" / "card.png").write_bytes(social_card(self.spr, self.coat))
        if self.package:
            self.installer()
        for f in sorted((HERE / "pages").glob("*.html")):
            head, _, body = f.read_text(encoding="utf-8").partition("---\n")
            meta = dict(x.split(": ", 1) for x in head.strip().splitlines())
            self.page({"index": "", "404": "404.html"}.get(f.stem, f"{f.stem}/"), meta["title"], meta["description"], meta["room"], body, meta.get("script"))
        self.doc("MANUAL.md", "guide/", "How to play Zoomies: a first tune, then every control",
                 "Make a little mess, catch the good bit, put it in a box. The guide to Zoomies, for the browser and the M-VAVE FM-1, with what every knob, key and button does.", "3 AM",
                 "The field guide", '<p class="lede">How to play Zoomies, in your browser or on an FM-1: a first tune, then every knob, key and button.</p>', {"make-your-first-little-mess": "PANCAKE_RUN", "ask-a-cat": "ZED", "keep-something-you-like": "PANCAKE_BOX",
                 "bring-back-a-box": "ZED_BOX", "play-with-other-gear": "PICKLES", "get-to-know-the-household": "G_SOFT",
                 "when-something-feels-wrong": "PICKLES_NAP", "every-control": "ZED_BACK"})
        top = "" if self.package else ('<p class="lede"><strong>Zoomies runs on a real FM-1, and we\'re still testing it.</strong> There\'s nothing to install yet, but the browser '
                                       'version is ready when you are.</p><p class="buttons"><a class="button" href="../play/">Play in your browser</a></p>'
                                       "<p>If you come across a test build, please leave it alone unless you're helping to test and know how to get back.</p>")
        self.doc("INSTALL.md", "install/", "Zoomies firmware for the M-VAVE FM-1: status and how installing works",
                 ("How to install Zoomies on an M-VAVE FM-1: what to back up first, the steps, and the way back to the firmware you have now." if self.package else
                  "Zoomies runs on a real M-VAVE FM-1 and is still being tested, so there's nothing to install yet. Where it stands, what to back up, and the way back."), "BLACK FUR",
                 "Put Zoomies on your FM-1" if self.package else "Still trying it on the real thing.", top,
                 {"before-you-install-keep-what-you-have": "G_BOX", "go-back": "PICKLES_RUN", "if-something-goes-wrong": "PICKLES_NAP"})
        self.doc("SUPPORT.md", "support/", "Zoomies: help, known limits, and what hasn't been checked yet",
                 "Where to get help with Zoomies, what to do if you think you've lost something, and the known limits on an M-VAVE FM-1 and in a browser.", "RAINY WINDOW",
                 "Help, and what to know", '<p class="lede">Where to ask, what to do if something went missing, and what we know doesn\'t work yet.</p>',
                 {"getting-help": "ZED", "if-you-think-youve-lost-something": "PANCAKE_BOX", "on-an-fm-1": "G_BOX", "in-a-browser": "PICKLES_NAP"})
        if self.base_url:
            # (no dates: a host's copy of the history is cut short, so it can't tell when a page last changed, and a wrong date is worse than none)
            (out / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
                                             + "".join(f"  <url><loc>{html.escape(u)}</loc></url>\n" for u in sorted(self.listed)) + "</urlset>\n", encoding="utf-8")
            # (nothing is closed: a crawler has to be able to open a page to see that it says noindex, and to draw the others)
            (out / "robots.txt").write_text(f"User-agent: *\nAllow: /\n\nSitemap: {self.base_url}sitemap.xml\n")
        n = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
        print(f"site: {out}: {len(list(out.rglob('index.html')))} pages, {n / 1e6:.1f} MB, "
              f"{'installer for ' + self.version if self.package else 'no installer'}, "
              f"{'at ' + self.base_url if self.base_url else 'no address yet'}, source {'linked' if self.repo else 'not linked'}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=APP / "build" / "site")
    ap.add_argument("--base-url")
    ap.add_argument("--package", type=Path)
    ap.add_argument("--version")
    ap.add_argument("--repo-public", action="store_true")
    a = ap.parse_args()
    if bool(a.package) != bool(a.version):
        ap.error("--package and --version go together")
    Site(a.out.resolve(), a.base_url, a.package and a.package.resolve(), a.version, a.repo_public).build()

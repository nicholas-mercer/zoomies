#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The website's headline letters, drawn here a pixel at a time and made into a font.

    python3 tools/gen_site_face.py        writes site/fonts/zoomies-pixel.woff2, which is kept: building the site does not need this

Each letter is one pixel thick below. Every stroke is then drawn twice, a pixel apart, which gives uprights of two and leaves the
level strokes at one, like a label printed by a machine that was hit once too often. Ten pixels make an em: 20px text has pixels of 2,
30px of 3, and so on, so use sizes in tens. Needs fontTools and brotli (pip install fonttools brotli)."""
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

OUT = Path(__file__).resolve().parents[1] / "site" / "fonts" / "zoomies-pixel.woff2"
U = 100                                      # font units a pixel
BASE = 7                                     # rows above the line; two more hang below it
# rows from the top of a capital down, parted by "/"
CAPS = {
    "A": ".###./#...#/#...#/#####/#...#/#...#/#...#", "B": "####./#...#/#...#/####./#...#/#...#/####.",
    "C": ".###./#...#/#..../#..../#..../#...#/.###.", "D": "####./#...#/#...#/#...#/#...#/#...#/####.",
    "E": "####/#.../#.../###./#.../#.../####", "F": "####/#.../#.../###./#.../#.../#...",
    "G": ".####/#..../#..../#..##/#...#/#...#/.####", "H": "#...#/#...#/#...#/#####/#...#/#...#/#...#",
    "I": "###/.#./.#./.#./.#./.#./###", "J": "...#/...#/...#/...#/...#/#..#/.##.",
    "K": "#...#/#..#./#.#../##.../#.#../#..#./#...#", "L": "#.../#.../#.../#.../#.../#.../####",
    "M": "#.....#/##...##/#..#..#/#..#..#/#.....#/#.....#/#.....#", "N": "#....#/##...#/#.#..#/#..#.#/#...##/#....#/#....#",
    "O": ".###./#...#/#...#/#...#/#...#/#...#/.###.", "P": "####./#...#/#...#/####./#..../#..../#....",
    "Q": ".###./#...#/#...#/#...#/#...#/#..#./.##.#", "R": "####./#...#/#...#/####./#.#../#..#./#...#",
    "S": ".####/#..../#..../.###./....#/....#/####.", "T": "#####/..#../..#../..#../..#../..#../..#..",
    "U": "#...#/#...#/#...#/#...#/#...#/#...#/.###.", "V": "#...#/#...#/#...#/#...#/.#.#./.#.#./..#..",
    "W": "#.....#/#.....#/#..#..#/#..#..#/#..#..#/#..#..#/.##.##.", "X": "#...#/#...#/.#.#./..#../.#.#./#...#/#...#",
    "Y": "#...#/#...#/.#.#./..#../..#../..#../..#..", "Z": "#####/....#/...#./..#../.#.../#..../#####",
    "0": ".###./#...#/#...#/#...#/#...#/#...#/.###.", "1": ".#./##./.#./.#./.#./.#./###", "2": ".###./#...#/....#/..##./.#.../#..../#####",
    "3": "####./....#/....#/.###./....#/....#/####.", "4": "#..#./#..#./#..#./#####/...#./...#./...#.",
    "5": "#####/#..../####./....#/....#/#...#/.###.", "6": ".###./#..../#..../####./#...#/#...#/.###.",
    "7": "#####/....#/...#./..#../..#../..#../..#..", "8": ".###./#...#/#...#/.###./#...#/#...#/.###.",
    "9": ".###./#...#/#...#/.####/....#/....#/.###.",
    "b": "#..../#..../####./#...#/#...#/#...#/####.", "d": "....#/....#/.####/#...#/#...#/#...#/.####",
    "f": "..##/.#../####/.#../.#../.#../.#..", "h": "#..../#..../####./#...#/#...#/#...#/#...#", "i": "#/./#/#/#/#/#",
    "j": "..#/.../..#/..#/..#/..#/..#/..#/##.", "k": "#..../#..../#..#./#.#../##.../#.#../#..#.", "l": "#./#./#./#./#./#./.#",
    "t": ".#../.#../####/.#../.#../.#../..##",
    "!": "#/#/#/#/#/./#", "?": ".###./#...#/....#/..##./..#../...../..#..", "'": "#/#", '"': "#..#/#..#", "(": ".#/#./#./#./#./#./.#",
    ")": "#./.#/.#/.#/.#/.#/#.", "/": "....#/....#/...#./..#../.#.../#..../#....", "&": ".##.../#..#../#..#../.##.../#..#.#/#...#./.###.#",
    "+": "...../..#../..#../#####/..#../..#..", "-": "..../..../..../####", "%": "##...#/##..#./...#../..#.../.#..../#..##./...##.",
    "#": ".#..#./.#..#./######/.#..#./######/.#..#./.#..#.", "*": "...../#...#/.#.#./#####/.#.#./#...#",
}
LOW = {                                      # and those that start two rows down
    "a": ".###./....#/.####/#...#/.####", "c": ".###/#.../#.../#.../.###", "e": ".###./#...#/#####/#..../.####",
    "g": ".####/#...#/#...#/#...#/.####/....#/.###.", "m": "######./#..#..#/#..#..#/#..#..#/#..#..#", "n": "####./#...#/#...#/#...#/#...#",
    "o": ".###./#...#/#...#/#...#/.###.", "p": "####./#...#/#...#/#...#/####./#..../#....", "q": ".####/#...#/#...#/#...#/.####/....#/....#",
    "r": "#.##/##../#.../#.../#...", "s": ".####/#..../.###./....#/####.", "u": "#...#/#...#/#...#/#...#/.####",
    "v": "#...#/#...#/.#.#./.#.#./..#..", "w": "#..#..#/#..#..#/#..#..#/#..#..#/.##.##.", "x": "#...#/.#.#./..#../.#.#./#...#",
    "y": "#...#/#...#/#...#/#...#/.####/....#/.###.", "z": "#####/...#./..#../.#.../#####", ":": "./#/././#", ";": "../.#/../../.#/#.",
    ".": "././././#", ",": "../../../../.#/#.", "=": "..../####/..../####",
}
CAPS["’"], CAPS["‘"], CAPS["“"], CAPS["”"] = ".#/.#/#.", "#./#./.#", "#..#/#..#", "#..#/#..#"


def thick(rows):
    rows = [[c == "#" for c in r] for r in rows]
    w = max(map(len, rows)) + 1
    return [[(x < len(r) and r[x]) or (0 < x <= len(r) and r[x - 1]) for x in range(w)] for r in rows]


def glyph(rows, top):
    """one rectangle a run, made taller where the runs below are the same"""
    pen, runs = TTGlyphPen(None), {}
    for y, r in enumerate(rows):
        x = 0
        while x < len(r):
            if not r[x]:
                x += 1
                continue
            n = x
            while n < len(r) and r[n]:
                n += 1
            runs.setdefault((x, n), []).append(y)
            x = n
    for (a, b), ys in runs.items():
        while ys:
            y0 = y1 = ys.pop(0)
            while ys and ys[0] == y1 + 1:
                y1 = ys.pop(0)
            hi, lo = (BASE - top - y0) * U, (BASE - top - y1 - 1) * U
            pen.moveTo((a * U, lo)); pen.lineTo((a * U, hi)); pen.lineTo((b * U, hi)); pen.lineTo((b * U, lo)); pen.closePath()
    return pen.glyph(), (len(rows[0]) + 1) * U


def main():
    glyphs, widths, cmap = {".notdef": TTGlyphPen(None).glyph(), "space": TTGlyphPen(None).glyph()}, {".notdef": (400, 0), "space": (400, 0)}, {32: "space", 160: "space"}
    for table, top in ((CAPS, 0), (LOW, 2)):
        for ch, art in table.items():
            name = f"u{ord(ch):04X}"
            glyphs[name], w = glyph(thick(art.split("/")), top)
            widths[name], cmap[ord(ch)] = (w, 0), name
    fb = FontBuilder(10 * U, isTTF=True)
    fb.setupGlyphOrder(list(glyphs))
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyphs)
    fb.setupHorizontalMetrics(widths)
    fb.setupHorizontalHeader(ascent=8 * U, descent=-2 * U)
    fb.setupNameTable({"familyName": "Zoomies Pixel", "styleName": "Regular", "licenseDescription": "GPL-3.0-only, with the rest of Zoomies"})
    fb.setupOS2(sTypoAscender=8 * U, sTypoDescender=-2 * U, sTypoLineGap=0, usWinAscent=8 * U, usWinDescent=2 * U, sxHeight=5 * U, sCapHeight=7 * U)
    fb.setupPost()
    fb.font["head"].created = fb.font["head"].modified = 3849000000             # (the same letters, the same file)
    fb.font.recalcTimestamp = False
    fb.font.flavor = "woff2"
    OUT.parent.mkdir(exist_ok=True)
    fb.save(OUT)
    print(f"{OUT.name}: {len(cmap)} characters, {OUT.stat().st_size} bytes")


if __name__ == "__main__":
    main()

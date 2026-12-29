#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The app's own letters: Barlow Semi Condensed (SIL OFL 1.1, base/assets/fonts), fitted to the screen's pixels.

    python3 tools/gen_type.py            writes app/ui/type.h, which is kept in the repository: a build does not need this

fm1-base's generator (base/tools/gen_font.py) draws each letter as FreeType gives it: hinted up and down, not across. An
upright 1.5 pixels wide then lands on two or three columns, differently for each side of an H, which looks rough on a
screen of 240. Here every letter is drawn FINE times as wide with the same hinting up and down, its uprights are
found, and it is stretched between them, by less than a pixel, so that each one starts on a pixel and is a whole number
of them wide. Letters without uprights (A, V, W, ..) are only shifted. Digits all take the same room.

The format is felucca_font_t's (base/device/gfx.c) as it is without fm1.toml's font_trim and font_pack: asking for either
means teaching it to this too. Needs FreeType's shared library (macOS: brew install freetype)."""
import ctypes as C
import ctypes.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FONTS = ROOT / "base" / "assets" / "fonts"
FINE = 32
PAD = 2
# name, weight, pixels, an upright's width, first, last character, what for
FACES = [
    ("UI_LABEL", "Bold", 14, 2, 32, 90, "the names over the knobs"),
    ("UI_TITLE", "Bold", 22, 3, 32, 90, "where you are, what you are turning, and its value"),
    ("UI_TEXT", "SemiBold", 13, 1, 32, 122, "what it is in other words, and the status"),
    ("UI_BODY", "SemiBold", 15, 2, 32, 122, "what a cat says when asked"),
]
GAMMA = 0.85                    # light on dark looks thinner than it is, blended as the screen's numbers are


def library():
    for p in (ctypes.util.find_library("freetype"), "/opt/homebrew/lib/libfreetype.dylib", "/usr/local/lib/libfreetype.dylib",
              str(Path(sys.prefix) / "lib/libfreetype.dylib"), "libfreetype.so.6"):
        try:
            if p:
                return C.CDLL(p)
        except OSError:
            pass
    raise SystemExit("gen_type: no FreeType library")


def at(p, off, t):
    return C.cast(p + off, C.POINTER(t))[0]


class Face:
    def __init__(self, ft, path, px):
        self.ft, lib, face = ft, C.c_void_p(), C.c_void_p()
        ok = ft.FT_Init_FreeType(C.byref(lib)) or ft.FT_New_Face(lib, str(path).encode(), C.c_long(0), C.byref(face))
        if ok or ft.FT_Set_Pixel_Sizes(face, px * FINE, px):
            raise SystemExit(f"gen_type: {path}")
        self.f = face

    def fine(self, ch):
        """-> (rows {y above the baseline: {x in 1/FINE pixels: alpha}}, the advance in 1/FINE pixels)"""
        if self.ft.FT_Load_Char(self.f, C.c_ulong(ord(ch)), C.c_int(4)):       # FT_LOAD_RENDER
            raise SystemExit(f"gen_type: no {ch!r}")
        g = at(self.f.value, 152, C.c_void_p)                                   # face->glyph; 64-bit FreeType 2 layout
        n, w, pitch = at(g, 152, C.c_uint), at(g, 156, C.c_uint), at(g, 160, C.c_int)
        buf, left, top = at(g, 168, C.c_void_p), at(g, 192, C.c_int), at(g, 196, C.c_int)
        px = C.string_at(buf, n * pitch) if n and w else b""
        return [(top - y, left, px[y * pitch:y * pitch + w]) for y in range(n)], at(g, 128, C.c_long) / 64


def uprights(rows, n_min):
    """[(left, right)] in 1/FINE pixels: straight edges at least n_min rows tall, paired"""
    ups, downs = {}, {}
    for _, left, a in rows:
        on = False
        for i, v in enumerate(a + b"\0"):
            if (v > 127) != on:
                on = not on
                (ups if on else downs).setdefault(left + i, 0)
                (ups if on else downs)[left + i] += 1

    def peaks(d):
        out = []
        for x in sorted(d):
            near = sum(d.get(x + k, 0) for k in range(-2, 3))
            if near >= n_min and (not out or x - out[-1][0] > FINE // 3 or near > out[-1][1]):
                if out and x - out[-1][0] <= FINE // 3:
                    out.pop()
                out.append((x, near))
        return [x for x, _ in out]
    ls, rs, out = peaks(ups), peaks(downs), []
    for x in ls:
        r = [y for y in rs if y > x + FINE // 2]
        if r and r[0] - x < 4 * FINE and (not out or x > out[-1][1]):
            out.append((x, r[0]))
    return out


def fit(rows, adv, stem):
    """the stretch: [(from in 1/FINE pixels, to in pixels)] and the advance in pixels"""
    if not rows:
        return [(0, 0), (1, 1 / FINE)], round(adv / FINE)
    n = len(rows)
    st = uprights(rows, max(4, n * 0.42))
    x0 = min(left + next(i for i, v in enumerate(a) if v > 60) for _, left, a in rows if max(a) > 60)
    x1 = max(left + max(i for i, v in enumerate(a) if v > 60) + 1 for _, left, a in rows if max(a) > 60)
    a = round(adv / FINE)
    if not st:                                               # centred in its room, on the half pixel that looks sharpest
        return [(0, (a - adv / FINE) / 2), (FINE, (a - adv / FINE) / 2 + 1)], a
    pts, end = [], None
    for l, r in st:
        to = max(round(l / FINE), 1) if end is None else end[1] + max(1, round((l - end[0]) / FINE))
        pts += [(l, to), (r, to + stem)]
        end = (r, to + stem)
    after = max(1, round((adv - end[0]) / FINE)) if x1 - end[0] < FINE * 0.4 else (adv - end[0]) / FINE
    return pts, round(end[1] + after)


def warp(pts, x):
    if x <= pts[0][0]:
        return pts[0][1] - (pts[0][0] - x) / FINE
    for (a, b), (c, d) in zip(pts, pts[1:]):
        if x <= c:
            return b + (d - b) * (x - a) / (c - a)
    return pts[-1][1] + (x - pts[-1][0]) / FINE


def letter(rows, pts, adv, top, h):
    bw = adv + 2 * PAD
    cell = [[0.0] * bw for _ in range(h)]
    for up, left, a in rows:
        y = top - up
        for i, v in enumerate(a):
            if not v or not 0 <= y < h:
                continue
            p, q = warp(pts, left + i) + PAD, warp(pts, left + i + 1) + PAD
            k = int(p)
            while k < q:                                     # the part of each pixel this sliver covers
                part = min(q, k + 1) - max(p, k)
                if part > 0 and 0 <= k < bw:
                    cell[y][k] += part * v / 255
                k += 1
    return [[min(15, round(15 * min(1.0, v) ** GAMMA)) if v > 0.03 else 0 for v in r] for r in cell]


def main(out):
    ft = library()
    lines = ["/* generated by tools/gen_type.py from Barlow Semi Condensed. Copyright 2017 The Barlow Project Authors",
             " * (https://github.com/jpt/barlow), SIL Open Font License 1.1: base/assets/fonts/Barlow-OFL.txt */", "#pragma once", ""]
    total = 0
    for name, weight, px, stem, first, last, what in FACES:
        face = Face(ft, FONTS / f"BarlowSemiCondensed-{weight}.ttf", px)
        fine = {chr(c): face.fine(chr(c)) for c in range(first, last + 1)}
        top = max(r[0][0] for r, _ in (fine[c] for c in "AHO8(") if r) + 1
        low = min(r[-1][0] for r, _ in (fine[c] for c in "Q,(" + ("gjpy" if last > 96 else "")))
        h = top - low + 2
        cells = {}
        for ch, (rows, adv) in fine.items():
            pts, a = fit(rows, adv, stem)
            cells[ch] = [a, pts, rows]
        room = max(cells[d][0] for d in "023456789")         # digits: the same room each, so a value stands still
        for d in "0123456789":
            a, pts, _ = cells[d]
            cells[d][:2] = [room, [(x, y + (room - a) // 2) for x, y in pts]]
        data, offs, advs = [], [], []
        for c in range(first, last + 1):
            a, pts, rows = cells[chr(c)]
            offs.append(len(data))
            advs.append(a)
            for r in letter(rows, pts, a, top, h):
                r = r + [0]
                data += [r[x] << 4 | r[x + 1] for x in range(0, a + 2 * PAD, 2)]
        cap = [y for y, r in enumerate(letter(*[cells["H"][k] for k in (2, 1, 0)], top, h)) if any(r)]
        lines.append(f"/* {what}: {weight} {px} */")
        lines.append(f"#define {name}_TOP {cap[0]}  /* rows over a capital, .. */")
        lines.append(f"#define {name}_CAP {len(cap)}  /* .. and its height */")
        lines.append(f"static const uint8_t {name}_DATA[{len(data)}] = {{")
        lines += ["    " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40)] + ["};"]
        lines.append(f"static const uint16_t {name}_OFF[{len(offs)}] = {{" + ",".join(map(str, offs)) + "};")
        lines.append(f"static const uint8_t {name}_ADV[{len(advs)}] = {{" + ",".join(map(str, advs)) + "};")
        lines.append(f"static const uint8_t {name}_BW[{len(advs)}] = {{" + ",".join(str(a + 2 * PAD) for a in advs) + "};")
        lines.append(f"static const felucca_font_t {name} = {{{h}, {PAD}, {first}, {last}, {name}_ADV, {name}_BW, {name}_OFF, {name}_DATA}};")
        lines.append("")
        size = len(data) + 4 * len(advs)
        total += size
        print(f"{name}: {weight} {px}px, cell {h}, capitals {len(cap)}, digits {room} wide, {size} B")
    print(f"{total} B")
    Path(out).write_text("\n".join(lines))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT / "app" / "ui" / "type.h")

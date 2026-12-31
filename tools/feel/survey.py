#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What WIGGLE, TOUCH and the four big knobs do, quarter by quarter, in every place: docs/movement-and-touch/BASELINE.md.

    python3 tools/feel/survey.py [--move 0|1|2] [--touch 0|1|2] [--as NAME]       two minutes; app/build/feel/survey-NAME.json, and a table

Each knob at 0, 25, 50, 75, 100, everything else as the place comes. Three ways of hearing it: Pancake alone and dry, Zed alone and dry, and the whole band with its room.
What is said is how far apart two neighbours are: the level of each octave in each 12 ms, in dB, over what is within 50 dB of the loudest. Under about 1 is next to nothing. It counts
a change; it doesn't say whether it's a good one, and a knob that has nothing left to do at its end can be quite right."""
import argparse
import json
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from common import KNOB, OUT, PLACE, compile_, load, render  # noqa: E402

LOOK = [0, 1, 2, 3, 12, 13, 14, 15, 16, 17, 18]                     # the four; SOFT LENGTH TAIL SNAP; SPEED AMOUNT WHERE
AT = [0, 25, 50, 75, 100]
SOLO = {"pancake": "lead", "zed": "spark"}
NOTES = {"pancake": [(0.3, 57, 0.8, 0.12), (0.8, 60, 0.45, 0.12), (1.3, 64, 0.9, 0.25), (2.0, 60, 0.8, 1.6)], "zed": [(0.3, 72, 0.8, 0.1), (0.8, 76, 0.45, 0.1), (1.3, 79, 0.9, 0.2), (2.0, 76, 0.8, 0.8)]}


def bands(x):
    """dB, octave by octave from 63 Hz, every 12 ms, each ear and then the two together"""
    n, hop = 2048, 512
    w = np.hanning(n)
    k = 1 + (len(x) - n) // hop
    at = np.arange(n)[None] + hop * np.arange(k)[:, None]
    p = sum(np.abs(np.fft.rfft(x[:, c][at] * w, axis=1)) ** 2 for c in (0, 1))
    f = np.fft.rfftfreq(n, 1 / 44100)
    return np.stack([p[:, (f >= a) & (f < 2 * a)].sum(axis=1) for a in (44, 88, 177, 355, 710, 1420, 2840, 5680, 11360)], 1)


def apart(a, b):
    top = max(a.max(), b.max()) * 1e-5
    seen = (a > top) | (b > top)
    d = 10 * np.log10(np.maximum(a, top) / np.maximum(b, top))
    return float(np.sqrt(np.mean(d[seen] ** 2))) if seen.any() else 0.0


def one(job):
    tool, v, way, k, at = job
    more = {f"p{k}": at}
    if k in (16, 18) and way != "mix":
        more["p17"] = 60                                             # (SPEED and WHERE are only heard with some AMOUNT)
    with tempfile.TemporaryDirectory() as t:
        if way == "mix":
            x = load(render(tool, Path(t) / "a.wav", vibe=v, seed=21, secs=8, song=0, **more))
        else:
            say = ",".join(f"{s}:{SOLO[way]}:{n}:{vel}:{long}" for s, n, vel, long in NOTES[way])
            amount = more.get("p17", at if k == 17 else None)
            x = load(render(tool, Path(t) / "a.wav", vibe=v, secs=5, dry=1, p24=80, p25=80, say=(f"0:knob:17:{amount / 100}:0," if amount is not None else "0:knob:17:OWN:0,") + say, own_amount=True, **more))
    b = bands(x)
    return job, b.astype(np.float32), float(10 * np.log10(np.mean(x ** 2) + 1e-12))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--move", type=int, default=0)
    ap.add_argument("--touch", type=int, default=0)
    ap.add_argument("--as", dest="name")
    a = ap.parse_args()
    tool = compile_(a.move, a.touch)
    jobs = [(tool, v, way, k, at) for v in range(9) for way in ("pancake", "zed", "mix") for k in LOOK for at in AT]
    got = {}
    with ProcessPoolExecutor(6) as pool:
        for (_, v, way, k, at), b, level in pool.map(one, jobs, chunksize=8):
            got[v, way, k, at] = b, level
    out = {}
    for k in LOOK:
        print(f"\n{KNOB[k]:8}" + "".join(f"{w:^30}" for w in ("Pancake alone", "Zed alone", "everybody")) + "   level at 0, 50, 100: everybody")
        for v in range(9):
            row = []
            for way in ("pancake", "zed", "mix"):
                q = [round(apart(got[v, way, k, x][0], got[v, way, k, y][0]), 1) for x, y in zip(AT, AT[1:])]
                out[f"{PLACE[v]}/{way}/{KNOB[k]}"] = {"quarters": q, "level": [round(got[v, way, k, x][1], 1) for x in AT]}
                row.append("  ".join(f"{x:5.1f}" for x in q))
            print(f"  {PLACE[v]:15}" + " | ".join(row) + "   " + " ".join(f"{got[v, 'mix', k, x][1]:6.1f}" for x in (0, 50, 100)))
    to = OUT / f"survey-{a.name or f'{a.move}{a.touch}'}.json"
    to.write_text(json.dumps(out, indent=1))
    print("\n" + str(to))


if __name__ == "__main__":
    main()

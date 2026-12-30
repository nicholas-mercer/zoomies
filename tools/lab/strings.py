#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A string up the keyboard, dry, one at a time: how far out, how loud at first, how long to a tenth, how many of its partials fit under half the rate, and how its second one
stands against the first over a second. The second may fall off as notes get higher, but evenly: a jump from one note to the next is the line reading between its frames badly.
    strings.py [RENDER ...]          (default app/build/lab/render; tools/listen/character.sh builds it). The music never asks for more than note 103 (fold_note in music.c)"""
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

import detect as d

NOTES = (60, 72, 79, 82, 84, 86, 88, 90, 91, 93, 94, 96, 98, 100, 101, 103)


def one(job):
    tool, vibe, who, n = job
    with tempfile.TemporaryDirectory() as t:
        subprocess.run([tool, f"out={t}/a.wav", "bits=24", f"vibe={vibe}", "secs=2.5", "dry=1", "p5=0", "p10=0", "p13=90", "p14=90", "p17=0", f"say=0.2:{who}:{n}:0.8:1.8"], check=True, capture_output=True)
        x = d.load(Path(f"{t}/a.wav"))[:, 0]
    f = 440 * 2 ** ((n - 69) / 12)
    s = x[int(0.22 * d.FS):int(1.22 * d.FS)]
    p, at = np.abs(np.fft.rfft(s * np.hanning(len(s)))) ** 2, np.fft.rfftfreq(len(s), 1 / d.FS)
    level = np.array([d.db(d.rms(x[int((0.21 + 0.02 * i) * d.FS):int((0.23 + 0.02 * i) * d.FS)])) for i in range(80)])
    low = np.flatnonzero(level < level[:3].max() - 20)
    near = [10 * np.log10(p[abs(at - f * k) < 0.12 * f].max() + 1e-20) for k in (1, 2)]
    return f"{n:5} {1200 * np.log2(d.pitch(s, f) / f):6.1f} cents {d.db(d.rms(x[int(0.21 * d.FS):int(0.31 * d.FS)])):6.1f} dB   to a tenth {f'{low[0] * 0.02:4.2f} s' if len(low) else 'over 1.6 s':>10}   fit {int(d.FS / 2 / f):3}   second {near[1] - near[0]:6.1f} dB"


if __name__ == "__main__":
    for tool in sys.argv[1:] or ["app/build/lab/render"]:
        for vibe, who, name in ((3, "lead", "SUNBEAM, Pancake"), (0, "spark", "BIG ROOM, Zed"), (6, "spark", "RAINY WINDOW, Zed")):
            with ThreadPoolExecutor(6) as pool:
                print(tool, name, *pool.map(one, [(tool, vibe, who, n) for n in NOTES]), sep="\n")

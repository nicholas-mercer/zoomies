# SPDX-License-Identifier: GPL-3.0-only
"""What the tools here share: the renderer of tools/listen built from this app/ with the numbers of app/trial.h in it, a phrase that is the same in every place, and what can be
measured of a clip. docs/character-and-performance/README.md"""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/trial"
sys.path[:0] = [str(ROOT / "tools/lab"), str(ROOT / "tools")]
from detect import FS, load  # noqa: E402, F401

PLACE = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
SHELF = [0, 1, 2, 3, 4, 8, 6, 7]                                     # app/vibes.h SHELF: TOY BOX (5) is not on it
FLAGS = "-O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -DLAB -ffp-contract=off -Ibase/include -Ibase/device".split()


def compile_(worlds=0, punch=0, app=ROOT / "app", perform=0):
    """-> render, with TRIAL_WORLDS, TRIAL_PUNCH and TRIAL_PERFORM as given. (0, 0) is the instrument of before them; (15, 1) the ordinary one"""
    OUT.mkdir(parents=True, exist_ok=True)
    to = OUT / (f"render-w{worlds}p{punch}" + "-perform" * perform)
    cmd = [os.environ.get("CC", "cc"), *FLAGS, f"-DTRIAL_WORLDS={worlds}", f"-DTRIAL_PUNCH={punch}", *([f"-DTRIAL_PERFORM={perform}"] if perform else []), f"-I{app}", "-o", to, "tools/listen/render.c", app / "sound/sound.c", app / "save/creation.c",
           app / "music/music.c", "-lm"]
    was, now = to.with_suffix(".from"), hashlib.sha256(repr(cmd).encode())
    for f in sorted([*app.glob("*.h"), *(f for d in ("sound", "music", "save", "trial") for f in (app / d).glob("*.[ch]")), *(ROOT / "tools/listen").glob("*.[ch]")]):
        now.update(f.read_bytes())
    if to.exists() and was.exists() and was.read_text() == now.hexdigest():
        return to
    subprocess.run(cmd, cwd=ROOT, check=True)
    was.write_text(now.hexdigest())
    return to


def render(tool, wav, **a):
    subprocess.run([tool, f"out={wav}", "bits=24", *(f"{k}={v}" for k, v in a.items())], check=True, capture_output=True)
    return wav


# One phrase for every place: the same notes, lengths and loudness, whatever the place would have played itself. Four bars at 100, in A minor, all four of them.
BEAT = 0.6
LEAD = [(0, 69, .9, 1), (1, 72, .7, .5), (1.5, 76, .8, .5), (2, 74, .7, 1), (3, 72, .6, .5), (3.5, 69, .8, .5), (4, 67, .9, 1.5), (6, 64, .7, .5), (6.5, 67, .7, .5), (7, 69, .9, 1),
        (8, 76, .9, .25), (8.25, 74, .6, .25), (8.5, 72, .7, .25), (8.75, 69, .6, .25), (9, 72, .8, 1), (10, 69, .7, 2), (12, 60, .9, .5), (12.5, 64, .7, .5), (13, 67, .8, .5), (13.5, 72, .9, 2)]
SPARK = [(0.5, 88, .6, .25), (2.5, 84, .7, .25), (4.75, 81, .5, .25), (5.5, 88, .7, .25), (7.5, 91, .6, .25), (9.5, 84, .6, .25), (11, 88, .7, .25), (11.5, 93, .5, .25), (14.5, 84, .6, .25)]
BASS = [(0, 45, .9, 1.5), (2, 45, .7, .75), (3, 52, .7, .75), (4, 41, .9, 1.5), (6, 41, .7, .75), (7, 43, .8, .75), (8, 48, .9, 1.5), (10, 48, .7, .75), (11, 52, .7, .75), (12, 43, .9, 3)]
CHORD = [(0, (57, 60, 64)), (4, (53, 57, 60)), (8, (55, 60, 64)), (12, (55, 59, 62))]
PARTS = ("lead", "spark", "bass", "chord")


def phrase(parts=PARTS, start=0.5):
    say = []
    for name, notes in (("lead", LEAD), ("spark", SPARK), ("bass", BASS)):
        if name in parts:
            say += [(start + b * BEAT, f"{name}:{n}:{v}:{round(d * BEAT * 0.9, 3)}") for b, n, v, d in notes]
    if "chord" in parts:
        for b, notes in CHORD:
            say += [(start + b * BEAT + 0.0001 * i, f"chord:{n}:0.71:{i}") for i, n in enumerate(notes)]
        say.append((start + 15.5 * BEAT, "chord:0:0:0"))
    say.append((start + 16 * BEAT, "rest:0:0:0"))
    return ",".join(f"{t:.4f}:{w}" for t, w in sorted(say, key=lambda x: x[0]))


def measure(x):
    """a clip -> numbers that say how it is, never whether it is good"""
    m = x.mean(axis=1)
    s = (x[:, 0] - x[:, 1]) / 2
    f, p = signal.welch(m, FS, nperseg=8192)
    p = p + 1e-20
    band = lambda lo, hi: float(p[(f >= lo) & (f < hi)].sum())  # noqa: E731
    tot = band(20, 20000)
    cum = np.cumsum(p[(f >= 20)]) / p[f >= 20].sum()
    env = np.sqrt(signal.resample_poly(m * m, 1, 441) .clip(0))            # 100 a second
    env = env / (env.max() + 1e-12)
    rise = np.diff(env).clip(0)
    fe, pe = signal.welch(env - env.mean(), 100, nperseg=min(512, len(env)))
    return {"rms dB": round(10 * np.log10(np.mean(x * x) + 1e-12), 1), "peak dB": round(20 * np.log10(np.abs(x).max() + 1e-9), 1),
            "crest dB": round(20 * np.log10(np.abs(x).max() / (np.sqrt(np.mean(x * x)) + 1e-9) + 1e-9), 1),
            "centre Hz": round(float((f * p).sum() / p.sum())), "85% below Hz": round(float(f[f >= 20][np.searchsorted(cum, 0.85)])),
            "under 120 Hz %": round(100 * band(20, 120) / tot, 1), "120-800 %": round(100 * band(120, 800) / tot, 1), "800-4k %": round(100 * band(800, 4000) / tot, 1), "over 4k %": round(100 * band(4000, 20000) / tot, 2),
            "side/mid dB": round(10 * np.log10((np.mean(s * s) + 1e-14) / (np.mean(m * m) + 1e-14)), 1),
            "mono loss dB": round(10 * np.log10((np.mean(m * m) + 1e-14) / ((np.mean(x[:, 0] ** 2) + np.mean(x[:, 1] ** 2)) / 2 + 1e-14)), 2),
            "attack sharpness": round(float(np.percentile(rise, 99) * 100), 1), "filled %": round(float(100 * np.mean(env > 0.1))),
            "moves 0.5-8 Hz %": round(float(100 * pe[(fe >= 0.5) & (fe <= 8)].sum() / (pe.sum() + 1e-20)))}

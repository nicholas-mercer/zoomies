# SPDX-License-Identifier: GPL-3.0-only
"""What the baseline, the evaluation and the listening page share: the rhythms, the places, the probe (docs/borrow-my-groove/README.md).

Every rhythm here was made up for this: steps of a sixteenth from where the hand begins, a white key each. None is from a record, a book or a collection."""
import os
import subprocess
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "app/build/groove"
TICKS, BAR = 24, 384
CFLAGS = "-O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device -Iapp".split()
# app/vibes.h's number, its name, what kind of place it is for this
PLACES = [(7, "LASER POINTER", "rhythmic"), (6, "RAINY WINDOW", "sparse"), (8, "UNDER THE SOFA", "bass-led")]
KIND = ["tune", "sparkles", "bass", "chords", "yarn"]

# (step, key): the hand's rhythm. "one key" is what somebody taps who is not choosing notes
RHYTHMS = {
    "one key, six taps": [(0, 4), (3, 4), (5, 4), (8, 4), (11, 4), (14, 4)],
    "one key, with a breath": [(0, 4), (2, 4), (3, 4), (9, 4), (11, 4), (12, 4)],          # six steps of nothing in the middle, and meant
    "one key, then thinking": [(0, 4), (2, 4), (3, 4), (13, 4), (15, 4), (16, 4)],         # ten steps of nothing: is it one thing said, or two?
    "one key, on and off the beat": [(0, 4), (4, 4), (6, 4), (7, 4), (10, 4), (12, 4)],
    "sparse, three taps": [(0, 6), (6, 6), (12, 6)],
    "very sparse, two taps": [(0, 6), (10, 6)],
    "a burst, all over the keys": [(i, k) for i, k in enumerate([2, 5, 7, 4, 9, 6, 3, 8, 10, 5, 7, 2, 4, 6])],
    "a little tune": [(0, 4), (3, 6), (6, 7), (8, 4), (12, 9)],
}
# a hand is never on the step: ticks early or late, the same every time so that two runs can be held against each other
LOOSE = [0, 3, -2, 4, -3, 1, 5, -4, 2, -1, 3, -5, 0, 4]


def taps(rhythm, at_bar=4.0, loose=True, again=None):
    """-> [(tick, key)], from that bar. again: the same once more, that many steps after it began"""
    out = [(int(at_bar * BAR) + s * TICKS + (LOOSE[i % len(LOOSE)] if loose else 0), k) for i, (s, k) in enumerate(rhythm)]
    if again:
        out += [(t + again * TICKS, k) for t, k in out]
    return out


def shuffled(rhythm, salt=1):
    """the control: as many taps in the same stretch of time, the first and the last where they were, the ones between somewhere else. Never the same rhythm"""
    steps = [s for s, _ in rhythm]
    first, last, inner = steps[0], steps[-1], len(steps) - 2
    free = [s for s in range(first + 1, last)]
    x, best = 12345 + salt * 7919 + sum(steps) * 31, None
    for _ in range(200):
        pick = []
        pool = list(free)
        for _ in range(inner):
            x = (x * 1103515245 + 12345) & 0x7FFFFFFF
            pick.append(pool.pop(x % len(pool)))
        cand = [first, *sorted(pick), last]
        same = len(set(cand) & set(steps))
        if cand != steps and (best is None or same < best[0]):
            best = (same, cand)
    return [(s, k) for s, (_, k) in zip(best[1], rhythm)] if best else rhythm


def probe(groove=0):
    """the music alone, with the experiment in it or not"""
    to = BUILD / f"probe{groove}"
    src = [ROOT / "tools/groove/probe.c", ROOT / "app/save/creation.c", ROOT / "app/music/music.c"]
    if not to.exists() or any(p.stat().st_mtime > to.stat().st_mtime for p in [*src, *(ROOT / "app/music").glob("*.h"), ROOT / "app/trial.h"]):
        BUILD.mkdir(parents=True, exist_ok=True)
        subprocess.run([os.environ.get("CC", "cc"), *CFLAGS, f"-DTRIAL_GROOVE={groove}", "-o", to, *src], cwd=ROOT, check=True)
    return to


def run(tool, vibe, seed, bars, tapped=(), arm=(), **more):
    """-> notes [(tick, kind, note, vel, len)], bars [(bar, mine, nheard, reply, aloft, hash, ...)], signs [(tick, what, arg)], head"""
    args = [str(tool), str(vibe), str(seed), str(bars)]
    if tapped:
        args.append("taps=" + ",".join(f"{t}:{k}" for t, k in tapped))
    if arm:
        args.append("arm=" + ",".join(f"{t}:{w}" for t, w in arm))
    args += [f"{k}={v}" for k, v in more.items()]
    notes, ends, signs, head, most = [], [], [], None, (0, 0)
    for line in subprocess.run(args, check=True, capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if f[0] == "n":
            notes.append(tuple(map(int, f[1:])))
        elif f[0] == "b":
            ends.append((int(f[1]), int(f[2]), int(f[3]), int(f[4]), int(f[5]), f[6], *map(int, f[7:])))
        elif f[0] == "g":
            signs.append(tuple(map(int, f[1:])))
        elif f[0] == "m":
            most = tuple(map(int, f[1:]))
        else:
            head = list(map(int, f[1:]))
    return notes, ends, signs, (head, most)


def extra(notes, plain, kinds=range(5), since=0):
    """what is in one and not in the other, note for note: (only here, only there)"""
    a = Counter(n for n in notes if n[1] in kinds and n[0] >= since)
    b = Counter(n for n in plain if n[1] in kinds and n[0] >= since)
    return sorted((a - b).elements()), sorted((b - a).elements())


def step_of(tick):
    return (tick + TICKS // 2) // TICKS


def gaps(steps):
    return [b - a for a, b in zip(steps, steps[1:])]

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How different fresh tunes are, and what a tune does with itself, in numbers: study.py [dev|held]

What happens, not whether it is good. Nothing is chosen by these, and no number here is one to make as big as it goes: so beside the two builds stand two controls
that are known. `stable`: one tune of a place, over and over, for every seed. `shuffled`: this build's own notes at any time. The first can't be told from
its neighbour, the second is as different as can be and makes no sense: a build has to be different between tunes AND make sense within one.
dev: the seeds it was made with. held: others, for looking once it was done. (7001 and 8001 were the first of those, and were looked at before the rhythms were
widened. So the numbers that count are now from 12001 on.) before: 26194ca. last: 3667f14, the first of this engine. baseline.sh makes both."""
import concurrent.futures
import random
import subprocess
import sys
from statistics import mean, pstdev

NAME = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
SHELF = [0, 1, 2, 3, 4, 8, 6, 7]
SEEDS = {"dev": 201, "held": 12001}[sys.argv[1] if len(sys.argv) > 1 else "dev"]
MANY, BARS = 24, 128
STEP, BAR = 24, 384


def read(tool, vibe, *more):
    said = subprocess.run([tool, str(vibe), str(SEEDS), str(MANY), str(BARS), *more], capture_output=True, text=True, check=True).stdout
    tunes = []
    for line in said.splitlines():
        if line[0] == "=":
            tunes.append([])
        else:
            tunes[-1].append(tuple(map(int, line.split())))
    return tunes


def lead(tune, vibe):                    # whoever has the tune: a set of (step, note); and the bass, the sparkles
    who = 2 if vibe == 8 else 0
    grid = [{}, {}, {}, {}]
    for t, kind, note, vel, _ in tune:
        s = (t + 8) // STEP              # (up to 8 ticks early or 15 late is that step)
        if kind == 3:
            grid[3].setdefault(s, set()).add(note % 12)
        else:
            grid[0 if kind == who else 2 if kind in (0, 2) else 1][s] = (note, vel)
    return grid


def jaccard(a, b):
    return len(a & b) / len(a | b) if a | b else 1.0


def look(grids):
    """between tunes: the first sixteen bars after they are up. within: over 128 bars"""
    r = {}
    first = [{s for s in g[0] if s < 256} for g in grids]
    start = [min(f) // 16 * 16 if f else 0 for f in first]
    rhythm = [{s - a for s in g[0] if a <= s < a + 64} for g, a in zip(grids, start)]
    notes = [{(s - a, g[0][s][0] % 12) for s in g[0] if a <= s < a + 64} for g, a in zip(grids, start)]
    pairs = [(i, j) for i in range(len(grids)) for j in range(i)]
    r["two tunes: same rhythm"] = mean(jaccard(rhythm[i], rhythm[j]) for i, j in pairs)
    r["two tunes: same notes"] = mean(jaccard(notes[i], notes[j]) for i, j in pairs)
    r["nearest neighbour, rhythm"] = mean(max(jaccard(rhythm[i], rhythm[j]) for j in range(len(grids)) if j != i) for i in range(len(grids)))
    low = [{s - a for s in g[2] if a <= s < a + 64} for g, a in zip(grids, start)]
    r["two tunes: same bass rhythm"] = mean(jaccard(low[i], low[j]) for i, j in pairs)
    dens = [len(x) / 4 for x in rhythm]
    r["tune notes a bar, spread"] = pstdev(dens)
    r["tune notes a bar"] = mean(dens)
    regs = [mean(g[0][s][0] for s in g[0]) if g[0] else 0 for g in grids]
    r["height, spread in semitones"] = pstdev(regs)
    r["ways to begin (of 24)"] = len({tuple(any(s < 32 for s in g[k]) for k in range(4)) for g in grids})
    again, home, bars_, vels, rub, beats, lock = [], [], [], [], 0, 0, []
    for g in grids:
        got = [frozenset((s % 16, g[0][s][0] % 12) for s in range(b * 16, b * 16 + 16) if s in g[0]) for b in range(BARS)]
        full = [x for x in got if x]
        for b in range(4, BARS):         # heard in the last four bars already?
            if got[b]:
                again.append(max(jaccard(got[b], x) for x in got[b - 4:b]))
        bars_.append(len(set(full)))
        opening = [x for x in got[:16] if x]
        home.append(mean(max(jaccard(x, o) for o in opening) for x in full[-16:]) if opening and full else 0)
        v = [g[0][s][1] for s in g[0]]
        vels.append(pstdev(v) if len(v) > 1 else 0)
        chord = set()
        for s in range(BARS * 16):
            chord = g[3].get(s, chord)
            if s % 4 == 0 and s in g[0] and chord:
                beats += 1
                rub += any((g[0][s][0] - c) % 12 in (1, 11) for c in chord)
        if g[2]:
            lock.append(len(g[2].keys() & g[0].keys()) / len(g[2]))
    r["a bar was heard in the last four"] = mean(again)
    r["the end is still the beginning"] = mean(home)
    r["different bars, of 128"] = mean(bars_)
    r["accents, spread in velocity"] = mean(vels)
    r["on a beat, rubs against the chord"] = rub / max(beats, 1)
    for k, what in enumerate(("tune", "sparkles", "bass", "chords")):
        r["full: " + what] = mean(len(g[k]) for g in grids) / BARS
    r["bass with the tune, spread"] = pstdev(lock) if lock else 0
    return r


def one(vibe):
    out = {"before": [lead(t, vibe) for t in read("app/build/listen/events_before", vibe)], "last": [lead(t, vibe) for t in read("app/build/listen/events_last", vibe)], "now": [lead(t, vibe) for t in read("app/build/listen/events", vibe)]}
    out["stable"] = [out["now"][0]] * MANY
    dice = random.Random(vibe)
    mixed = []
    for g in out["now"]:
        new = [{}, {}, {}, g[3]]
        for k in range(3):
            v = list(g[k].values())
            dice.shuffle(v)
            new[k] = dict(zip(dice.sample(range(BARS * 16), len(v)), v))
        mixed.append(new)
    out["shuffled"] = mixed
    return {k: look(v) for k, v in out.items()}


if __name__ == "__main__":
    with concurrent.futures.ProcessPoolExecutor(6) as pool:
        got = dict(zip(SHELF, pool.map(one, SHELF)))
    kinds = ["before", "last", "now", "stable", "shuffled"]
    print(f"seeds {SEEDS} to {SEEDS + MANY - 1}, {len(SHELF)} places, {BARS} bars each\n")
    print("| | " + " | ".join(kinds) + " |\n|" + " --- |" * 6)
    for m in (m for m in got[0]["now"] if not m.startswith("full")):
        print(f"| {m} | " + " | ".join(f"{mean(got[v][k][m] for v in SHELF):.2f}" for k in kinds) + " |")
    print("\nand by place, `two tunes: same rhythm` and `nearest neighbour, rhythm`, before, last and now:\n")
    for v in SHELF:
        print(f"- {NAME[v]}: " + ", ".join(" ".join(f"{got[v][k][m]:.2f}" for k in kinds[:3]) for m in ("two tunes: same rhythm", "nearest neighbour, rhythm")))
    print("\nHow full each place is, a bar: before, last, now:\n\n| | tune | sparkles | bass | chord strikes |\n| --- | --- | --- | --- | --- |")
    for v in SHELF:
        print(f"| {NAME[v]} | " + " | ".join(", ".join(f"{got[v][k][m]:.1f}" for k in kinds[:3]) for m in ("full: tune", "full: sparkles", "full: bass", "full: chords")) + " |")

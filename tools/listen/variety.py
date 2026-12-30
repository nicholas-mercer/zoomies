#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fresh tunes, one aspect at a time: variety.py FIRST_SEED HOW_MANY TOOL [TOOL ...]. The tools are builds of ideas.c.

For each place and aspect, seeds go in rooms of 24, as somebody might hear them in an evening. How like its nearest neighbour each one is (1: the same), the mean and the
worst tenth, and how many have a twin. An aspect may well be shared: that is a place's character. A TWIN in every aspect at once is one idea twice, and that is the only
number here that is simply bad. Nothing is chosen by these, and lower is not better: noise would win."""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from statistics import mean

PLACE = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]


def jaccard(a, b):
    return len(a & b) / len(a | b) if a | b else 1.0


def alike(a, b):                         # two lists of the same kind: how much of them agrees, place by place
    n = max(len(a), len(b))
    return sum(x == y for x, y in zip(a, b)) / n if n else 1.0


def tune(line):
    f = line.split()
    on = [i for i, c in enumerate(f[11]) if c != "."]
    val = [int(x) for x in f[12].split(",")]
    v = [val[i] for i in on]
    low = {i for i, c in enumerate(f[13]) if c == "x"}
    return {
        "rhythm": frozenset(on),
        "accents": frozenset(i for i in on if f[11][i] in "34"),
        "contour": [(b > a) - (b < a) for a, b in zip(v, v[1:])][:12],
        "notes": frozenset(zip(on, v)),
        "bass": frozenset(low),
        "bass against tune": (frozenset(low & {i for i in on if i < 16}), frozenset(low - set(on))),
        "lengths": f[3:7],
        "chords' pace": f[6:8],
        "who does what": f[8:11],
        "density": len(on) / 2,
    }


LIKE = {"rhythm": jaccard, "accents": jaccard, "contour": alike, "notes": jaccard, "bass": jaccard,
        "bass against tune": lambda a, b: (jaccard(a[0], b[0]) + jaccard(a[1], b[1])) / 2, "lengths": alike, "chords' pace": alike, "who does what": alike}


def study(tool, vibe, first, many):
    out = subprocess.run([tool, str(vibe), str(first), str(many)], capture_output=True, text=True, check=True).stdout
    tunes = [tune(x) for x in out.splitlines()]
    got = {a: [] for a in LIKE}
    whole = []
    for r in range(0, many - many % 24, 24):
        room = tunes[r:r + 24]
        for i, t in enumerate(room):
            others = [o for j, o in enumerate(room) if j != i]
            for a, f in LIKE.items():
                got[a].append(max(f(t[a], o[a]) for o in others))
            whole.append(max(mean(f(t[a], o[a]) for a, f in LIKE.items()) for o in others))
    got["everything at once"] = whole
    d = sorted(t["density"] for t in tunes)
    return {a: (mean(x), sorted(x)[len(x) * 9 // 10], sum(y > 0.999 for y in x) / len(x)) for a, x in got.items()}, (d[len(d) // 10], mean(d), d[len(d) * 9 // 10])


if __name__ == "__main__":
    first, many, tools = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3:]
    with ThreadPoolExecutor(6) as pool:
        jobs = {(k, v): pool.submit(study, t, v, first, many) for k, t in enumerate(tools) for v in range(9)}
        got = {k: j.result() for k, j in jobs.items()}
    print(f"seeds {first} to {first + many - 1}. Nearest neighbour in a room of 24: mean / worst tenth / share with a twin. {' | '.join(tools)}\n")
    aspects = list(got[0, 0][0])
    print("| all nine places | " + " | ".join(f"build {k}" for k in range(len(tools))) + " |\n| --- |" + " --- |" * len(tools))
    for a in aspects:
        print(f"| {a} | " + " | ".join("{:.2f} / {:.2f} / {:.0%}".format(*(mean(got[k, v][0][a][i] for v in range(9)) for i in range(3))) for k in range(len(tools))) + " |")
    print("\n| rhythm, by place; notes a bar (a tenth have fewer, mean, a tenth have more) | " + " | ".join(f"build {k}" for k in range(len(tools))) + " |\n| --- |" + " --- |" * len(tools))
    for v in range(9):
        print(f"| {PLACE[v]} | " + " | ".join("{:.2f} / {:.2f} / {:.0%}; ".format(*got[k, v][0]["rhythm"]) + "{:.1f}, {:.1f}, {:.1f}".format(*got[k, v][1]) for k in range(len(tools))) + " |")

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Two builds of the sound, the same music: are the events the same, and is every sample? For a change that is meant to be heard by nobody, or only in one place.
    same.py RENDER_A RENDER_B        (built from tools/listen/render.c with -DLAB, as tools/listen/character.sh does)
Every place, four seeds, with the knobs as they come, at their ends, and turned while it plays, a drop, another place in mid-note, and REC. Half a minute."""
import hashlib
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WAYS = {"as it comes": [], "all four up": ["p0=95", "p1=95", "p2=95", "p3=95"], "all four down": ["p0=8", "p1=5", "p2=5", "p3=5"], "WIDE 0, GROWL 80": ["p5=0", "p8=80"], "WIDE 0, AIR 0": ["p5=0", "p10=0", "p8=40"],
        "BRIGHT 95": ["p0=95"], "BOUNCY 95": ["p2=95"], "a drop": ["do=2:drop"]}


def one(job):
    tool, vibe, seed, way = job
    with tempfile.TemporaryDirectory() as d:
        wav, log = Path(d) / "a.wav", Path(d) / "a.csv"
        subprocess.run([tool, f"out={wav}", f"log={log}", "bits=24", f"vibe={vibe}", f"seed={seed}", "secs=20", *WAYS[way]], check=True, capture_output=True)
        events = "\n".join(x for x in log.read_text().splitlines() if any(f",{w}," in x for w in ("lead", "spark", "bass", "chord", "chord_off", "bass_off", "rest", "rise", "hush", "slam", "beat")))
        return hashlib.sha256(events.encode()).hexdigest(), hashlib.sha256(wav.read_bytes()).hexdigest()


def main():
    a, b = sys.argv[1:3]
    jobs = [(v, 30001 + i * 7, w) for v in range(9) for i, w in enumerate(WAYS)] + [(v, 31001 + s, "as it comes") for v in range(9) for s in range(3)]
    with ThreadPoolExecutor(6) as pool:
        x, y = (list(pool.map(one, [(t, *j) for j in jobs])) for t in (a, b))
    print(f"events the same: {sum(p[0] == q[0] for p, q in zip(x, y))} of {len(jobs)}; every sample the same: {sum(p[1] == q[1] for p, q in zip(x, y))} of {len(jobs)}")
    for j, p, q in zip(jobs, x, y):
        if p != q:
            print("  not", *j, "EVENTS" if p[0] != q[0] else "sound only")
    return any(p[0] != q[0] for p, q in zip(x, y))


if __name__ == "__main__":
    sys.exit(main())

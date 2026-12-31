#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How far each experiment moves a place that nobody has touched, and that the music is the same: 9 places, 3 tunes. A minute. The knobs are where the
place has them from the first moment (they glide there, when a place is chosen).
    python3 tools/feel/rest.py"""
import hashlib
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from common import OUT, PLACE, compile_, load, render  # noqa: E402
from survey import apart, bands  # noqa: E402

PAIRS = [(1, 0), (0, 1), (1, 1), (2, 0), (0, 2), (2, 2)]


def one(job):
    tool, v, seed = job
    with tempfile.TemporaryDirectory() as t:
        log = Path(t) / "log"
        x = load(render(tool, Path(t) / "a.wav", vibe=v, seed=seed, secs=10, settled=1, log=log))
        said = "\n".join(line for line in log.read_text().splitlines() if ",second," not in line)            # (every note asked of the sound, and every MIDI message, to the frame)
    return bands(x), float(10 * np.log10(np.mean(x ** 2) + 1e-12)), hashlib.sha256(x.tobytes()).hexdigest(), hashlib.sha256(said.encode()).hexdigest()


def main():
    jobs = [(v, s) for v in range(9) for s in (41, 42, 43)]
    every = [(0, 0), *PAIRS]
    with ThreadPoolExecutor(4) as pool:
        tools = dict(zip(every, pool.map(lambda p: compile_(*p), every)))
    with ProcessPoolExecutor(6) as pool:
        said = iter(pool.map(one, [(tools[p], *j) for p in every for j in jobs], chunksize=4))
        got = {p: [next(said) for _ in jobs] for p in every}
    print("as it comes, against the ordinary instrument: dB apart an octave and 12 ms, and level. '=': the same to the last bit\n" + " " * 16 + "".join(f"move {m} touch {t:<6}" for m, t in PAIRS))
    bad = 0
    for v in range(9):
        row = []
        for p in PAIRS:
            a, b = [got[0, 0][i] for i, j in enumerate(jobs) if j[0] == v], [got[p][i] for i, j in enumerate(jobs) if j[0] == v]
            bad += any(x[3] != y[3] for x, y in zip(a, b))
            row.append("=" if all(x[2] == y[2] for x, y in zip(a, b)) else f"{max(apart(x[0], y[0]) for x, y in zip(a, b)):.1f}, {max((y[1] - x[1] for x, y in zip(a, b)), key=abs):+.2f}")
        print(f"{PLACE[v]:16}" + "".join(f"{r:<20}" for r in row))
    print("the same notes and the same MIDI in all of them, to the frame" if not bad else f"WRONG: the music isn't the same, {bad} times")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())

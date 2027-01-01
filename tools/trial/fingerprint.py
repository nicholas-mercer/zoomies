#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How far apart the places are, measured on one phrase that is the same in all of them: each part dry and alone, and all four as the place has its room.

    python3 tools/trial/fingerprint.py                 the ordinary instrument
    python3 tools/trial/fingerprint.py --worlds 7      with the candidates of app/trial/worlds.h (bits: 1 BIG ROOM, 2 3 AM, 4 UNDER THE SOFA), beside it

Numbers say that two places differ and in what. They don't say which is better, and a place can be right with any of them."""
import json
import sys
from concurrent.futures import ThreadPoolExecutor

from common import OUT, PLACE, SHELF, PARTS, compile_, load, measure, phrase, render

KEYS = ["rms dB", "crest dB", "centre Hz", "85% below Hz", "under 120 Hz %", "over 4k %", "side/mid dB", "mono loss dB", "attack sharpness", "filled %", "moves 0.5-8 Hz %"]


def take(tool, tag, v, part):
    a = dict(vibe=v, secs=14, say=phrase(PARTS if part == "all" else (part,)))
    if part != "all":
        a["dry"] = 1
    w = render(tool, OUT / "fp" / f"{tag}-{v}-{part}.wav", **a)
    return measure(load(w))


def table(tool, tag, vibes):
    (OUT / "fp").mkdir(parents=True, exist_ok=True)
    jobs = [(v, p) for v in vibes for p in (*PARTS, "all")]
    with ThreadPoolExecutor(8) as ex:
        got = list(ex.map(lambda j: take(tool, tag, *j), jobs))
    return {f"{v}/{p}": g for (v, p), g in zip(jobs, got)}


def show(t, vibes, title):
    for p in (*PARTS, "all"):
        print(f"\n{title}: {p}\n" + f"{'':16}" + "".join(f"{k[:13]:>14}" for k in KEYS))
        for v in vibes:
            print(f"{PLACE[v]:16}" + "".join(f"{t[f'{v}/{p}'][k]:>14}" for k in KEYS))


def main():
    worlds = int(sys.argv[sys.argv.index("--worlds") + 1]) if "--worlds" in sys.argv else 0
    base = table(compile_(0, 0), "base", SHELF)
    show(base, SHELF, "ordinary")
    out = {"ordinary": base}
    if worlds:
        changed = [v for v, bit in ((0, 1), (4, 2), (8, 4)) if worlds & bit]
        cand = table(compile_(worlds, 0), f"w{worlds}", changed)
        show(cand, changed, "candidate")
        out["candidate"] = cand
    (OUT / "fingerprint.json").write_text(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()

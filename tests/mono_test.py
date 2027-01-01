#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One loudspeaker (docs/trust-and-share/MONO.md). Three questions, and none of them is about taste:
    does the check see cancellation, and leave a wide sound alone      tools/mono/ears.py on sound made for it
    are any chords gone when left and right are added                  only where that is known and written down: RUST CLAWS and TOY BOX. A third place would be news
    is the experiment for RUST CLAWS only that                         its chords are kept, its notes are the same, and every other place is the same to the sample
    python3 tests/mono_test.py           a few seconds. Nothing to install

"Gone" is 40 dB or more lost (ears.GONE). No place fails for being wide, or for losing a few dB: tools/mono/check.py has those numbers, for listening beside."""
import concurrent.futures as cf
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/mono/test"
sys.path.insert(0, str(ROOT / "tools/mono"))
import ears  # noqa: E402

CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-Wno-format-nonliteral", "-DPLAT_HOST", "-DLAB", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", "-Iapp"]
PLACE = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
KNOWN = {"RUST CLAWS", "TOY BOX"}        # their chords are two saws in opposite phase (app/vibes.h chord cross -1.0), and have been since they were made.
#                                        # With the knobs where those places start: SWIRL, which crosses the two sides, brings some of them back
RUST = 2
CHORD = "0.5:chord:57:0.71:0,0.5001:chord:60:0.71:1,0.5002:chord:64:0.71:2,2.5:chord:53:0.71:0,2.5001:chord:57:0.71:1,2.5002:chord:60:0.71:2,4.5:chord:0:0:0"
bad = 0


def check(what, ok, more=""):
    global bad
    print(f"  {what}" if ok else f"FAIL {what}: {more}")
    bad += not ok


def render(worlds, name, *args):
    to = OUT / f"w{worlds}-{name}.wav"
    subprocess.run([OUT / f"render-w{worlds}", f"out={to}", *args], check=True, capture_output=True)
    return to


def chords(worlds, v):
    l, r, _ = ears.read(render(worlds, f"chords-{v}", f"vibe={v}", "secs=6", "dry=1", f"say={CHORD}"))
    return ears.numbers(l, r)


def swirled(v):
    l, r, _ = ears.read(render(7, f"swirl-{v}", f"vibe={v}", "secs=6", "p19=30", f"say={CHORD}"))
    return ears.numbers(l, r)


def own(worlds, v, *more):
    return render(worlds, f"own-{v}{'-notes' * bool(more)}", f"vibe={v}", "seed=16001", "secs=20", "do=4:key:5,6:catch:1", *more).read_bytes()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    fix = {name: (ears.numbers(l, r), want) for name, (l, r, want) in ears.fixtures(secs=1.0).items()}
    wrong = [(name, n) for name, (n, want) in fix.items() if ears.verdict(n) != want]
    check(f"the check says gone of a sound that cancels but for a thousandth, and kept of {len(fix) - 1} that are wide, half opposite, or one and the same", not wrong and sum(w == "gone" for _, w in fix.values()) == 1, wrong)
    quiet = ears.numbers(*[ears.array("d", [0.0] * 1000)] * 2)
    check("and of silence it says silent, not gone", ears.verdict(quiet) == "silent", quiet)
    with cf.ThreadPoolExecutor(4) as ex:
        for t in [ex.submit(subprocess.run, [*CC, f"-DTRIAL_WORLDS={w}", "-DTRIAL_PUNCH=1", "-o", OUT / f"render-w{w}", "tools/listen/render.c", "app/sound/sound.c", "app/save/creation.c", "app/music/music.c", "-lm"],
                            cwd=ROOT, check=True) for w in (7, 15)]:
            t.result()
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        now = [ex.submit(chords, 7, v) for v in range(len(PLACE))]
        trial = ex.submit(chords, 15, RUST)
        crossed = ex.submit(swirled, RUST)
        same = [(v, ex.submit(own, 7, v), ex.submit(own, 15, v)) for v in range(len(PLACE))]
        notes = ex.submit(own, 7, RUST, "plain=1"), ex.submit(own, 15, RUST, "plain=1")
        now = [n.result() for n in now]
        said = {PLACE[v]: ears.verdict(n) for v, n in enumerate(now)}
        check("every place's chords are heard with two ears", "silent" not in said.values(), said)
        gone = {p for p, s in said.items() if s == "gone"}
        check(f"added into one loudspeaker, the chords are gone in {' and '.join(sorted(KNOWN))}, as is written down, and in no other place", gone == KNOWN,
              f"{sorted(gone)}. If a place was mended, or made this way on purpose, say so in docs/trust-and-share/MONO.md and in KNOWN here")
        n = crossed.result()
        check(f"with SWIRL a third of the way up, which crosses the two sides, some of RUST CLAWS' chords are back: {n['mono loss dB']} dB lost", ears.verdict(n) == "kept", n)
        n = trial.result()
        check(f"the experiment keeps RUST CLAWS' chords there: {n['mono loss dB']} dB lost, where {now[RUST]['mono loss dB']} were", ears.verdict(n) == "kept" and n["mono loss dB"] < 20, n)
        differ = [PLACE[v] for v, a, b in same if a.result() != b.result()]
        check("a build with the experiment differs in RUST CLAWS and in no other place: 20 s of each one's own music, a key thrown and the tune caught, to the sample",
              differ == ["RUST CLAWS"] and all(len(a.result()) > 3000000 for _, a, _ in same), differ)
        check("and in RUST CLAWS the music is the same to the note: what goes out over MIDI", notes[0].result() == notes[1].result() and len(notes[0].result()) > 3000000)
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())

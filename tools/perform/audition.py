#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The room and the ending, to play and to listen to: one page, on this computer only (docs/little-performance/README.md). An experiment, never a release: nothing here is
put up anywhere, and site/ has none of it.

    python3 tools/perform/audition.py             build it and open the door: http://127.0.0.1:8377/   (Ctrl-C shuts it)
    python3 tools/perform/audition.py --build     only build it, into app/build/perform/audition (tests/perform_test.mjs)
    python3 tools/perform/audition.py --clips     only the clips and what the notes say about them

What is on the page: the browser's Zoomies with TRIAL_PERFORM in it (tools/trial/build.py perform --web) and a panel that asks for the room and the ending with a mouse, one
hand or a keyboard; a quarter of an hour of things to try; and the same seed played twice in three places, once with the keys there are today and once with the two new asks,
without saying which is which. Needs what ./build.sh --web needs and a C compiler, and nothing else."""
import array
import csv
import json
import os
import shutil
import subprocess
import sys
import wave
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/perform/audition"
FS, SEED, PORT = 44100, 17001, 8377
NAME = ["Pancake", "Zed", "G", "Mr. Pickles"]
# rhythmic, led by the bass, and sparse and held: app/vibes.h's number, its own tempo, and how deep a room
PLACES = [(7, "LASER POINTER", "rhythmic", 138.0), (8, "UNDER THE SOFA", "led by the bass", 92.0), (6, "RAINY WINDOW", "sparse and held", 70.0)]
ASK, BACK, END = 4.6, 8.6, 12.6          # bars: on purpose nowhere near a bar line, as a hand is


def render(tool, name, vibe, do, from_bar, bars, bpm):
    bar = 240.0 / bpm
    wav, log = OUT / "clips" / f"{name}.wav", OUT / "clips" / f"{name}.csv"
    subprocess.run([tool, f"out={wav}", f"log={log}", f"vibe={vibe}", f"seed={SEED}", f"from={from_bar * bar:.3f}", f"secs={bars * bar:.3f}", f"do={do}"], check=True, capture_output=True)
    rows = [r for r in csv.reader(log.read_text().splitlines()[2:]) if len(r) >= 2 and r[0].isdigit()]
    log.unlink()
    return wav, [(int(r[0]), r[1], *r[2:]) for r in rows]


def loudness(wav):
    with wave.open(str(wav)) as w:
        x = array.array("h", w.readframes(w.getnframes()))
    if sys.byteorder == "big":
        x.byteswap()
    return (sum(v * v for v in x) / len(x)) ** 0.5 / 32768.0 + 1e-9, max(max(x), -min(x)) / 32768.0


def renderer():
    """tools/listen/render.c with the experiment in it, writing down everything it is asked (-DLAB)"""
    to = OUT / "render"
    subprocess.run([os.environ.get("CC", "cc"), *"-O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -DLAB -DTRIAL_PERFORM=1 -ffp-contract=off -Ibase/include -Ibase/device -Iapp".split(),
                    "-o", to, "tools/listen/render.c", "app/sound/sound.c", "app/save/creation.c", "app/music/music.c", "-lm"], cwd=ROOT, check=True)
    return to


def who_waits(rows, plain, bar):
    """who the room made wait: not a note from the bar line after it was asked to the bar it was called off in, where the same seed left alone has some"""
    on = lambda of: {int(r[5]) - 1 for r in of if r[1] == "midi_on" and (int(ASK) + 1) * bar <= r[0] / FS < int(BACK) * bar}  # noqa: E731
    return sorted(on(plain) - on(rows))


def returns(rows, bar, who):
    """the first note of each of them after BACK was asked: how long after the ask, and how far from the nearest bar line (an early note is a little before it)"""
    got = {}
    for k in who:
        first = next((r[0] / FS for r in rows if r[1] == "midi_on" and int(r[5]) - 1 == k and r[0] / FS >= BACK * bar - 0.001), None)
        if first is not None:
            off = (first / bar + 0.5) % 1.0 - 0.5
            got[NAME[k]] = {"seconds after the ask": round(first - BACK * bar, 2), "sixteenths from a bar line": round(off * 16, 1)}
    return got


def stopped(rows, bar):
    """what was still meant to sound when it went quiet: a note with more of its length to come, or a chord nobody had let go of"""
    rest = next((r[0] for r in rows if r[1] == "rest" and r[0] / FS > END * bar - 0.01), None)
    if rest is None:
        return {"went quiet": "not in this clip"}
    cut = [(r[0] + float(r[4]) * FS - rest) / FS for r in rows if r[1] in ("lead", "spark", "bass") and r[0] < rest and r[4] and r[0] + float(r[4]) * FS > rest + 0.02 * FS]
    chord, held = None, None
    for r in rows:
        if r[0] >= rest:
            break
        if r[1] == "chord":
            chord, held = r[0], True
        if r[1] == "chord_off":
            held = False
    last = max((r[0] for r in rows if r[1] == "midi_on" and r[0] <= rest), default=rest)
    return {"seconds from the ask to quiet": round(rest / FS - END * bar, 2), "bar it went quiet in": round(rest / FS / bar, 2), "notes cut short": len(cut),
            "the most that was left of one, seconds": round(max(cut, default=0.0), 2), "a chord cut off": bool(held), "seconds from the last note's start to quiet": round((rest - last) / FS, 2)}


def clips():
    (OUT / "clips").mkdir(parents=True, exist_ok=True)
    tool = renderer()
    pairs = []
    for vibe, place, kind, bpm in PLACES:
        bar, slug = 240.0 / bpm, place.lower().replace(" ", "-")
        _, plain = render(tool, f"{slug}-plain", vibe, "99:zoom:50", 2, 10, bpm)
        (OUT / "clips" / f"{slug}-plain.wav").unlink()
        for depth in (2, 3, 4):           # (the shallowest room in which somebody waits here)
            new, rows = render(tool, f"{slug}-room-b", vibe, f"{ASK}:room:{depth},{BACK}:room:0", 2, 10, bpm)
            waits = who_waits(rows, plain, bar)
            if waits:
                break
        calls = ",".join(f"{ASK + 0.02 * i:.2f}:call:{k}" for i, k in enumerate(waits)) + "," + ",".join(f"{BACK + 0.02 * i:.2f}:call:{k}" for i, k in enumerate(waits))
        old, was = render(tool, f"{slug}-room-a", vibe, calls, 2, 10, bpm)
        pairs.append({"id": f"{slug}-room", "place": place, "kind": kind, "what": "room", "bars": "3 to 12", "asked": {"room at bar": ASK + 1, "back at bar": BACK + 1, "bar, seconds": round(bar, 2)},
                      "old": {"file": old.name, "how": f"black keys, today: {' and '.join(NAME[k] for k in waits)} sent to bed, then called up again", "presses": 2 * len(waits), "notes": returns(was, bar, waits)},
                      "new": {"file": new.name, "how": f"ROOM {depth}, then back", "presses": 2, "notes": returns(rows, bar, waits)}})
        new, rows = render(tool, f"{slug}-end-b", vibe, f"{END}:finish:1", 9, 7, bpm)
        old, was = render(tool, f"{slug}-end-a", vibe, f"{END}:play:0", 9, 7, bpm)
        pairs.append({"id": f"{slug}-end", "place": place, "kind": kind, "what": "end", "bars": "10 to 16", "asked": {"ending at bar": END + 1, "bar, seconds": round(bar, 2)},
                      "old": {"file": old.name, "how": "PLAY, today: it stops there", "presses": 1, "notes": stopped(was, bar)}, "new": {"file": new.name, "how": "FINISH", "presses": 1, "notes": stopped(rows, bar)}})
    for p in pairs:                       # one number for each clip, never more: the louder of the two comes down to the other
        a, b = loudness(OUT / "clips" / p["old"]["file"]), loudness(OUT / "clips" / p["new"]["file"])
        quiet = min(a[0], b[0])
        for side, (rms, peak) in (("old", a), ("new", b)):
            p[side].update({"rms": round(rms, 5), "peak": round(peak, 4), "matched": round(quiet / rms, 4)})
    (OUT / "clips.json").write_text(json.dumps({"seed": SEED, "pairs": pairs}, indent=1) + "\n")
    return pairs


def page():
    """the instrument in its frame, dressed as site/build.py dresses it, and the page around it"""
    r = subprocess.run([sys.executable, ROOT / "tools/trial/build.py", "perform", "--web"], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stdout[-3000:] + r.stderr[-3000:])
    emu = ROOT / "app/build/trial/web/perform/app/build/emu"
    shutil.rmtree(OUT / "emu", ignore_errors=True)
    shutil.copytree(emu, OUT / "emu", ignore=shutil.ignore_patterns("o2", "web", "live.html"))
    index = OUT / "emu/index.html"
    s = index.read_text()
    for mark, more in (("</head>", '<meta name="robots" content="noindex"><link rel="stylesheet" href="../emu.css">\n</head>'), ("</body>", '<script type="module" src="./zoomies-port.js"></script>\n</body>')):
        if s.count(mark) != 1:
            raise SystemExit(f"fm1-base's emulator page has changed: {mark} is not there once")
        s = s.replace(mark, more)
    if "EXPERIMENTAL, not a release" not in s:
        raise SystemExit("the instrument's page doesn't say what it is")
    index.write_text(s)
    shutil.copy(ROOT / "site/js/emu-port.js", OUT / "emu/zoomies-port.js")
    shutil.copy(ROOT / "site/emu.css", OUT)
    shutil.rmtree(OUT / "fonts", ignore_errors=True)
    shutil.copytree(ROOT / "base/web/fonts", OUT / "fonts")
    for f in (ROOT / "tools/perform/page").iterdir():
        shutil.copy(f, OUT)
    for f in ("keep.js", "keep-worklet.js"):             # (keeping the sound, as the Play page does it: site/js)
        shutil.copy(ROOT / "site/js" / f, OUT)


def main():
    if set(sys.argv[1:]) - {"--build", "--clips"}:
        raise SystemExit(__doc__)
    OUT.mkdir(parents=True, exist_ok=True)
    if "--clips" not in sys.argv:
        page()
    pairs = clips()
    print(f"{OUT}: the instrument, and {2 * len(pairs)} clips of seed {SEED}")
    if sys.argv[1:]:
        return
    door = ThreadingHTTPServer(("127.0.0.1", PORT), partial(SimpleHTTPRequestHandler, directory=str(OUT)))
    print(f"\n    http://127.0.0.1:{PORT}/\n\nOn this computer only. Ctrl-C shuts it.")
    try:
        door.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()

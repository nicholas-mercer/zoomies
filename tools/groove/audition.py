#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Borrow my groove, to play and to listen to: one page, on this computer only (docs/borrow-my-groove/README.md). An experiment, never a release: nothing here is put up
anywhere, and site/ has none of it.

    python3 tools/groove/audition.py             build it and open the door: http://127.0.0.1:8378/   (Ctrl-C shuts it)
    python3 tools/groove/audition.py --build     only build it, into app/build/groove/audition (tests/groove_test.mjs)
    python3 tools/groove/audition.py --clips     only the clips and their key
    python3 tools/groove/audition.py --page      only the page, with the clips that are there

What is on the page: the browser's Zoomies with TRIAL_GROOVE in it (tools/trial/build.py groove --web), a pad to tap and two buttons that ask who answers; ten minutes of
things to try; and a quarter of an hour of listening, in which nothing says which clip is the instrument as it is and which the experiment. Which was which is in
key/key.json, which the page reads only when asked to show it. Needs what ./build.sh --web needs and a C compiler, and nothing else."""
import array
import hashlib
import json
import os
import shutil
import subprocess
import sys
import wave
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import CFLAGS, LOOSE, RHYTHMS, ROOT, shuffled  # noqa: E402

OUT = ROOT / "app/build/groove/audition"
PORT, SEED = 8378, 53001                 # (seeds nobody looked at while it was written: 53001 and on)
# app/vibes.h's number, its name, what kind of place it is, its own tempo
PLACES = [(7, "LASER POINTER", "rhythmic", 138.0), (6, "RAINY WINDOW", "sparse and held", 70.0), (8, "UNDER THE SOFA", "led by the bass", 92.0)]
SIX = ["one key, six taps", "one key, with a breath", "one key, on and off the beat"]       # six taps in one bar each: how many there are tells nobody which it was
AT = 4                                   # the hand begins on this bar, counting from 0
WAY = {1: "the low pattern answers (G; under the sofa, what Pancake says back)", 2: "whoever has the tune answers"}


def hand(rhythm, bar=AT):
    return [(bar + (s * 24 + LOOSE[i % len(LOOSE)]) / 384.0, k) for i, (s, k) in enumerate(rhythm)]


def do(taps, *more):
    """render.c's gestures, in the order they happen"""
    all_ = sorted([(b, f"key:{k}") for b, k in taps] + list(more))
    return "do=" + ",".join(f"{b:.4f}:{w}" for b, w in all_)


def renderer():
    to = OUT / "render"
    subprocess.run([os.environ.get("CC", "cc"), *CFLAGS, "-DTRIAL_GROOVE=2", "-o", to, "tools/listen/render.c", "app/sound/sound.c", "app/save/creation.c", "app/music/music.c", "-lm"], cwd=ROOT, check=True)
    return to


def loudness(wav):
    with wave.open(str(wav)) as w:
        x = array.array("h", w.readframes(w.getnframes()))
    if sys.byteorder == "big":
        x.byteswap()
    return (sum(v * v for v in x) / len(x)) ** 0.5 / 32768.0 + 1e-9


def clips():
    shutil.rmtree(OUT / "clips", ignore_errors=True)
    (OUT / "clips").mkdir(parents=True)
    (OUT / "key").mkdir(exist_ok=True)
    tool = renderer()
    key, n = {}, [0]

    def clip(what, vibe, seed, bpm, gestures, from_bar, bars, song=0):
        """-> a file with a name that says nothing, and what it is goes into the key"""
        n[0] += 1
        name = hashlib.sha256(f"{SEED}:{n[0]}:{what}".encode()).hexdigest()[:10] + ".wav"
        bar = 240.0 / bpm
        subprocess.run([tool, f"out={OUT / 'clips' / name}", f"vibe={vibe}", f"seed={seed}", f"from={from_bar * bar:.3f}", f"secs={bars * bar:.3f}", f"song={song}", gestures], check=True, capture_output=True)
        key[name] = what
        return {"file": name, "rms": round(loudness(OUT / "clips" / name), 5)}

    def coin(*what):                     # the same every time it is built, and nothing on the page says how it fell
        return hashlib.sha256(f"{SEED}:{what}".encode()).digest()[0]

    def matched(group):                  # one number for each clip, never more: the louder ones come down to the quietest
        quiet = min(c["rms"] for c in group)
        for c in group:
            c["matched"] = round(quiet / c["rms"], 4)
        return group

    beds = [(0.01 * (k + 1), f"call:{k}") for k in range(4)]
    cues, which, control, feel = {}, [], [], []
    for pi, (vibe, place, kind, bpm) in enumerate(PLACES):
        # the hand alone: nobody else plays, and it is being listened to for its rhythm, so it neither bounces nor hangs
        cues[place] = [clip(f"the hand alone: {name}, in {place}", vibe, SEED, bpm, do(hand(RHYTHMS[name]), *beds, (AT - 1, "groove:1")), AT, 1.5) for name in SIX]
        for ci, how in enumerate(("today", 1, 2)):
            # 1. which rhythm did it come from? The answer only: the four bars after the bar that was tapped
            true = (pi + ci + coin("which", pi, ci)) % 3
            seed = SEED + 10 + pi * 3 + ci
            more = [(AT - 1, f"groove:{how}")] if how != "today" else []
            got = clip(f"{'the instrument as it is' if how == 'today' else 'the experiment: ' + WAY[how]}; tapped: {SIX[true]}", vibe, seed, bpm, do(hand(RHYTHMS[SIX[true]]), *more), AT + 1, 4)
            which.append({"id": f"which-{pi}-{ci}", "place": place, "kind": kind, "clip": got, "cues": matched([dict(c) for c in cues[place]])})
            key[f"which-{pi}-{ci}"] = {"tapped": true + 1, "what": "the instrument as it is" if how == "today" else f"the experiment, way {how}"}
        for way in (1, 2):
            # 2. the control: the same place, seed and number of taps; one answers the rhythm that is played first, the other a shuffled one
            r = RHYTHMS[SIX[(pi + way) % 3]]
            seed = SEED + 30 + pi * 2 + way
            pair = [clip(f"the experiment, way {way}, answering the rhythm in the cue ({SIX[(pi + way) % 3]})", vibe, seed, bpm, do(hand(r), (AT - 1, f"groove:{way}")), AT + 1, 4),
                    clip(f"the experiment, way {way}, answering a shuffled rhythm {[s for s, _ in shuffled(r)]}", vibe, seed, bpm, do(hand(shuffled(r)), (AT - 1, f"groove:{way}")), AT + 1, 4)]
            flip = coin("control", pi, way) & 1
            control.append({"id": f"control-{pi}-{way}", "place": place, "kind": kind, "cue": dict(cues[place][(pi + way) % 3]), "clips": matched(pair[::-1] if flip else pair)})
            key[f"control-{pi}-{way}"] = {"the one answering the cue": "XY"[flip]}
            # 3. the hand and then the band, today and with the experiment: which feels like an answer, which leaves room, which would you go on with
            r = RHYTHMS[SIX[(pi + way + 1) % 3]]
            seed = SEED + 50 + pi * 2 + way
            pair = [clip(f"the instrument as it is; tapped: {SIX[(pi + way + 1) % 3]}", vibe, seed, bpm, do(hand(r)), AT, 6),
                    clip(f"the experiment, way {way}; tapped: {SIX[(pi + way + 1) % 3]}", vibe, seed, bpm, do(hand(r), (AT - 1, f"groove:{way}")), AT, 6)]
            flip = coin("feel", pi, way) & 1
            feel.append({"id": f"feel-{pi}-{way}", "place": place, "kind": kind, "clips": matched(pair[::-1] if flip else pair)})
            key[f"feel-{pi}-{way}"] = {"the experiment": "XY"[1 - flip], "way": way}
    # 4. two minutes of going back and forth, with the song on as the instrument comes: a rhythm; a stray tap over the answer; something said in two halves; two taps, which
    # are too few; the other way, and a burst all over the keys; three slow taps; and then leaving it. Not chosen for being flattering: it is the first script that was written
    vibe, place, bpm = 4, "3 AM", 94.0
    taps = (hand(RHYTHMS["one key, six taps"], 4) + [(7.4, 4)] + hand(RHYTHMS["one key, then thinking"], 9) + hand(RHYTHMS["very sparse, two taps"], 13)
            + hand(RHYTHMS["a burst, all over the keys"], 16) + hand(RHYTHMS["sparse, three taps"], 21))
    pair = [clip("the instrument as it is, two minutes of a hand", vibe, SEED + 70, bpm, do(taps), 2, 26, song=1),
            clip("the experiment, two minutes of a hand: way 1 from bar 3, way 2 from bar 15, left at bar 25", vibe, SEED + 70, bpm, do(taps, (2.5, "groove:1"), (14.5, "groove:2"), (25, "groove:0")), 2, 26, song=1)]
    flip = coin("session") & 1
    session = {"id": "session", "place": place, "kind": "with the song on", "clips": matched(pair[::-1] if flip else pair),
               "what": "A hand taps: a rhythm; one stray tap; something in two halves; two lone taps; a burst all over the keys; three slow taps. Then it stops tapping."}
    key["session"] = {"the experiment": "XY"[1 - flip]}
    (OUT / "clips.json").write_text(json.dumps({"seed": SEED, "which": which, "control": control, "feel": feel, "session": session}, indent=1) + "\n")
    (OUT / "key" / "key.json").write_text(json.dumps({"seed": SEED, "items": {k: v for k, v in key.items() if not k.endswith(".wav")}, "files": {k: v for k, v in key.items() if k.endswith(".wav")}}, indent=1) + "\n")
    return len([k for k in key if k.endswith(".wav")])


def page():
    """the instrument in its frame, dressed as site/build.py dresses it, and the page around it"""
    r = subprocess.run([sys.executable, ROOT / "tools/trial/build.py", "groove", "--web"], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stdout[-3000:] + r.stderr[-3000:])
    emu = ROOT / "app/build/trial/web/groove/app/build/emu"
    shutil.rmtree(OUT / "emu", ignore_errors=True)
    shutil.copytree(emu, OUT / "emu", ignore=shutil.ignore_patterns("o2", "web", "live.html"))
    index = OUT / "emu/index.html"
    s = index.read_text()
    for mark, more in (("</head>", '<meta name="robots" content="noindex"><link rel="stylesheet" href="../emu.css">\n</head>'), ("</body>", '<script type="module" src="./zoomies-port.js"></script>\n</body>')):
        if s.count(mark) != 1:
            raise SystemExit(f"fm1-base's emulator page has changed: {mark} is not there once")
        s = s.replace(mark, more)
    if "EXPERIMENTAL, not a release" not in s or "borrow my groove" not in s:
        raise SystemExit("the instrument's page doesn't say what it is")
    index.write_text(s)
    shutil.copy(ROOT / "site/js/emu-port.js", OUT / "emu/zoomies-port.js")
    shutil.copy(ROOT / "site/emu.css", OUT)
    shutil.rmtree(OUT / "fonts", ignore_errors=True)
    shutil.copytree(ROOT / "base/web/fonts", OUT / "fonts")
    shutil.copy(ROOT / "site/fonts/zoomies-pixel.woff2", OUT / "fonts")      # (what site/emu.css dresses the panel in)
    shutil.rmtree(OUT / "words", ignore_errors=True)
    shutil.copytree(ROOT / "app/web/words", OUT / "words")                  # (what the instrument says aloud, which it looks for beside itself)
    shutil.copy(ROOT / "tools/perform/page/perform.css", OUT / "base.css")      # (the look of the other experiment's page, and a few rules of its own)
    for f in (ROOT / "tools/groove/page").iterdir():
        shutil.copy(f, OUT)
    shutil.copy(ROOT / "site/js/bridge.js", OUT)         # (the one way a page plays the instrument and knows how it is: docs/browser-instrument/CONTRACT.md)


def main():
    if set(sys.argv[1:]) - {"--build", "--clips", "--page"}:
        raise SystemExit(__doc__)
    OUT.mkdir(parents=True, exist_ok=True)
    if "--clips" not in sys.argv:
        page()
    n = clips() if "--page" not in sys.argv else 0
    print(f"{OUT}: the instrument, and {n} clips from seed {SEED} on. Which is which: {OUT / 'key/key.json'}")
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

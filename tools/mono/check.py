#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What each place loses when left and right are added into one loudspeaker: Mr. Pickles' chords alone, one phrase by all four, and the place's own music with the same seed
and the same hands, with the knobs where the place starts and in three other positions. And one experiment for RUST CLAWS beside what it is.

    python3 tools/mono/check.py             numbers, then app/build/mono/index.html to listen to. About half a minute; needs numpy and scipy (tools/lab/requirements.txt)
    python3 tools/mono/check.py --numbers   only the numbers

What "mono" means here, and what it can't say about an FM-1's own speaker: tools/mono/ears.py and docs/trust-and-share/MONO.md. Everything is written as it was rendered:
nothing is made louder, and the untouched stereo file is beside every fold-down. This never fails a build; tests/mono_test.py does, and only for sound that is gone."""
import html
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/trial"), str(ROOT / "tools/mono")]
import ears  # noqa: E402
from common import FS, PLACE, compile_, phrase, render  # noqa: E402

OUT = ROOT / "app/build/mono"
ORDINARY, EXPERIMENT = (7, 1), (15, 1)   # app/trial.h TRIAL_WORLDS and TRIAL_PUNCH. ORDINARY: 1.10.0-beta1, the release that is out. EXPERIMENT: RUST CLAWS as the owner chose it
                                         # after listening to this page, which is the ordinary build now and in no release yet. The names are from before he chose
RUST, TOY = 2, 5
OWN = dict(seed=16001, secs=24, do="4:key:5,6:catch:1")                  # the place's own music: a key thrown at bar 4, the tune caught at bar 6
# sound.h: P_WIDE 5, P_SWIRL 19, P_ECHO 20, P_ROOMY 22, P_PICKLES 27
KNOBS = {"as the place starts": {}, "PICKLES all the way up": {"p27": 100}, "dry and narrow: WIDE, SWIRL, ECHO and ROOMY at nothing": {"p5": 0, "p19": 0, "p20": 0, "p22": 0},
         "wide and wet: WIDE, SWIRL and ROOMY all the way, ECHO at 70": {"p5": 100, "p19": 100, "p20": 70, "p22": 100}, "only SWIRL, a third of the way": {"p19": 30}}
LISTEN = [(RUST, ORDINARY, "RUST CLAWS, as it is in 1.10.0-beta1"), (RUST, EXPERIMENT, "RUST CLAWS, as chosen (the experiment)"), (TOY, ORDINARY, "TOY BOX (off the shelf; kept creations still play there)"),
          (1, ORDINARY, "BLACK FUR"), (3, ORDINARY, "SUNBEAM, for a place that loses nothing")]
EDGES = [44, 88, 177, 355, 710, 1420, 2840, 5680, 11360]


def take(tool, name, **a):
    """-> the untouched render, and its two sides"""
    wav = render(tool, OUT / "untouched" / f"{name}.wav", **a)
    l, r, _ = ears.read(wav)
    return wav, l, r


def by_octave(l, r):
    """-> [(from Hz, dB lost in the fold-down)] for the octaves that carry a hundredth or more of the sound"""
    l, r = np.asarray(l), np.asarray(r)
    f, pl = signal.welch(l, FS, nperseg=8192)
    _, pr = signal.welch(r, FS, nperseg=8192)
    _, pm = signal.welch((l + r) / 2, FS, nperseg=8192)
    side, whole, out = (pl + pr) / 2, float((pl + pr).sum() / 2) + 1e-30, []
    for a, b in zip(EDGES, EDGES[1:]):
        k = (f >= a) & (f < b)
        if side[k].sum() / whole >= 0.01:
            out.append((a, round(float(10 * np.log10((side[k].sum() + 1e-30) / (pm[k].sum() + 1e-30))), 1)))
    return out


def place(v, build, tag):
    """one place, measured. -> numbers, and the clips kept for listening"""
    tool = compile_(*build)
    _, cl, cr = take(tool, f"{tag}-{v}-chords-dry", vibe=v, secs=14, dry=1, say=phrase(("chord",)))
    _, wl, wr = take(tool, f"{tag}-{v}-chords", vibe=v, secs=14, say=phrase(("chord",)))
    _, bl, br = take(tool, f"{tag}-{v}-phrase", vibe=v, secs=14, say=phrase())
    chords, wet, band = ears.numbers(cl, cr), ears.numbers(wl, wr), ears.numbers(bl, br)
    own, clips = {}, {}
    for i, (name, knobs) in enumerate(KNOBS.items()):
        wav, l, r = take(tool, f"{tag}-{v}-own-{i}", vibe=v, **OWN, **knobs)
        own[name] = ears.numbers(l, r)
        if not i:
            octaves = by_octave(l, r)
            clips = {"own": (wav, l, r), "chords": (OUT / "untouched" / f"{tag}-{v}-chords-dry.wav", cl, cr)}
    spread = max(d for _, d in octaves) - min(d for _, d in octaves) if octaves else 0.0
    what = ("the chords are gone: left and right are the same sound upside down" if ears.verdict(chords) == "gone" else
            "depends on the pitch: some octaves lose much more than others" if spread > 6 else
            "a side-heavy sound: it loses evenly, and that is a choice" if own["as the place starts"]["mono loss dB"] >= 3 or chords["mono loss dB"] >= 6 else "next to nothing")
    return {"place": PLACE[v], "build": "TRIAL_WORLDS=%d TRIAL_PUNCH=%d" % build, "chords alone, dry": chords, "chords alone, in the room": wet, "one phrase, all four": band,
            # how far under the whole phrase the chords are: with two ears, and in the fold-down. What the loss means for hearing the harmony at all
            "chords under the phrase dB": {"stereo": round(band["stereo dB"] - wet["stereo dB"], 1), "mono": round(band["mono dB"] - wet["mono dB"], 1)},
            "its own music": own, "by octave": octaves, "what": what}, clips


def sweep():
    """RUST CLAWS' chords alone with other numbers for `cross` (app/sound/sound.h): what one loudspeaker keeps, and how loud each ear has them"""
    tool, out = compile_(*ORDINARY), []
    for c in (-100, -80, -65, -50, -35, -20):
        _, l, r = take(tool, f"sweep{c}", vibe=RUST, secs=14, dry=1, cross=c, say=phrase(("chord",)))
        n = ears.numbers(l, r)
        out.append({"cross": c / 100, "mono loss dB": n["mono loss dB"], "each ear dB": n["stereo dB"], "alike": n["alike"]})
    return out


def show(rows, fix, sw):
    print("what a fold-down loses, in dB (0: nothing; 40 or more: gone), and how alike left and right are (1 the same, -1 opposite)\n")
    print(f"{'':44}{'chords alone':>14}{'phrase':>8}{'own music':>11}{'alike':>7}   chords under the phrase: two ears > one speaker")
    for r in rows:
        own, u = r["its own music"]["as the place starts"], r["chords under the phrase dB"]
        print(f"{r['label']:44}{r['chords alone, dry']['mono loss dB']:>14}{r['one phrase, all four']['mono loss dB']:>8}{own['mono loss dB']:>11}{own['alike']:>7}   {u['stereo']:>5} > {u['mono'] if u['mono'] < 60 else 'not there':<10} {r['what']}")
    print("\nits own music with the knobs elsewhere, dB lost:")
    for r in rows:
        print(f"{r['label']:44}" + "  ".join(f"{n['mono loss dB']:>5}" for n in r["its own music"].values()))
    print("   (" + "; ".join(KNOBS) + ")")
    print("\nRUST CLAWS' chords alone, with other numbers for cross:")
    for s in sw:
        print(f"   cross {s['cross']:>5}   lost in one speaker {s['mono loss dB']:>6} dB   each ear has them at {s['each ear dB']:>6} dB")
    print("\nthe check itself, on sound made for it:")
    for name, (n, said, want) in fix.items():
        print(f"   {'ok  ' if said == want else 'WRONG'} {name}: loses {n['mono loss dB']} dB, alike {n['alike']}: {said}")


PAGE = """<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>One loudspeaker: what is left</title>
<style>body{font:16px/1.5 system-ui,sans-serif;max-width:60rem;margin:1.5rem auto;padding:0 1rem;color:#222;background:#fafaf7}h2{margin-top:2.2rem}audio{width:100%;height:36px}
.four{display:grid;grid-template-columns:repeat(auto-fit,minmax(13rem,1fr));gap:.6rem 1rem}figure{margin:0}figcaption{font-size:.9rem}table{border-collapse:collapse;font-size:.9rem}
td,th{padding:.2rem .6rem;border-bottom:1px solid #ddd;text-align:right}td:first-child,th:first-child{text-align:left}.note{background:#fff3d6;padding:.6rem .9rem;border-radius:8px}small{color:#555}
@media (prefers-color-scheme:dark){body{background:#181816;color:#e6e6e0}td,th{border-color:#444}.note{background:#3a3016}small{color:#aaa}}</style>
<h1>One loudspeaker: what is left</h1>
<p class="note">"One speaker" here is left and right added and halved, which is what a browser does and many phones and small speakers do. <b>An FM-1's own loudspeaker is not such a place: the owner heard RUST CLAWS' chords on his
(heard, not measured).</b> So every clip is here four ways: both sides as rendered, the left alone, the right alone, and the two added. Nothing is made louder:
a fold-down that sounds quieter is quieter. Headphones or two speakers for "both"; anything for the others.</p>
<p>In the experiment the chords also have echo and room for the first time: those hear only what the two sides share, and until now that was nothing.</p>
<p>What to listen for: in "added", are Mr. Pickles' chords (the held notes under everything) still there? In RUST CLAWS as it is, they are not (unless SWIRL is up, which
crosses the two sides). In the experiment they are there, 10 dB down. Then, with both ears: is the experiment still RUST CLAWS, a clang out of tune with itself? That is the question only you can answer.</p>
"""


def page(kept, rows, fix, sw):
    (OUT / "clips").mkdir(parents=True, exist_ok=True)
    body = [PAGE]
    for (v, build, title), clips in kept:
        tag = f"{v}-w{build[0]}"
        body.append(f"<h2>{html.escape(title)}</h2>")
        for what, says in (("own", "Its own music: seed 16001, a key thrown at bar 4, the tune caught at bar 6"), ("chords", "Mr. Pickles' chords alone, no room: four chords")):
            wav, l, r = clips[what]
            ways = [("both sides, as rendered", (l, r)), ("left alone", (l,)), ("right alone", (r,)), ("added: (left + right) / 2", (ears.fold(l, r),))]
            body.append(f"<p>{says}. <small><a href='untouched/{wav.name}'>the untouched file</a></small></p><div class=four>")
            for i, (name, chans) in enumerate(ways):
                f = ears.write(OUT / "clips" / f"{tag}-{what}-{i}.wav", chans)
                body.append(f"<figure><figcaption>{name}</figcaption><audio controls preload=none src='clips/{f.name}'></audio></figure>")
            body.append("</div>")
    body.append("<h2>The check itself</h2><p>Sound made for the purpose, to show the check sees cancellation and leaves a wide sound alone.</p><div class=four>")
    for i, (name, (n, said, _)) in enumerate(fix.items()):
        body.append(f"<figure><figcaption>{html.escape(name)}: loses {n['mono loss dB']} dB, {said}. Both sides, then added</figcaption><audio controls preload=none src='clips/fixture-{i}-both.wav'></audio>"
                    f"<audio controls preload=none src='clips/fixture-{i}-added.wav'></audio></figure>")
    body.append("</div><h2>The numbers</h2><table><tr><th>dB lost in one speaker<th>chords alone<th>one phrase<th>own music<th>alike<th>what</tr>")
    for r in rows:
        own = r["its own music"]["as the place starts"]
        body.append(f"<tr><td>{html.escape(r['label'])}<td>{r['chords alone, dry']['mono loss dB']}<td>{r['one phrase, all four']['mono loss dB']}<td>{own['mono loss dB']}<td>{own['alike']}<td>{html.escape(r['what'])}</tr>")
    body.append("</table><p><small>40 dB or more is gone. A few dB is what any wide sound pays, and isn't a fault. All of it: report.json</small></p><table><tr><th>RUST CLAWS' chords, cross<th>lost in one speaker<th>each ear has them at</tr>")
    body += [f"<tr><td>{s['cross']}<td>{s['mono loss dB']} dB<td>{s['each ear dB']} dB</tr>" for s in sw]
    body.append("</table><p><small>-1.0 is what it is; -0.5 is the experiment, and what BLACK FUR has always had.</small></p>")
    (OUT / "index.html").write_text("\n".join(body))


def main():
    (OUT / "untouched").mkdir(parents=True, exist_ok=True)
    for b in (ORDINARY, EXPERIMENT):
        compile_(*b)
    jobs = [(v, ORDINARY, PLACE[v]) for v in range(len(PLACE))] + [(RUST, EXPERIMENT, "RUST CLAWS, the experiment")]
    with ThreadPoolExecutor(6) as ex:
        got = list(ex.map(lambda j: place(j[0], j[1], f"w{j[1][0]}"), jobs))
        sw = ex.submit(sweep).result()
    rows = [dict(r, label=j[2] + (" (off the shelf)" if j[0] == TOY and j[1] == ORDINARY else "")) for j, (r, _) in zip(jobs, got)]
    fix = {}
    for i, (name, (l, r, want)) in enumerate(ears.fixtures().items()):
        n = ears.numbers(l, r)
        fix[name] = (n, ears.verdict(n), want)
        if "--numbers" not in sys.argv:
            (OUT / "clips").mkdir(exist_ok=True)
            ears.write(OUT / "clips" / f"fixture-{i}-both.wav", (l, r)), ears.write(OUT / "clips" / f"fixture-{i}-added.wav", (ears.fold(l, r),))
    show(rows, fix, sw)
    (OUT / "report.json").write_text(json.dumps({"fold-down": "(left + right) / 2, nothing after it", "own music": OWN, "places": rows, "cross": sw,
                                                 "fixtures": {k: {"numbers": n, "said": s, "should say": w} for k, (n, s, w) in fix.items()}}, indent=1))
    if "--numbers" not in sys.argv:
        by = {(j[0], j[1]): c for j, (_, c) in zip(jobs, got)}
        page([(x, by[(x[0], x[1])]) for x in LISTEN], rows, fix, sw)
        print(f"\n{OUT / 'index.html'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

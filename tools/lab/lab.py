#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The lab: the FM-1's own music and sound, on this computer, measured. docs/design-by-playing/LAB.md.

  lab.py quick      about half a minute. Every place once, the voices one note at a time, and whether the measures themselves work
  lab.py full       every knob at three places in every place, folding back over the whole keyboard, and twenty minutes of each place. --minutes 480 for a night
  lab.py keep       makes the last quick run the one that later ones are compared with (app/build/lab/kept.json; only means something on the same computer)
  --no-pictures     numbers only
  --feel 11         an experiment of app/sound/feel.h, FEEL_MOVE and FEEL_TOUCH, in app/build/lab-11 (docs/movement-and-touch/README.md)

app/build/lab/NAME/: index.html, report.json, the pictures, the WAVs (24 bits, as they came) and every event with its frame. It ends with 1 if something is WRONG.
What this can't say: whether it is good, and anything about how an FM-1 copes. It never looks for one."""
import argparse
import csv
import hashlib
import html
import json
import os
import platform
import subprocess
import sys
import time
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

import numpy as np
import scipy

sys.path.insert(0, str(Path(__file__).parent))
import detect as d  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
LAB = ROOT / "app/build/lab"
SCHEMA = 1
PLACE = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
KNOB = ["BRIGHT", "FUZZY", "BOUNCY", "DREAMY", "SHAPE", "WIDE", "METAL", "CHONK", "GROWL", "GRIT", "AIR", "SQUELCH", "SOFT", "LENGTH", "TAIL", "SNAP",
        "SPEED", "AMOUNT", "WHERE", "SWIRL", "ECHO", "GAP", "ROOMY", "PUMP", "V.PANCAKE", "V.ZED", "V.G", "V.PICKLES"]
AT = ("lead", "spark", "bass", "chord", "chord_off", "bass_off", "rest", "rise", "hush", "slam", "beat")
WORK = min(6, os.cpu_count() or 2)


def run(*cmd):
    return subprocess.run([str(c) for c in cmd], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()


def build(feel=None):
    cc = os.environ.get("CC", "cc")
    flags = "-O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -DLAB -ffp-contract=off -Ibase/include -Ibase/device -Iapp".split()
    if feel:
        flags += [f"-DFEEL_MOVE={feel[0]}", f"-DFEEL_TOUCH={feel[1]}"]
    music = ["app/save/creation.c", "app/music/music.c", "-lm"]
    LAB.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor() as pool:
        for job in [pool.submit(run, cc, *flags, "-o", LAB / name, "tools/listen/render.c", voice, *music)
                    for name, voice in (("render", "app/sound/sound.c"), ("render_plain", "tools/lab/plain_voice.c"))]:
            job.result()
    src = hashlib.sha256(b"".join(p.read_bytes() for p in sorted((ROOT / "app").rglob("*.[ch]")) if "build" not in p.relative_to(ROOT / "app").parts)).hexdigest()
    return {"commit": run("git", "rev-parse", "HEAD"), "changed since": bool(run("git", "status", "--porcelain", "--", "app", "tools")), "app sources, sha256": src,
            "compiler": run(cc, "--version").splitlines()[0], "flags": " ".join(flags), "computer": f"{platform.system()} {platform.machine()}",
            "python": platform.python_version(), "numpy": np.__version__, "scipy": scipy.__version__}


class Take:
    """one render: what was asked for, what happened, and how it sounded"""

    def __init__(self, out, name, tool="render", **args):
        self.name, self.args, self.wav, self.log = name, args, out / f"{name}.wav", out / f"{name}.csv"
        self.line = f"{tool} " + " ".join(f"{k}={v}" for k, v in args.items())
        run(LAB / tool, f"out={self.wav}", f"log={self.log}", "bits=24", *(f"{k}={v}" for k, v in args.items()))
        self.events, self.seconds = [], []
        with open(self.log) as f:
            self.head = next(f)
            for r in csv.DictReader(f):
                t = int(r["frame"]) / d.FS
                if r["what"] == "second":
                    lean, limit, wrong = r["more"].split("/")
                    self.seconds.append((t, int(r["note"]), float(r["vel"]), float(r["secs"]), float(lean), float(limit), int(wrong)))
                else:
                    self.events.append((t, r["what"], int(r["note"] or 0), float(r["vel"] or 0), float(r["secs"] or 0), r["more"]))
        self.x = d.load(self.wav)

    def when(self, *what):
        return [e[0] for e in self.events if e[1] in what]


# ------------------------------------------------------------------ what is looked at
def place(out, v, secs=20):
    """a place as it comes, busy enough to hear everybody; stopped before the end, so that stopping is in it"""
    bpm = [124, 84, 108, 88, 74, 104, 72, 136, 84][v]
    stop = int((secs - 6) * bpm / 240)
    t = Take(out, f"place-{v}", vibe=v, seed=5, secs=secs, song=0, do=f"{stop}:play:0")
    x, rest = t.x, t.when("rest")[0]
    play = x[: int(rest * d.FS)]
    j = d.jumps(x, t.when(*AT))
    last = [s for s in t.seconds if s[0] > rest + 1.2]
    alike, lost = d.ears(play)
    notes = [e for e in t.events if e[1] in ("lead", "spark", "bass", "chord")]
    r = {"peak, dBFS": round(float(d.db(np.abs(x).max())), 2), "true peak, dBFS": round(float(d.db(d.true_peak(x))), 2), "level, dBFS": round(float(d.db(d.rms(play))), 1),
         "offset": round(d.dc(play), 5), "limiter, least": round(min(s[5] for s in t.seconds), 3), "sums gone wrong": t.seconds[-1][6],
         "silences over 1 s": d.silences(play), "corners at a note": sum(q[2] for q in j), "corners elsewhere": [(round(a, 4), round(b, 1)) for a, b, q in j if not q],
         "ears alike": round(alike, 2), "one speaker loses, dB": round(-lost, 1), "octaves from 31 Hz, dB": d.octaves(play), "smallest click it would find": smallest_click(t), "notes": len(notes),
         "lowest and highest": [min(e[2] for e in notes), max(e[2] for e in notes)], "gates after it stopped": max((s[1] for s in last), default=0),
         "4 s after it stopped, dBFS": round(float(d.db(d.rms(x[int((rest + 4) * d.FS):int((rest + 5) * d.FS)]))), 1), "sha256": hashlib.sha256(t.wav.read_bytes()).hexdigest()}
    wrong = []
    if r["sums gone wrong"]:
        wrong.append("a sum went wrong and it began again from silence")
    if np.abs(x).max() >= 0.9999:
        wrong.append("it reached the end of the scale")
    if r["offset"] > 0.01:
        wrong.append("it leans to one side")
    if r["gates after it stopped"]:
        wrong.append("a gate stayed open after it stopped")
    if r["4 s after it stopped, dBFS"] > r["level, dBFS"] - 20:
        wrong.append("it goes on after it stopped")
    if any(b - a > 6 for a, b in r["silences over 1 s"]):
        wrong.append("more than six seconds of nothing while it plays")
    return t, r, wrong


def smallest_click(t):
    """the same place with a step put in it at eight moments: the smallest that is found at least at seven of them. Anything smaller would go unseen here, and this says so"""
    ev, stop = t.when(*AT), t.when("rest")[0]
    moments = [int(s * d.FS) for s in np.linspace(3.05, stop - 1, 8)]
    for size in (0.003, 0.01, 0.03, 0.1, 0.3):
        found = 0
        for m in moments:
            x = t.x[m - d.FS:m + d.FS].copy()
            x[d.FS:] += size
            j = d.jumps(x, [e - (m - d.FS) / d.FS for e in ev])
            found += any(abs(q[0] - 1) < 0.002 for q in j)
        if found >= 7:
            return size
    return "over 0.3"


def timing(out):
    """the plain voice: a note is exactly as long and as high as it was asked to be, so all of this is the music's and the scheduler's doing"""
    got, wrong = {}, []
    for v, bpm10 in ((0, 1240), (6, 725), (7, 1999)):
        t = Take(out, f"timing-{v}", tool="render_plain", vibe=v, seed=3, secs=60, song=0, bpm=bpm10, swing=0)
        beat = np.array(t.when("beat"))
        n = np.arange(len(beat))
        each, first = np.polyfit(n, beat, 1)
        late = (beat - first - each * n) * 1000                      # against its own steady beat; and then that against what was asked
        slow = (each / (600.0 / bpm10) - 1) * 1e6
        midi = [e for e in t.events if e[1] == "midi_on"]
        asked = [e for e in t.events if e[1] in ("lead", "spark", "bass", "chord")]
        ahead = [(e[0] * d.FS) % 256 / 44.1 for e in midi]
        ons = {}
        long = []
        for e in t.events:
            if e[1] == "midi_on":
                ons[e[2], e[5]] = e[0]
            elif e[1] == "midi_off" and (e[2], e[5]) in ons:
                long.append(e[0] - ons.pop((e[2], e[5])))
        got[f"{bpm10 / 10:g} beats a minute"] = {"beats": len(beat), "a beat off by, ms, most": round(float(np.abs(late).max()), 3), "slower than asked, in a million": round(float(slow)),
                                               "notes": len(asked), "same notes over MIDI": len(midi), "a MIDI note leaves early by, ms, most": round(max(ahead), 2), "let go of": len(long)}
        if np.abs(late).max() > 1.0:     # sound.h is asked every 32 frames, 0.73 ms: that and a little
            wrong.append(f"at {bpm10 / 10} a beat is {np.abs(late).max():.2f} ms off")
        if abs(slow) > 200:              # play.h rounds the step down: up to 1 in 6300 at 40 beats a minute, less when quicker
            wrong.append(f"at {bpm10 / 10} it is {slow:.0f} in a million slow")
        if len(ons) > 8:
            wrong.append(f"at {bpm10 / 10} {len(ons)} MIDI notes were never let go of")
    t = Take(out, "timing-one", tool="render_plain", secs=6, say="1:lead:69:0.8:0.5,2:spark:81:0.8:0.1,3:bass:45:0.8:1.0")
    e = d.envelope(t.x)
    for (at, what, note, _, secs, _m), a in zip([q for q in t.events if q[1] in ("lead", "spark", "bass")], (1, 2, 3)):
        seg = e[a * 1000 - 10:a * 1000 + int(secs * 1000) + 60]
        on = np.nonzero(seg > seg.max() / 2)[0]
        long = (on[-1] - on[0] + 1) / 1000
        hz = d.pitch(t.x[int((at + 0.01) * d.FS):int((at + secs - 0.01) * d.FS), 0], 440 * 2 ** ((note - 69) / 12))
        cents = 1200 * np.log2(hz / (440 * 2 ** ((note - 69) / 12)))
        start = (a * 1000 - 10 + on[0]) / 1000 - at
        got[f"one {what}"] = {"asked, s": secs, "heard, s": round(float(long), 3), "starts after, ms": round(float(start) * 1000, 1), "cents off": round(float(cents), 2)}
        if abs(long - secs) > 0.005 or abs(cents) > 1.5 or abs(start) > 0.005:
            wrong.append(f"one {what}: {got[f'one {what}']}")
    return got, wrong


def voices(out, v):
    """one note of Pancake's in this place, dry: three lengths, and what each does"""
    got, lines, wrong = {}, [], []
    for secs in (0.15, 0.6, 2.0):
        t = Take(out, f"note-{v}-{secs}", vibe=v, secs=5, dry=1, say=f"1:lead:60:0.8:{secs}")
        e = d.envelope(t.x)
        top = int(np.argmax(e[1000:4500]))
        half = np.nonzero(e[1000:1000 + top + 1] > e[1000 + top] / 2)[0][0]
        gone = np.nonzero(e[1000 + top:] < e[1000 + top] / 10)[0]
        lines.append((secs, e[900:4500]))
        got[f"{secs} s"] = {"half way up after, ms": int(half), "loudest after, ms": top, "20 dB down after, s": round((top + int(gone[0])) / 1000, 3) if len(gone) else "over 3.9"}
    hz = d.pitch(Take(out, f"pitch-{v}", vibe=v, secs=3, dry=1, p5=0, p7=0, p8=0, p13=100, p14=100, say="0.5:lead:69:0.8:2").x[int(0.7 * d.FS):int(2 * d.FS), 0], 440)
    cents = float(1200 * np.log2(hz / 440))
    got["an A is off by, cents"] = round(cents, 2)
    if abs(cents) > 4.6:                 # half of 9 cents is what a note may be detuned by chance
        wrong.append(f"{PLACE[v]}: an A is {cents:.1f} cents off")
    return got, lines, wrong


SUDDEN = [("six at one ear, taken over by six at the other", "+".join(f"spark:{n}:0.8:3:1" for n in (45, 50, 55, 60, 65, 70))), ("a second note on top", "lead:67:0.8:3"), ("a seventh note, one makes way", "+".join(f"lead:{n}:0.7:3" for n in (48, 52, 55, 60, 64, 67, 71))), ("a note ends", "lead:60:0.8:0.02"),
          ("the bass again, before it ended", "bass:45:0.8:2"), ("the bass lets go", "bass:33:0.8:0.02"), ("another chord", "chord:55:0.8:0+chord:59:0.8:1+chord:62:0.8:2"), ("the chord off", "chord:0:0:0"),
          ("everybody rests", "rest:0:0:0"), ("BRIGHT thrown open", "knob:0:0.7:0"), ("BRIGHT shut", "knob:0:0.25:0"), ("the LEVEL of all to 0", "+".join(f"knob:{k}:0:0" for k in (24, 25, 26, 27))),
          ("and back", "+".join(f"knob:{k}:0.7:0" for k in (24, 25, 26, 27))), ("ECHO's GAP moved", "knob:21:0.9:0"), ("ROOMY from none to all", "knob:22:1:0"), ("another place's voices", "vibe:NEXT:0:0")]


def sudden(out, v):
    """every sudden thing there is, one a second, on top of a dark smooth lead, bass and chord: nothing there has an edge of its own, so an edge is a click.
    In a full mix a saw's own edges hide them (see `smallest click it would find`), which is why this is here"""
    say, times = [], []
    for i, (_, what) in enumerate(SUDDEN):
        at = 1.5 + 1.2 * i
        say += [f"{at - 0.6:.2f}:lead:57:0.7:0.9", f"{at - 0.59:.2f}:bass:33:0.7:0.9", f"{at - 0.58:.2f}:chord:57:0.6:0"]
        times.append(at)
        if i == 0:
            say += [f"{at - 0.07:.2f}:spark:{n}:0.8:3:0" for n in (45, 50, 55, 60, 65, 70)]
        say += [f"{at:.2f}:{w.replace('NEXT', str((v + 1) % 9))}" for w in what.split("+")]
    t = Take(out, f"sudden-{v}", vibe=v, secs=23, dry=1, p0=25, p1=20, p4=0, p5=0, p6=0, p7=0, p8=0, p9=0, p11=0, p15=0, p20=50, p13=60, p14=60, say=",".join(say))
    m = t.x.mean(axis=1)
    got, wrong = {}, []
    quiet = m.copy()
    for (name, _), at in zip(SUDDEN, times):
        a = int((at - 0.02) * d.FS)
        seg = t.x[a:a + int(0.35 * d.FS)]
        j = [q for q in d.jumps(seg, ratio=4.0, least=0.004)]
        got[name] = round(max((q[1] for q in j), default=0), 1)
        if j:
            wrong.append(f"{PLACE[v]}, {name}: a corner {got[name]} times those near it, {at - 0.02 + j[0][0]:.4f} s into sudden-{v}.wav")
    found = []
    for size in (0.001, 0.003, 0.01, 0.03, 0.1):
        n = 0
        for at in times:
            k = int((at - 0.3) * d.FS)
            s = quiet[k - d.FS // 4:k + d.FS // 4].copy()
            s[d.FS // 4:] += size
            n += any(abs(q[0] - 0.25) < 0.002 for q in d.jumps(s))
        found.append((size, n))
    got["the smallest it would find"] = next((s for s, n in found if n >= len(times) - 1), "over 0.1")
    return got, wrong


def folding(out, notes, shapes=((67, 0, "saw"), (100, 0, "square"), (67, 60, "saw, GROWL at 60"))):
    """steady notes up the keyboard with nothing noisy or moving in them: what of the sound is on no multiple of the note"""
    got = {}

    def one(job):
        (shape, growl, name), n = job
        t = Take(out, f"fold-{shape}-{growl}-{n}", vibe=7, secs=2, dry=1, p0=100, p1=50, p2=50, p3=50, p4=shape, p5=0, p6=0, p7=0, p8=growl, p9=0, p11=0, p12=0, p13=100, p14=100, p15=0, p17=0,
                 say=f"0.2:lead:{n}:0.8:1.8")
        os.remove(t.wav)
        return name, n, round(d.astray(t.x[int(0.7 * d.FS):int(1.7 * d.FS), 0], 440 * 2 ** ((n - 69) / 12)), 1)

    with ThreadPoolExecutor(WORK) as pool:
        for name, n, a in pool.map(one, [(s, n) for s in shapes for n in notes]):
            got.setdefault(name, {})[n] = a
    t = np.arange(d.FS) / d.FS
    got["a careless saw, to compare"] = {n: round(d.astray(2 * ((440 * 2 ** ((n - 69) / 12) * t) % 1) - 1, 440 * 2 ** ((n - 69) / 12)), 1) for n in notes}
    return got


def same_twice(out):
    a, b = (Take(out, f"twice-{k}", vibe=2, seed=9, secs=10, do="1:drop").wav for k in (1, 2))
    same = a.read_bytes() == b.read_bytes()
    os.remove(b)
    return {"the same twice, to the last bit": same}, [] if same else ["the same render twice, and it isn't the same"]


def one_knob(job):
    out, v, k, at = job
    t = Take(out, f"knob-{v}-{k}-{at}", vibe=v, seed=5, secs=12, song=0, **{f"p{k}": at})
    j = [(round(a, 3), round(b, 1)) for a, b, q in d.jumps(t.x, t.when(*AT)) if not q]
    r = (float(np.abs(t.x).max()), d.dc(t.x[d.FS:]), t.seconds[-1][6], len(j), float(d.db(d.true_peak(t.x))), min(s[5] for s in t.seconds))
    os.remove(t.wav)
    os.remove(t.log)
    return job, r, j


def every_knob(out):
    """each knob at 0, a half and 1, in every place. Only what is wrong is kept"""
    rows, wrong, corners = [], [], []
    with ProcessPoolExecutor(WORK) as pool:
        for (_, v, k, at), r, j in pool.map(one_knob, [(out, v, k, at) for v in range(9) for k in range(28) for at in (0, 50, 100)], chunksize=6):
            name = f"{PLACE[v]}, {KNOB[k]} at {at}"
            rows.append((name, *r))
            if r[0] >= 0.9999 or r[1] > 0.01 or r[2]:
                wrong.append(f"{name}: peak {r[0]:.3f}, offset {r[1]:.4f}, {r[2]} sums gone wrong")
            if j:
                corners.append({"where": name, "at": j[:5], "do": f"vibe={v} seed=5 secs=12 song=0 p{k}={at}"})
    return {"renders": len(rows), "highest true peak, dBFS": round(max(r[5] for r in rows), 2), "largest offset": round(max(r[2] for r in rows), 5), "limiter, least": round(min(r[6] for r in rows), 3),
            "corners away from any note": corners}, wrong


def long_run(out, v, minutes):
    log = out / f"long-{v}.csv"
    run(LAB / "render", "out=/dev/null", f"log={log}", f"vibe={v}", "seed=31", f"secs={minutes * 60}")
    s = []
    with open(log) as f:
        next(f)
        for r in csv.DictReader(f):
            if r["what"] == "second":
                lean, limit, wrong = r["more"].split("/")
                s.append((int(r["note"]), float(r["vel"]), float(r["secs"]), float(lean), float(limit), int(wrong)))
    os.remove(log)
    a = np.array(s)
    level = d.db(a[:, 2])
    quiet = longest = 0
    for x in level < -60:
        quiet = quiet + 1 if x else 0
        longest = max(longest, quiet)
    part = len(a) // 4
    r = {"minutes": minutes, "loudest": round(float(a[:, 1].max()), 3), "largest offset": round(float(a[:, 3].max()), 5), "limiter, least": round(float(a[:, 4].min()), 3), "longest quiet, s": longest,
         "level, each quarter, dBFS": [round(float(d.db(np.sqrt(np.mean(a[i * part:(i + 1) * part, 2] ** 2)))), 1) for i in range(4)], "most gates open": int(a[:, 0].max()), "sums gone wrong": int(a[-1, 5])}
    wrong = [f"{PLACE[v]}, {minutes} minutes: {what}" for what, bad in (("a sum went wrong", r["sums gone wrong"]), ("it leans", r["largest offset"] > 0.01), ("nothing for a quarter of a minute", longest > 15),
                                                                            ("it reached the end of the scale", r["loudest"] >= 0.9999)) if bad]
    return r, wrong


# ------------------------------------------------------------------ and written down
def compare(report):
    kept = LAB / "kept.json"
    if not kept.exists():
        return {"kept": None}, []
    was = json.loads(kept.read_text())
    exact = all(was["build"][k] == report["build"][k] for k in ("compiler", "flags", "computer"))
    moved = []
    for name, r in report["places"].items():
        w = was["places"][name]
        if exact and w["sha256"] != r["sha256"] or not exact and abs(w["level, dBFS"] - r["level, dBFS"]) > 0.5:
            moved.append(f"{name}: level {w['level, dBFS']} then {r['level, dBFS']}, notes {w['notes']} then {r['notes']}")
    return {"kept": was["build"]["commit"], "how": "to the last bit: the same compiler and computer" if exact else "level to 0.5 dB: another compiler or computer", "moved": moved}, []


def table(rows, head):
    e = lambda x: html.escape(str(x))
    return "<div class=wide><table><tr>" + "".join(f"<th>{e(h)}" for h in head) + "</tr>" + "".join("<tr>" + "".join(f"<td>{e(c)}" for c in r) + "</tr>" for r in rows) + "</table></div>"


def page(out, rep, pictures):
    keys = [k for k in next(iter(rep["places"].values())) if k not in ("sha256", "octaves from 31 Hz, dB")]
    short = lambda x: "none" if x == [] else x
    img = lambda n, alt: f'<figure><img src="{n}.png" alt="{html.escape(alt)}"></figure>' if pictures else ""
    long = rep.get("long")
    body = f"""<h1>The lab: {rep['what']}</h1>
<p>{rep['made']}, {rep['took, s']} s. Commit <code>{rep['build']['commit'][:12]}</code>{' <b>and changes not committed</b>' if rep['build']['changed since'] else ''}, sources <code>{rep['build']['app sources, sha256'][:12]}</code>. {html.escape(rep['build']['compiler'])}, {rep['build']['computer']}.
Everything here is measured from sound the FM-1's own code made on this computer. No FM-1 was involved, and nobody listened.</p>
<h2>Wrong</h2>{'<ul>' + ''.join(f'<li>{html.escape(w)}' for w in rep['wrong']) + '</ul>' if rep['wrong'] else '<p>Nothing that these checks look for.</p>'}
<h2>To look at</h2><p>A corner is a sudden bend in the wave, four times any near it, away from any note. It may be a click, or two waves that happen to meet. The picture and the WAV at that second say which.</p>
<h3>With dark, smooth voices, where an edge is a click</h3>
{'<ul>' + ''.join(f'<li>{html.escape(w)}' for w in rep['corners to look at']) + '</ul>' if rep['corners to look at'] else '<p>None.</p>'}
{table([[k] + [r[k] for r in rep['sudden'].values()] for k in next(iter(rep['sudden'].values()))], ['0: nothing'] + list(rep['sudden']))}
<h3>In the full mixes</h3><p>These can hide a big click: the last column of the next table says how big, as a part of full scale.</p>
{table([(n, short(r['corners elsewhere']), rep['commands'][n]) for n, r in rep['places'].items() if r['corners elsewhere']], ['place', '(second, times the usual)', 'to hear it again']) if any(r['corners elsewhere'] for r in rep['places'].values()) else '<p>None in the nine places.</p>'}
{table([(c['where'], c['at'], c['do']) for c in rep['knobs']['corners away from any note'][:40]], ['with a knob turned', '(second, times the usual)', 'to hear it again']) if rep.get('knobs', {}).get('corners away from any note') else ''}
<h2>Compared with the run that was kept</h2><p>{'No run has been kept: <code>lab.py keep</code>.' if not rep['compared']['kept'] else f"Commit <code>{rep['compared']['kept'][:12]}</code>, {rep['compared']['how']}. " + ('Nothing moved.' if not rep['compared']['moved'] else 'Moved: ' + html.escape('; '.join(rep['compared']['moved'])))}</p>
<h2>Every place, as it comes</h2>{table([[n] + [short(r[k]) for k in keys] for n, r in rep['places'].items()], ['place'] + keys)}
{''.join(f"<h3>{n}</h3>" + img(f'place-{i}', n) + f"<audio controls preload=none src='place-{i}.wav'></audio><p><code>{html.escape(rep['commands'][n])}</code></p>" for i, n in enumerate(rep['places']))}
<h2>How low, how high</h2>{img('octaves', 'share of each octave, by place')}{table([[n] + r['octaves from 31 Hz, dB'] for n, r in rep['places'].items()], ['dB under the whole', 31, 63, 125, 250, 500, '1k', '2k', '4k', '8k', '16k'])}
<h2>One note, three lengths</h2>{img('notes', 'envelopes')}{table([[n, k, *(v.values() if isinstance(v, dict) else [v])] for n, r in rep['voices'].items() for k, v in r.items()], ['place', 'asked for', 'half way up, ms (or cents)', 'loudest, ms', '20 dB down, s'])}
<h2>Folding back</h2><p>Steady notes with nothing noisy in them. What is on no multiple of the note, against all of it. Lower is cleaner. The careless saw is there for size.</p>{img('folding', 'aliasing by note')}{table([[n] + list(r.values()) for n, r in rep['folding'].items()], ['dB'] + list(next(iter(rep['folding'].values()))))}
<h2>On time</h2><p>With the plain voice, so this is the music and the scheduler alone.</p>{table([[k, html.escape(json.dumps(v))] for k, v in rep['timing'].items()], ['', ''])}
{'<h2>For a long time</h2>' + table([[n] + list(r.values()) for n, r in long.items()], ['place'] + list(next(iter(long.values())))) if long else ''}
{'<h2>Every knob, three places each</h2>' + table([[k, v] for k, v in rep['knobs'].items() if k != 'corners away from any note'] + [['corners away from any note, in how many', len(rep['knobs']['corners away from any note'])]], ['', '']) if 'knobs' in rep else ''}
<h2>Do the measures work?</h2>{table([(w, 'yes' if ok else 'NO', x) for w, ok, x in rep['calibration']], ['', '', ''])}"""
    css = "body{font:16px/1.5 system-ui;margin:2rem auto;max-width:1120px;padding:0 16px;color:#191919;background:#fff}table{border-collapse:collapse;font-size:13px;font-variant-numeric:tabular-nums}td,th{padding:4px 8px;border-bottom:1px solid #ddd;text-align:left;vertical-align:top}.wide{overflow-x:auto}img{max-width:100%}figure{margin:0}code{font-size:12px;overflow-wrap:anywhere}audio{width:100%}"
    (out / "index.html").write_text(f"<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>The lab: {rep['what']}</title><style>{css}</style>{body}</html>")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["quick", "full", "keep"])
    ap.add_argument("--minutes", type=int, default=20)
    ap.add_argument("--no-pictures", action="store_true")
    ap.add_argument("--feel")
    a = ap.parse_args()
    if a.feel:
        global LAB
        LAB = ROOT / f"app/build/lab-{a.feel}"
    if a.what == "keep":
        (LAB / "kept.json").write_text((LAB / "quick/report.json").read_text())
        return print("kept")
    t0 = time.time()
    out = LAB / a.what
    out.mkdir(parents=True, exist_ok=True)
    rep = {"schema": SCHEMA, "what": a.what, "made": time.strftime("%Y-%m-%d %H:%M"), "build": build(a.feel), "wrong": []}
    rep["calibration"] = d.calibrate()
    rep["wrong"] += [f"a measure doesn't work: {w}" for w, ok, _ in rep["calibration"] if not ok]
    with ThreadPoolExecutor(WORK) as pool:
        places = list(pool.map(lambda v: place(out, v), range(9)))
        notes = list(pool.map(lambda v: voices(out, v), range(9)))
        jolts = list(pool.map(lambda v: sudden(out, v), range(9)))
        on_time, twice = pool.submit(timing, out), pool.submit(same_twice, out)
    rep["places"] = {PLACE[v]: r for v, (_, r, _) in enumerate(places)}
    rep["commands"] = {PLACE[v]: t.line for v, (t, _, _) in enumerate(places)}
    rep["voices"] = {PLACE[v]: g for v, (g, _, _) in enumerate(notes)}
    rep["sudden"] = {PLACE[v]: g for v, (g, _) in enumerate(jolts)}
    rep["corners to look at"] = [w for _, ws in jolts for w in ws]
    rep["wrong"] += [f"{PLACE[v]}: {w}" for v, (_, _, ws) in enumerate(places) for w in ws] + [w for _, _, ws in notes for w in ws]
    rep["timing"], w = on_time.result()
    rep["wrong"] += w
    rep["again"], w = twice.result()
    rep["wrong"] += w
    rep["folding"] = folding(out, range(48, 105, 1 if a.what == "full" else 8))
    if a.what == "full":
        rep["knobs"], w = every_knob(out)
        rep["wrong"] += w
        with ThreadPoolExecutor(WORK) as pool:
            runs = list(pool.map(lambda v: long_run(out, v, a.minutes), range(9)))
        rep["long"] = {PLACE[v]: r for v, (r, _) in enumerate(runs)}
        rep["wrong"] += [w for _, ws in runs for w in ws]
    rep["compared"], _ = compare(rep)
    if not a.no_pictures:
        import pictures
        pictures.everything(out, [(PLACE[v], t, r) for v, (t, r, _) in enumerate(places)], [(PLACE[v], ln) for v, (_, ln, _) in enumerate(notes)], rep["folding"])
    rep["took, s"] = round(time.time() - t0)
    (out / "report.json").write_text(json.dumps(rep, indent=1))
    page(out, rep, not a.no_pictures)
    for name, r in rep["places"].items():
        print(f"{name:15} level {r['level, dBFS']:6} true peak {r['true peak, dBFS']:6}  limiter {r['limiter, least']}  corners {len(r['corners elsewhere'])}")
    for w in rep["corners to look at"]:
        print("look at", w)
    print("moved since the kept run:", rep["compared"].get("moved") if rep["compared"]["kept"] else "(none kept)")
    for w in rep["wrong"]:
        print("WRONG", w)
    print(f"{'WRONG: ' + str(len(rep['wrong'])) if rep['wrong'] else 'nothing wrong that this looks for'}. {rep['took, s']} s. {out / 'index.html'}")
    return bool(rep["wrong"])


if __name__ == "__main__":
    sys.exit(main())

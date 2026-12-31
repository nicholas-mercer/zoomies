#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A page to choose by ear, without being told which is which: the released instrument, and the two experiments of app/sound/feel.h (docs/movement-and-touch/README.md).

    python3 tools/feel/listen.py && open app/build/feel/listen/index.html

Twelve questions, 15 to 20 minutes; more.html has eight others for whoever wants them. In each, A, B and C have the same notes at the same moments and the same hands on the same
knobs, and only the sound differs. key.html says which was which, how each was made and what was done to its loudness: open it afterwards. The released one is made from the
source of v1.8.2-beta1, out of git, not from this checkout. Needs ffmpeg and python3 with numpy and scipy; a minute. Zoomies' own music only, made here."""
import base64
import concurrent.futures as cf
import hashlib
import html
import io
import json
import random
import re
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from common import KNOB, PLACE, ROOT, compile_  # noqa: E402
from measuring_build import commit as built_from  # noqa: E402

OUT = ROOT / "app/build/feel/listen"
RELEASED = "v1.8.2-beta1"
LOUD, CEILING = -18.0, -1.0
KINDS = {"released": (0, 0), "gentle": (1, 1), "lively": (2, 2)}
BPM = [124, 78, 104, 88, 94, 132, 70, 138, 92]
ROOM, FUR, CLAWS, SUN, AM, BOX, WINDOW, LASER, SOFA = range(9)
K = {n: i for i, n in enumerate(KNOB)}
FIRST_SEED = 21001                       # and on, in order: nobody chose them by ear or by number


def notes(*n):
    return ",".join(f"{at:g}:{who}:{note}:{vel:g}:{long:g}" for at, who, note, vel, long in n)


def turn(name, *stops, say=True, every=0.12):
    """a hand on a knob: (when, where 0..100), and in a straight line between them. `when`: seconds in a scene of notes, bars in a tune"""
    out = []
    for (a, x), (b, y) in zip(stops, stops[1:]):
        n = max(int((b - a) / every), 1)
        out += [(a + (b - a) * i / n, x + (y - x) * i / n) for i in range(n)]
    out.append(stops[-1])
    return ",".join(f"{t:.3f}:knob:{K[name]}:{v / 100:.4f}:0" if say else f"{t:.3f}:knob:{K[name]}:{v:.0f}" for t, v in out)


def hand(*what):
    return ",".join(sorted(",".join(what).split(","), key=lambda x: float(x.split(":")[0])))


def knobs(**p):
    return [f"p{K[k]}={v}" for k, v in p.items()]


def scene(vibe, secs, say, dry=True, **p):
    """bare notes and a knob"""
    if "AMOUNT" in p:                    # (dry=1 puts it at nothing)
        say = hand(f"0:knob:{K['AMOUNT']}:{p.pop('AMOUNT') / 100}:0", say)
    return dict(vibe=vibe, args=[f"secs={secs}", f"dry={int(dry)}", *knobs(**p), f"say={say}"])


def tune(vibe, start, bars, do="", pre=0, **p):
    """everybody, from bar `start`. Bars in `do` count from the beginning of the clip"""
    bar = 240 / BPM[vibe]
    first = int(start * bar)
    moved = ",".join(f"{float(x.split(':', 1)[0]) + first / bar:.4f}:{x.split(':', 1)[1]}" for x in do.split(",")) if do else ""
    return dict(vibe=vibe, args=["song=0", "settled=1", f"from={first}", f"secs={int(bars * bar) + 1}", *knobs(**p), *([f"do={moved}"] if do else [])])


HELD = [(0.3, "lead", 57, .8, 13.4)]
SIX = [(i * 2.6 + .3, "lead", n, .8, 1.5) for i, n in enumerate((60, 60, 60, 60, 60, 60))]
SOFTER = [(i * 2 + .3 + d, "lead", n, v, .9) for i in range(6) for d, n, v in ((0, 55, .35), (1, 62, 1))]
LENGTHS = ",".join(f"{i * 2.6 + .1:g}:knob:{K['LENGTH']}:{i / 5:g}:0" for i in range(6))
SOFTS = ",".join(f"{i * 2 + .1:g}:knob:{K['SOFT']}:{i / 5:g}:0" for i in range(6))
STOPS = ",".join(f"{t}:knob:{K['WHERE']}:{w}:0" for t, w in ((2, .4), (4, .65), (6, .9), (8, .1), (10, .65), (12, .1)))
LONG = "Which way does the knob get you somewhere for most of its turn?"

# of what it is about ("movement" or "touch"), a heading, what is done, and how
SHORT = [
    ("movement", "One held note while WHERE is turned", "WHERE goes to its next stop every two seconds. AMOUNT is all the way up.", None,
     scene(AM, 14, hand(f"0:knob:{K['AMOUNT']}:1:0", notes(*HELD), STOPS), SPEED=45, WHERE=10)),
    ("movement", "A slow wiggle on the brightness, AMOUNT turned up", "One pet alone. AMOUNT goes from nothing to all of it in twelve seconds. BRIGHT is already high.", LONG,
     scene(ROOM, 15, hand(turn("AMOUNT", (0, 0), (1, 0), (13, 100)), notes((.3, "lead", 53, .8, 13.6))), BRIGHT=80, SPEED=55, WHERE=0, LENGTH=100)),
    ("movement", "A slow wiggle on the pitch, AMOUNT turned up", "One pet alone. AMOUNT goes from nothing to all of it in twelve seconds.", LONG,
     scene(SUN, 15, hand(turn("AMOUNT", (0, 0), (1, 0), (13, 100)), notes(*((.3 + i * 2.4, "lead", n, .8, 2.2) for i, n in enumerate((62, 66, 69, 66, 62, 57))))), SPEED=62, WHERE=30, LENGTH=80)),
    ("movement", "A fast wiggle, several notes at once", "The notes come in one after another. A quick wiggle on the brightness, AMOUNT at half.", None,
     scene(BOX, 13, notes(*((.3 + i * 1.3, "lead", n, .7, 11 - i * 1.3) for i, n in enumerate((48, 55, 60, 64)))), BRIGHT=60, SPEED=82, AMOUNT=55, WHERE=0, LENGTH=100, TAIL=50)),
    ("touch", "LENGTH, from none to all of it", "The same note six times, LENGTH a fifth further each time.", LONG,
     scene(ROOM, 16, hand(notes(*SIX), LENGTHS), TAIL=30)),
    ("touch", "SOFT, from none to all of it: a string", "A quiet note and a hard one, six times, SOFT a fifth further each time.", LONG,
     scene(SUN, 13, hand(notes(*SOFTER), SOFTS), LENGTH=60)),
    ("touch", "BOUNCY, from the middle to the right, in a tune", "BOUNCY takes eight bars over it.", LONG,
     tune(BOX, 8, 10, turn("BOUNCY", (0, 50), (1, 50), (9, 100), say=False, every=.1))),
    ("movement", "A tune with a slow wiggle on it", "Everybody. AMOUNT at 60 on the brightness, nothing else turned.", None,
     tune(SOFA, 8, 10, SPEED=40, AMOUNT=60, WHERE=0)),
    ("movement", "A tune as it comes", "Everybody, and no knob turned.", None,
     tune(FUR, 8, 8)),
    ("touch", "Soft and long, in a tune", "Everybody. SOFT at 70, SNAP at 60: slow to arrive, with a bite to it.", None,
     tune(LASER, 8, 14, SOFT=70, SNAP=60)),
    ("touch", "DREAMY, from the middle to the left, in a tune", "DREAMY takes eight bars over it.", LONG,
     tune(CLAWS, 8, 10, turn("DREAMY", (0, 50), (1, 50), (9, 0), say=False, every=.1))),
    ("both", "Played for a while", "A minute and a half. BRIGHT up, AMOUNT up, WHERE round, SOFT up and down, BOUNCY right, and hands on PAWS ON on the way.", None,
     tune(AM, 8, 36, hand(turn("BRIGHT", (2, 50), (6, 80), say=False, every=.1), turn("AMOUNT", (6, 26), (10, 75), say=False, every=.1), f"13:knob:{K['WHERE']}:35,17:knob:{K['WHERE']}:0",
                             turn("SOFT", (18, 15), (21, 75), (25, 10), say=False, every=.1), turn("BOUNCY", (25, 50), (29, 100), (32, 50), say=False, every=.1),
                             "11:lean:1:100,12.5:lean:1:0,15:lean:0:100,16.5:lean:0:0,22:lean:2:100,24:lean:2:0,30:lean:0:100,30.5:lean:1:100,32:lean:0:0,32:lean:1:0")))]
MORE = [
    ("both", "RAINY WINDOW, as gentle as it is", "Everybody. AMOUNT at 50 and SOFT at 60.", None, tune(WINDOW, 8, 9, AMOUNT=50, SOFT=60)),
    ("movement", "Bright and moving", "Everybody. BRIGHT at 90, a slow wiggle on the brightness, AMOUNT at 70.", None, tune(ROOM, 8, 14, BRIGHT=90, SPEED=45, AMOUNT=70, WHERE=0)),
    ("movement", "Fuzzy and moving", "Everybody. FUZZY at 85, a quick wiggle on the growl.", None, tune(CLAWS, 8, 12, FUZZY=85, SPEED=75, AMOUNT=70, WHERE=60)),
    ("movement", "SPEED, from slow to fast", "One pet alone, long notes. SPEED goes all the way in fourteen seconds.", LONG,
     scene(LASER, 16, hand(turn("SPEED", (0, 0), (1, 0), (15, 100)), notes((.3, "lead", 45, .8, 5), (5.5, "lead", 52, .8, 5), (10.7, "lead", 57, .8, 5))), AMOUNT=60, WHERE=0, LENGTH=100)),
    ("touch", "SOFT, from none to all of it: a throat", "A quiet note and a hard one, six times, SOFT a fifth further each time.", LONG, scene(SOFA, 13, hand(notes(*SOFTER), SOFTS), LENGTH=60)),
    ("touch", "LENGTH, in a place that holds its notes", "The same note six times, LENGTH a fifth further each time.", LONG, scene(FUR, 16, hand(notes(*SIX), LENGTHS), TAIL=30)),
    ("touch", "The same notes again and again, quickly", "One pet alone, quick notes. SNAP at 80, SOFT at 40.", None,
     scene(CLAWS, 9, notes(*((.3 + i * .14, "lead", (48, 60, 55, 48)[i % 4], (.5, 1, .7, .9)[i % 4], .12) for i in range(56))), SNAP=80, SOFT=40)),
    ("both", "Another tune, for a while", "A minute. AMOUNT up, WHERE to pitch, LENGTH down and up, DREAMY left.", None,
     tune(SUN, 8, 23, hand(turn("AMOUNT", (2, 30), (6, 80), say=False, every=.1), f"8:knob:{K['WHERE']}:35", turn("LENGTH", (10, 50), (13, 5), (16, 80), say=False, every=.1),
                             turn("DREAMY", (16, 50), (20, 5), say=False, every=.1))))]


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def released():
    """its app/, out of git"""
    got = subprocess.run(["git", "-C", str(ROOT), "archive", RELEASED, "app"], capture_output=True)
    if got.returncode:
        sys.exit(f"this checkout doesn't have {RELEASED}: git fetch origin tag {RELEASED}")
    to = OUT.parent / "released"
    shutil.rmtree(to, ignore_errors=True)
    with tarfile.open(fileobj=io.BytesIO(got.stdout)) as t:
        t.extractall(to, filter="data")
    return to / "app"


def make(job):
    tool, name, seed, what = job
    wav = OUT / f"{name}.wav"
    args = [f"vibe={what['vibe']}", f"seed={seed}", "bits=24", *what["args"]]
    subprocess.run([tool, f"out={wav}", *args], check=True, capture_output=True)
    said = ffmpeg("-i", wav, "-af", "ebur128=peak=true", "-f", "null", "-")
    return {"render": " ".join(args), "LUFS": float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), "true peak dBFS": float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1]),
            "wav sha256": hashlib.sha256(wav.read_bytes()).hexdigest()}


def pack(job):
    name, gain = job
    wav = OUT / f"{name}.wav"
    ffmpeg("-i", wav, "-map_metadata", "-1", "-c:a", "flac", OUT / f"{name}-untouched.flac")
    ffmpeg("-i", wav, "-map_metadata", "-1", "-af", f"volume={gain}dB", "-c:a", "aac", "-b:a", "160k", OUT / f"{name}.m4a")
    wav.unlink()


def sound(name):
    """in the page itself: from one to another at the same moment needs a sound that can be begun anywhere, and not every server lets it"""
    f = OUT / f"{name}.m4a"
    data = base64.b64encode(f.read_bytes()).decode()
    f.unlink()
    return "data:audio/mp4;base64," + data


CSS = """:root{color-scheme:light dark;--ink:#26221e;--ground:#fbf8f2;--line:#d9d2c5;--soft:#6d665c;--hot:#b4481f}
@media(prefers-color-scheme:dark){:root{--ink:#efeae2;--ground:#1b1917;--line:#403a34;--soft:#a79e92;--hot:#ff9a6b}}
body{font:16px/1.55 system-ui,sans-serif;color:var(--ink);background:var(--ground);max-width:760px;margin:2rem auto;padding:0 16px}h1{line-height:1.2}a{color:inherit}
section{border-top:1px solid var(--line);padding:1.1rem 0}h2{font-size:1.05rem;margin:0}p{margin:.4rem 0}.s{color:var(--soft);font-size:.9rem}
.p{display:flex;gap:8px;align-items:center;margin:.6rem 0;flex-wrap:wrap}button{font:inherit;color:inherit;background:none;border:1px solid var(--line);border-radius:8px;padding:.45rem 1rem;min-width:52px;min-height:44px;cursor:pointer}
button[aria-pressed=true]{border-color:var(--hot);color:var(--hot);font-weight:600}input[type=range]{flex:1;min-width:140px;accent-color:var(--hot)}input[type=text]{width:100%;box-sizing:border-box;font:inherit;color:inherit;background:none;border:1px solid var(--line);border-radius:8px;padding:.4rem .6rem}
fieldset{border:0;padding:0;margin:.35rem 0;display:flex;flex-wrap:wrap;gap:.2rem 1rem}legend{float:left;width:100%;font-size:.95rem}label{padding:.3rem 0}textarea{width:100%;box-sizing:border-box;font:13px/1.5 ui-monospace,monospace;color:inherit;background:none;border:1px solid var(--line);border-radius:8px}
code{font-size:12px;overflow-wrap:anywhere}td,th{text-align:left;padding:.4rem .8rem .4rem 0;vertical-align:top;border-top:1px solid var(--line)}"""
JS = """
const keep='zoomies-feel-'+document.body.dataset.set, clock=t=>Math.floor(t/60)+':'+String(Math.floor(t%60)).padStart(2,'0');
let got={}; try{got=JSON.parse(localStorage.getItem(keep))||{}}catch(e){}
document.querySelectorAll('section[data-n]').forEach(s=>{
  const a={}, b={}, at=s.querySelector('input[type=range]'), out=s.querySelector('output'); let now=null;
  s.querySelectorAll('audio').forEach(x=>a[x.dataset.k]=x); s.querySelectorAll('button').forEach(x=>b[x.dataset.k]=x);
  for(const k in b) b[k].onclick=()=>{ // another one, from the same moment
    const was=now&&!a[now].paused, t=now?a[now].currentTime:0, same=now===k;
    document.querySelectorAll('audio').forEach(x=>x.pause()); document.querySelectorAll('button[aria-pressed]').forEach(x=>x.setAttribute('aria-pressed','false'));
    if(same&&was) return;
    a[k].currentTime=t>=(a[k].duration||1e9)-.05?0:t; now=k; a[k].play(); b[k].setAttribute('aria-pressed','true')};
  for(const k in a){a[k].ontimeupdate=()=>{if(now===k){at.max=a[k].duration||at.max;at.value=a[k].currentTime;out.value=clock(a[k].currentTime)}}; a[k].onended=()=>{b[k].setAttribute('aria-pressed','false');a[k].currentTime=0}}
  at.oninput=()=>{now=now||'A';a[now].currentTime=+at.value;out.value=clock(+at.value)};
});
document.querySelectorAll('[data-q]').forEach(r=>{const q=r.dataset.q;
  if(r.type==='radio'){r.checked=got[q]===r.value; r.onchange=()=>{got[q]=r.value; save()}} else {r.value=got[q]||''; r.oninput=()=>{got[q]=r.value; save()}}});
function save(){ try{localStorage.setItem(keep,JSON.stringify(got))}catch(e){}
  const by={}; document.querySelectorAll('[data-q]').forEach(r=>{const [n,w]=r.dataset.q.split('/'); if(got[r.dataset.q]) (by[n]=by[n]||{})[w]=got[r.dataset.q]});
  document.getElementById('all').value='Zoomies, movement and touch. '+document.body.dataset.set+'\\n'+Object.keys(by).map(n=>n+': '+Object.entries(by[n]).map(x=>x[0]+' '+x[1]).join('; ')).join('\\n')}
save();
document.getElementById('copy').onclick=e=>{const t=document.getElementById('all'); t.select(); (navigator.clipboard?navigator.clipboard.writeText(t.value):Promise.reject()).catch(()=>document.execCommand('copy')).then(()=>e.target.textContent='Copied')};
"""


def ask(n, what, question, answers):
    return f'<fieldset><legend>{question}</legend>' + "".join(f'<label><input type=radio name="{n}-{what}" data-q="{n}/{what}" value="{a}"> {a}</label>' for a in answers) + "</fieldset>"


def page(file, title, first, trials, clips, which, words):
    parts = []
    for i, (_, head, what, range_, how) in enumerate(trials):
        n = first + i
        place = PLACE[how["vibe"]]
        parts.append(f'<section data-n="{n}"><h2>{n}. {head}</h2><p class=s>{place}. {what}</p><div class=p>' + "".join(f"<button data-k={s} aria-pressed=false>{s}</button>" for s in "ABC")
                     + f'<input type=range min=0 max={clips[f"{n}-A"]["seconds"]} step=0.01 value=0 aria-label="where in the clip, question {n}"><output class=s>0:00</output></div>'
                     + "".join(f'<audio data-k={s} preload=auto src="{sound(f"{n}-{s}")}"></audio>' for s in "ABC")
                     + ask(n, "rather", "Which would you rather have?", ("A", "B", "C", "no preference")) + (ask(n, "range", range_, ("A", "B", "C", "all the same")) if range_ else "")
                     + ask(n, "place", f"Is it still {place}?", ("all three are", "not A", "not B", "not C", "can't say")) + f'<input type=text data-q="{n}/words" aria-label="anything else, question {n}" placeholder="anything else (a click, too much, too little)">'
                     + "<p class=s>Untouched: " + ", ".join(f'<a href="{n}-{s}-untouched.flac">{s}</a>' for s in "ABC") + "</p></section>")
    end = "" if file != "index.html" else (
        '<section><h2>And then, all in all</h2><p class=s>After opening <a href="key.html">which was which</a>: these two can be answered apart.</p>'
        + ask("Movement (WIGGLE)", "", "Movement: 1 to 4, 8, 9 and 12", ("keep as released", "gentle", "lively", "no preference", "play it first"))
        + ask("Touch (TOUCH, BOUNCY, DREAMY)", "", "Touch: 5 to 7, 10, 11 and 12", ("keep as released", "gentle", "lively", "no preference", "play it first")) + "</section>")
    (OUT / file).write_text(f"""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><style>{CSS}</style><title>{title}</title><body data-set="{which}{' more' if file != 'index.html' else ''}"><h1>{title}</h1>
{words}{"".join(parts)}{end}<section><h2>Your answers</h2><p class=s>They stay on this computer. Copy them into the conversation, and only then open <a href="key.html">which was which</a>. Leaving some out is fine.</p><textarea id=all rows=14 readonly aria-label="your answers"></textarea><p><button id=copy>Copy</button></p></section>
<p class=s>Made on a computer by the instrument's own code, from {html.escape(which)} and {RELEASED}. Not a recording of an FM-1. Whoever made this can't hear it. In each question all three are brought to the same loudness, with one gain for the whole clip; "untouched" is as it came.</p>
<script>{JS}</script></html>""")


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    app = released()
    with cf.ThreadPoolExecutor(3) as ex:
        tools = dict(zip(KINDS, ex.map(lambda k: compile_(*KINDS[k], app=app, name="render-released") if k == "released" else compile_(*KINDS[k]), KINDS)))
    trials = SHORT + MORE
    dice, order = random.Random(31122026), []
    while len(order) < len(trials):                                          # (each of the six orders before any comes again: no letter is the released one more often)
        six = [list(x) for x in (("released", "gentle", "lively"), ("released", "lively", "gentle"), ("gentle", "released", "lively"), ("gentle", "lively", "released"), ("lively", "released", "gentle"), ("lively", "gentle", "released"))]
        dice.shuffle(six)
        order += six
    jobs = {f"{n + 1}-{s}": (kind, n) for n in range(len(trials)) for s, kind in zip("ABC", order[n])}
    with cf.ThreadPoolExecutor(6) as ex:
        clips = dict(zip(jobs, ex.map(lambda j: make((tools[j[1][0]], j[0], FIRST_SEED + j[1][1], trials[j[1][1]][4])), jobs.items())))
        for n in range(1, len(trials) + 1):
            three = [clips[f"{n}-{s}"] for s in "ABC"]
            if len({c["wav sha256"] for c in three}) == 1:
                sys.exit(f"question {n}: they are all the same, so there is nothing to choose")
            to = min([LOUD] + [CEILING - c["true peak dBFS"] + c["LUFS"] for c in three])         # as loud as each other, each with one gain for all of it, and none cut
            for s, c in zip("ABC", three):
                c["gain on the page dB"], c["is"] = round(to - c["LUFS"], 2), jobs[f"{n}-{s}"][0]
                c["seconds"] = int(re.search(r"secs=(\d+)", c["render"]).group(1))
        list(ex.map(pack, [(k, c["gain on the page dB"]) for k, c in clips.items()]))
    commit = built_from()
    which = commit[:12] + "+" * commit.endswith("+")
    (OUT / "key.json").write_text(json.dumps({"commit": commit, "released": RELEASED, "sample rate": 44100, "kinds": {k: dict(zip(("FEEL_MOVE", "FEEL_TOUCH"), v)) for k, v in KINDS.items()}, "clips": clips}, indent=1))
    page("index.html", "Movement and touch", 1, SHORT, clips, which, """<p>Twelve questions, 15 to 20 minutes, headphones if you have them. In each, A, B and C play the same notes with the same hands on the same knobs. One is Zoomies as released, the other two are experiments. Which is which changes every time.</p>
<p>Press A, then B, then C: each goes on from the same moment. Go with the first feeling. Where a knob keeps moving, hear one of them to the end first. In some, two of the three are the very same: "no preference" is a good answer.</p>""")
    page("more.html", "Movement and touch: more", len(SHORT) + 1, MORE, clips, which, "<p>Eight more, for whoever wants them. The same three, in other places and other hands. Nothing here is needed for a decision.</p>")
    rows = ""
    for n in range(1, len(trials) + 1):
        same = {}
        for s in "ABC":
            same.setdefault(clips[f"{n}-{s}"]["wav sha256"], []).append(s)
        twins = next((f"<br>{' and '.join(x)} are the same, to the last bit" for x in same.values() if len(x) > 1), "")
        rows += "".join(f'<tr><td>{n}</td><td>{s}</td><td><b>{c["is"]}</b>{twins if s == "A" else ""}</td><td>{c["LUFS"]:.1f} LUFS, peak {c["true peak dBFS"]:.1f} dBFS</td><td>{c["gain on the page dB"]:+.2f} dB</td><td><details><summary>made with</summary><code>app/build/feel/render-{"released" if c["is"] == "released" else "".join(map(str, KINDS[c["is"]]))} out=x.wav {html.escape(c["render"])}</code></details></td></tr>'
                        for s in "ABC" for c in [clips[f"{n}-{s}"]])
    (OUT / "key.html").write_text(f"""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><style>{CSS}body{{max-width:1100px}}</style><title>Which was which</title><h1>Which was which</h1>
<p><b>released</b>: {RELEASED}, from its own source. <b>gentle</b>: <code>FEEL_MOVE 1, FEEL_TOUCH 1</code>. <b>lively</b>: <code>FEEL_MOVE 2, FEEL_TOUCH 2</code>. Commit {html.escape(commit)}. 44100 Hz, 24 bits. <a href="index.html">Back</a></p>
<table><tr><th>Question<th><th>It is<th>As it came<th>Gain on the page<th></tr>{rows}</table></html>""")
    total = sum(clips[f"{n}-A"]["seconds"] for n in range(1, len(SHORT) + 1))
    print(f"{len(clips)} clips; to hear A, B and C of the first twelve is {total * 3 // 60} minutes. open {OUT / 'index.html'}")


if __name__ == "__main__":
    main()

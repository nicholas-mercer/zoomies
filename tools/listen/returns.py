#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A page for one pair of ears: do you know your own notes again when they come round? The instrument as it is ("mended"), and two ideas that are in no build:

  room   where a note of yours comes round, the tune leaves its own out, unless it is the same key
  lift   it comes round as loud as you threw it (112), then 98, 84 and 70, instead of 92, 84, 76 and 68

    python3 tools/listen/returns.py && open app/build/returns/listen/index.html

First 24 short clips: a phrase by itself, then the band. Did it come back, and when? In a quarter of them nothing was thrown. Then three times the same bit of playing, three
ways: which would you rather play? Which is which is in app/build/returns/key/, away from the page. Needs ffmpeg and python3; under a minute. The ideas are put into copies of app/
under app/build: nothing here changes the instrument. Seeds go up from 16001; the first is taken where every note of the phrase does come round and the tune has something to leave out."""
import base64
import csv
import hashlib
import html
import json
import random
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/returns"
sys.path[:0] = [str(ROOT / "tools")]
from measuring_build import commit as built_from  # noqa: E402

RATE, LOUD, CEILING = 44100, -18.0, -1.0
PLACE = {0: ("BIG ROOM", 124.0), 4: ("3 AM", 94.0), 8: ("UNDER THE SOFA", 0.0)}
PHRASE = {"two": ((0.02, 9), (0.27, 6)), "four": ((0.02, 4), (0.21, 8), (0.40, 6), (0.65, 10))}       # (in bars, a little after the step, as hands are) which white key, from 0
THROWN, KINDS = 8, ("mended", "room", "lift")
LIFT = ("60u + m->keep[k] * 8u, pan_of(k)", "(m->his >> k & 1u ? 60u + m->keep[k] * 8u : 56u + m->keep[k] * 14u), pan_of(k)")
ROOM = ("        if (music_awake(m, m->led ? WHO_G : WHO_PANCAKE))\n            tune(",
        """        uint32_t yk = m->step % MUS_STEPS;
        int yours = m->keep[yk] && m->keep[yk] <= MUS_KEEP && !(m->his >> yk & 1u) && fit(m->mood, m->chord, (int32_t)cell_val(m->cur[s]), cell_acc(m->cur[s])) != (int32_t)m->drop[yk];
        if (!yours && music_awake(m, m->led ? WHO_G : WHO_PANCAKE))
            tune(""")


def run(*a):
    return subprocess.run([str(x) for x in a], cwd=ROOT, capture_output=True, text=True, check=True)


def ffmpeg(*a):
    return run("ffmpeg", "-hide_banner", "-nostats", "-y", *a).stderr


def build(kind):
    app = OUT / "src" / kind
    app.mkdir(parents=True)
    for x in ("music", "save", "sound"):
        shutil.copytree(ROOT / "app" / x, app / x)
    for x in (ROOT / "app").glob("*.h"):
        shutil.copy(x, app)
    f = app / "music/music.c"
    s = f.read_text()
    for was, now in {"mended": (), "room": (ROOM,), "lift": (LIFT,)}[kind]:
        if s.count(was) != 1:
            sys.exit(f"{kind}: music.c has changed, and this idea no longer fits in: {was[:60]}")
        s = s.replace(was, now)
    f.write_text(s)
    run("cc", "-O2", "-std=gnu99", "-Wno-unused-function", "-DPLAT_HOST", "-DLAB", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", f"-I{app}", "-o", OUT / f"render-{kind}",
        "tools/listen/render.c", app / "sound/sound.c", app / "music/music.c", app / "save/creation.c", "-lm")


def words(vibe, seed, phrase, only):
    do = ",".join(f"{THROWN + at:g}:key:{key}" for at, key in PHRASE[phrase]) if phrase else ""
    return [f"vibe={vibe}", f"seed={seed}", "song=0", "bits=24", f"only={int(only)}", *([f"do={do}"] if do else [])]


def render(kind, args, bars, bpm, wav):
    log = wav.with_suffix(".csv")
    run(OUT / f"render-{kind}", f"out={wav}", f"log={log}", f"secs={int(bars * 240 / bpm) + 2}", *args)
    got = [r for r in csv.reader(log.read_text().splitlines()) if r and r[0].isdigit() and r[1] in ("lead", "spark", "bass", "chord")]
    log.unlink()
    return got


def bpm_of(vibe):
    wav = OUT / f"bpm{vibe}.wav"
    log = OUT / f"bpm{vibe}.csv"
    run(OUT / "render-mended", f"out={wav}", f"log={log}", f"vibe={vibe}", "secs=1")
    is_ = int(re.search(r"bpm10 (\d+)", log.read_text())[1]) / 10
    wav.unlink(), log.unlink()
    return is_


def choose(vibe, bpm, phrase, first):
    """the first seed where every note of it comes round, and the tune plays something else at one of those moments"""
    bar = 240 / bpm * RATE
    for seed in range(first, first + 60):
        wav = OUT / f"try-{vibe}-{phrase}.wav"
        bare = render("mended", words(vibe, seed, None, True), 12, bpm, wav)
        with_, room = (render(k, words(vibe, seed, phrase, True), 12, bpm, wav) for k in ("mended", "room"))
        wav.unlink()
        left = [tuple(r) for r in bare]
        mine = []
        for r in map(tuple, with_):
            left.remove(r) if r in left else mine.append(r)
        near = lambda rows: [r for r in rows if r[1] in ("lead", "bass") and THROWN + 1.95 <= int(r[0]) / bar < THROWN + 2.85]  # noqa: E731, B023
        press, back = ([r for r in mine if a <= int(r[0]) / bar < a + 0.9] for a in (THROWN, THROWN + 1.95))
        if [r[2] for r in press] == [r[2] for r in back] and len(back) == len(PHRASE[phrase]) and near(room) != near(with_):
            return seed, [(int(r[0]), int(r[2])) for r in press], [round(int(r[0]) / RATE, 3) for r in back]
    sys.exit(f"{vibe} {phrase}: no seed fits")


def cut(wav, at, long, to):
    """a piece of it, as it came, with a breath at the edges"""
    ffmpeg("-ss", f"{at:.4f}", "-t", f"{long:.4f}", "-i", wav, "-map_metadata", "-1", "-af", f"afade=in:d=0.03,afade=out:st={long - 0.25:.4f}:d=0.25", "-c:a", "flac", to)


def loud(f):
    said = ffmpeg("-i", f, "-af", "ebur128=peak=true", "-f", "null", "-")
    return float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])


def sound(f, gain):
    m4a = OUT / (f.stem + ".m4a")
    ffmpeg("-i", f, "-af", f"volume={gain}dB", "-c:a", "aac", "-b:a", "192k", m4a)
    data = base64.b64encode(m4a.read_bytes()).decode()
    m4a.unlink()
    return "data:audio/mp4;base64," + data


CSS = """:root{color-scheme:light dark;--ink:#26221e;--ground:#fbf8f2;--line:#d9d2c5;--soft:#6d665c;--hot:#b4481f}
@media(prefers-color-scheme:dark){:root{--ink:#efeae2;--ground:#1b1917;--line:#403a34;--soft:#a79e92;--hot:#ff9a6b}}
body{font:16px/1.55 system-ui,sans-serif;color:var(--ink);background:var(--ground);max-width:760px;margin:2rem auto;padding:0 16px}h1{line-height:1.2}
section{border-top:1px solid var(--line);padding:1.1rem 0}h2{font-size:1.05rem;margin:0}p{margin:.4rem 0}.s{color:var(--soft);font-size:.9rem}
.p{display:flex;gap:8px;align-items:center;margin:.6rem 0;flex-wrap:wrap}button{font:inherit;color:inherit;background:none;border:1px solid var(--line);border-radius:8px;padding:.45rem 1rem;min-height:44px;cursor:pointer}
button:disabled{opacity:.45;cursor:default}button.on{border-color:var(--hot);color:var(--hot);font-weight:600}button.tap{min-width:11rem;font-weight:600}
fieldset{border:0;padding:0;margin:.35rem 0;display:flex;flex-wrap:wrap;gap:.2rem 1rem}legend{float:left;width:100%;font-size:.95rem}label{padding:.3rem 0}
textarea{width:100%;box-sizing:border-box;font:13px/1.5 ui-monospace,monospace;color:inherit;background:none;border:1px solid var(--line);border-radius:8px}
table{border-collapse:collapse}td,th{text-align:left;padding:.4rem .8rem .4rem 0;vertical-align:top;border-top:1px solid var(--line)}code{font-size:12px;overflow-wrap:anywhere}"""
JS = """
const SET=%s, keep='zoomies-returns-'+SET, all=document.getElementById('all');
let got={}; try{got=JSON.parse(localStorage.getItem(keep))||{}}catch(e){}
const quiet=()=>document.querySelectorAll('audio').forEach(a=>{a.pause();a.currentTime=0});
document.querySelectorAll('audio').forEach(a=>{const b=a.previousElementSibling;a.onplay=()=>b.classList.add('on');a.onpause=()=>b.classList.remove('on')});
const save=()=>{try{localStorage.setItem(keep,JSON.stringify(got))}catch(e){}
  const lines=[...document.querySelectorAll('section[data-n]')].map(s=>{const g=got[s.dataset.n]||{};
    return s.dataset.n+'. '+(s.dataset.kind==='know'?(g.back||'-')+'; tapped at '+((g.taps||[]).join(' ')||'-')+'; played '+(g.plays||0)+'x':'rather '+(g.rather||'-')+'; '+(g.why||'-'))});
  all.value='Zoomies, my notes coming back. Set '+SET+'\\nheadphones or speakers: \\n'+lines.join('\\n')};
let live=null;
document.querySelectorAll('section[data-n]').forEach(s=>{
  const n=s.dataset.n, g=got[n]=got[n]||{}, au=[...s.querySelectorAll('audio')], tap=s.querySelector('.tap');
  au.forEach(a=>a.previousElementSibling.onclick=()=>{const was=!a.paused;quiet();if(was)return;
    if(a.dataset.band!==undefined){g.plays=(g.plays||0)+1;g.taps=[];live={a,g,tap};save()}else live=null;a.play()});
  if(tap){const band=s.querySelector('audio[data-band]');band.addEventListener('play',()=>tap.disabled=false);band.addEventListener('pause',()=>tap.disabled=true);
    tap.onpointerdown=e=>{e.preventDefault();hit()}; tap.onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();hit()}}}
  s.querySelectorAll('input[type=radio]').forEach(r=>{const k=r.dataset.k;r.checked=g[k]===r.value;r.onchange=()=>{g[k]=r.value;save()}});
  const w=s.querySelector('input[type=text]'); if(w){w.value=g.why||'';w.oninput=()=>{g.why=w.value;save()}}
});
function hit(){if(!live||live.a.paused)return;live.g.taps.push(live.a.currentTime.toFixed(2));live.tap.textContent='There it is ('+live.g.taps.length+')';save()}
addEventListener('keydown',e=>{if(e.code==='Space'&&live&&!live.a.paused&&e.target.type!=='text'){e.preventDefault();if(!e.repeat)hit()}});
addEventListener('keyup',e=>{if(e.code==='Space'&&live&&!live.a.paused&&e.target.type!=='text')e.preventDefault()});
save();
document.getElementById('copy').onclick=e=>{all.select();(navigator.clipboard?navigator.clipboard.writeText(all.value):Promise.reject()).catch(()=>document.execCommand('copy')).then(()=>e.target.textContent='Copied')};
"""


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    listen, key, whole = OUT / "listen", OUT / "key", OUT / "listen/untouched"
    whole.mkdir(parents=True), key.mkdir()
    rng = random.Random(16001)
    with ThreadPoolExecutor(6) as pool:
        list(pool.map(build, KINDS))
        bpm = dict(zip(PLACE, pool.map(bpm_of, PLACE)))
        items = [(v, p) for v in PLACE for p in PHRASE]
        firsts = [16001 + 100 * i for i in range(len(items))]
        found = list(pool.map(lambda x: choose(x[0][0], bpm[x[0][0]], x[0][1], x[1]), zip(items, firsts)))
        lead = [rng.choice((0.4, 0.55, 0.7, 0.85)) for _ in items]                       # how long before it, in bars: the same for all four of an item

        # the first part: each phrase alone, then the band with and without it
        trials = [(i, k) for i in range(len(items)) for k in (*KINDS, "nothing")]
        while True:
            rng.shuffle(trials)
            if all(a[0] != b[0] for a, b in zip(trials, trials[1:])):
                break
        clips = {}

        def one(job):
            n, (i, kind) = job
            (vibe, phrase), (seed, _, back) = items[i], found[i]
            bar, wav = 240 / bpm[vibe], OUT / f"r{n}.wav"
            args = words(vibe, seed, None if kind == "nothing" else phrase, True)
            render("mended" if kind == "nothing" else kind, args, 13, bpm[vibe], wav)
            start = (THROWN + 2 - lead[i]) * bar
            cut(wav, start, 2.2 * bar, whole / f"{n:02}.flac")
            sha = hashlib.sha256(wav.read_bytes()).hexdigest()
            wav.unlink()
            return n, {"is": kind, "place": PLACE[vibe][0], "phrase": phrase, "comes back at, s": [] if kind == "nothing" else [round(t - start, 2) for t in back],
                       "render": f"app/build/returns/render-{'mended' if kind == 'nothing' else kind} out=x.wav secs={int(13 * bar) + 2} " + " ".join(args),
                       "cut, s": [round(start, 4), round(2.2 * bar, 4)], "wav sha256": sha, "loud": loud(whole / f"{n:02}.flac")}
        clips.update(pool.map(one, enumerate(trials, 1)))

        def cue(i):
            (vibe, phrase), (_, press, _) = items[i], found[i]
            t0, f = press[0][0], whole / f"cue-{i + 1}.flac"
            say = ",".join(f"{0.3 + (t - t0) / RATE:.3f}:lead:{note}:{112 / 127:.3f}:{75 / bpm[vibe] / 4:.3f}" for t, note in press)
            wav = OUT / f"cue{i}.wav"
            run(OUT / "render-mended", f"out={wav}", f"vibe={vibe}", "secs=5", "bits=24", f"say={say}")
            cut(wav, 0, 4.2, f)
            wav.unlink()
            return {"say": say, "loud": loud(f)}
        cues = list(pool.map(cue, range(len(items))))

        # the second: a bit of playing, all of it as the instrument does it, three ways
        liked = [i for i, (_, p) in enumerate(items) if p == "four"]
        rather = []
        for i in liked:
            order = list(KINDS)
            rng.shuffle(order)
            rather += [(i, k, "ABC"[j]) for j, k in enumerate(order)]

        def two(job):
            i, kind, side = job
            (vibe, phrase), (seed, _, _) = items[i], found[i]
            bar, wav, name = 240 / bpm[vibe], OUT / f"p{i}{side}.wav", f"{25 + liked.index(i)}{side}"
            args = words(vibe, seed, phrase, False)
            render(kind, args, 15, bpm[vibe], wav)
            cut(wav, (THROWN - 1) * bar, 6.2 * bar, whole / f"{name}.flac")
            sha = hashlib.sha256(wav.read_bytes()).hexdigest()
            wav.unlink()
            return name, {"is": kind, "place": PLACE[vibe][0], "phrase": phrase, "render": f"app/build/returns/render-{kind} out=x.wav secs={int(15 * bar) + 2} " + " ".join(args),
                          "cut, s": [round((THROWN - 1) * bar, 4), round(6.2 * bar, 4)], "wav sha256": sha, "loud": loud(whole / f"{name}.flac")}
        clips.update(pool.map(two, rather))

        # one gain for the whole of a clip, and the same for all of those that are held against each other: what is louder in one of them stays louder
        groups = [[n for n, (j, _) in enumerate(trials, 1) if j == i] for i in range(len(items))] + [[f"{25 + a}{s}" for s in "ABC"] for a in range(len(liked))]
        for g in groups:
            by = "mended"
            level = next(clips[n]["loud"][0] for n in g if clips[n]["is"] == by)
            gain = round(min(LOUD - level, CEILING - max(clips[n]["loud"][1] for n in g)), 2)
            for n in g:
                clips[n]["gain on the page, dB"] = gain
        for c in cues:
            c["gain on the page, dB"] = round(min(LOUD - 2 - c["loud"][0], CEILING - c["loud"][1]), 2)
        data = dict(pool.map(lambda n: (n, sound(whole / (f"{n:02}.flac" if isinstance(n, int) else f"{n}.flac"), clips[n]["gain on the page, dB"])), clips))
        cue_data = list(pool.map(lambda i: sound(whole / f"cue-{i + 1}.flac", cues[i]["gain on the page, dB"]), range(len(items))))

    for i in range(len(liked)):
        if len({clips[f"{25 + i}{s}"]["wav sha256"] for s in "ABC"}) != 3:
            sys.exit(f"{25 + i}: two of the three are the same")
    commit = built_from()
    dirty = bool(run("git", "status", "--porcelain", "app", "tools/listen").stdout.strip())
    which = commit.rstrip("+")[:12] + ("+" if dirty else "")
    page = "".join(
        f'<section data-n="{n}" data-kind=know><h2>{n}.</h2><div class=p><button>The phrase</button><audio preload=auto src="{cue_data[i]}"></audio><button>The band</button><audio data-band preload=auto src="{data[n]}"></audio>'
        f'<button class=tap disabled>There it is</button></div><fieldset><legend>Did it come back?</legend>' + "".join(f'<label><input type=radio name="b{n}" data-k=back value="{o}"> {o}</label>' for o in ("yes", "no")) + "</fieldset></section>"
        for n, (i, _) in enumerate(trials, 1))
    more = "".join(
        f'<section data-n="{25 + a}" data-kind=rather><h2>{25 + a}. {PLACE[items[i][0]][0]}</h2><div class=p>' + "".join(f'<button>{s}</button><audio preload=auto src="{data[f"{25 + a}{s}"]}"></audio>' for s in "ABC") + "</div><fieldset><legend>Which would you rather play?</legend>"
        + "".join(f'<label><input type=radio name="r{a}" data-k=rather value="{o}"> {o}</label>' for o in ("A", "B", "C", "no difference")) + f'</fieldset><p><label>Why, if you know: <input type=text size=40 aria-label="{25 + a}, why"></label></p></section>'
        for a, i in enumerate(liked))
    head = f'<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><style>{CSS}</style>'
    (listen / "index.html").write_text(f"""{head}<title>Is that mine?</title><h1>Is that mine?</h1>
<p>About ten minutes. Headphones if you have them, and say which. There's no picture on purpose.</p><h2>Part one: do you know it again?</h2>
<p>Press <b>The phrase</b>: that's what you threw. Then <b>The band</b>. If you hear your phrase come by, press <b>There it is</b> or the space bar as it does. Then say whether it came back. In some it doesn't. Once through is best. Playing the band again starts the taps again, and is counted.</p>
{page}<h2 style="margin-top:2rem">Part two: which would you rather play?</h2><p>The same playing, three ways: four notes thrown in the second bar, and what comes of them. This isn't about knowing them again. Only about the music.</p>{more}
<section><h2>Your answers</h2><p class=s>They stay on this computer. Copy them into the conversation before you look at which was which.</p><textarea id=all rows=30 readonly aria-label="your answers"></textarea><p><button id=copy>Copy</button></p></section>
<p class=s>Made on a computer by the instrument's own code, from {html.escape(which)}. Not a recording of an FM-1, and whoever made this can't hear it. In part one the bounces after a throw and Pancake's answer are left out, so that what comes back is only yours. All the clips that are compared have the same gain, from beginning to end. <a href="untouched/">Untouched, as they came</a>.</p>
<script>{JS % json.dumps(which)}</script></html>""")
    told = {"commit": commit, "with changes not committed": dirty, "what they are": {"mended": "the instrument, with the first time round heard", "room": ROOM[1], "lift": LIFT[1], "nothing": "mended, and nothing thrown"},
            "seeds": {f"{PLACE[v][0]}, {p}": {"seed": f[0], "passed over": f[0] - a} for (v, p), f, a in zip(items, found, firsts)}, "sources sha256": {k: hashlib.sha256((OUT / "src" / k / "music/music.c").read_bytes()).hexdigest() for k in KINDS},
            "page sha256": hashlib.sha256((listen / "index.html").read_bytes()).hexdigest(), "cues": cues, "clips": clips}
    (key / "key.json").write_text(json.dumps(told, indent=1))
    rows = "".join(f'<tr><td>{n}<td><b>{c["is"]}</b><td>{c["place"]}, {c["phrase"]}<td>{" ".join(map(str, c.get("comes back at, s", []))) or "-"}<td>{c["gain on the page, dB"]:+.2f} dB<td><code>{html.escape(c["render"])}</code></tr>' for n, c in clips.items())
    (key / "key.html").write_text(f"{head}<title>Which was which</title><style>body{{max-width:1200px}}</style><h1>Which was which</h1><p>A tap counts if it falls from the first of those moments to a second after the last. More in key.json.</p><table><tr><th>Clip<th>It is<th>Where, notes<th>Comes back at, s<th>Gain<th>Made with</tr>{rows}</table></html>")
    shutil.rmtree(OUT / "src")
    print(f"{len(clips)} clips and {len(cues)} phrases, from {which}. open {listen / 'index.html'}")


if __name__ == "__main__":
    main()

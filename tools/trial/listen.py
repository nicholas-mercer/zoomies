#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One page to choose by ear, without being told which is which: the three candidate worlds against the instrument as it is, and CHOP and SNAG against what is on those
keys now (docs/character-and-performance/README.md).

    python3 tools/trial/listen.py && open app/build/trial/listen/index.html

Fourteen pairs, about twenty minutes. In each, the two have the same notes, the same seed and the same hands at the same moments; only what is being asked about differs.
key.html says which was which, how each clip was made, and what was done to its loudness: open it afterwards. Needs ffmpeg and python3; about a minute. Zoomies' own
music only, made here. Seeds are 16001 and on, in order: nobody chose them by ear or by number."""
import base64
import concurrent.futures as cf
import hashlib
import html
import json
import random
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import OUT as BUILD, PARTS, PLACE, ROOT, compile_, phrase  # noqa: E402
sys.path.insert(0, str(ROOT / "tools"))
from measuring_build import commit as built_from  # noqa: E402

OUT = BUILD / "listen"
LOUD, CEILING = -18.0, -1.0
BPM = {0: 124.0, 2: 104.0, 4: 94.0, 7: 138.0, 8: 92.0}
BLOOM, PUMP = 2, 3                       # (sound.h LEAN_*: in a trial, in time, these keys are CHOP and SNAG)
DEEP = {1: 44, 2: 63, 3: 81, 4: 100}     # the four keys of a group, as app.c's lean() has them

# What each candidate is after, in the words the question uses (docs/character-and-performance/WORLDS.md)
AFTER = {0: "a small cat in a very big room: wide, far walls, one clear voice in the middle", 4: "3 in the morning: close, quiet, a little unreal, nobody else awake",
         8: "under the sofa: low, close, dusty, a hiding place and not a scary one"}
WORLD = [(0, 1), (4, 2), (8, 4)]         # the place, and its bit of TRIAL_WORLDS
ASK_WORLD = [("Feeling", "Which one is more like {after}?", ("A", "B", "both", "neither")),
             ("Clear", "In which can you tell the four pets apart more easily?", ("A", "B", "no difference")),
             ("Ten minutes", "Which would you rather still be hearing after ten minutes?", ("A", "B", "no difference")),
             ("Rather", "Which would you rather have?", ("A", "B", "no difference"))]
ASK_PUNCH = [("Useful", "Which one would you reach for while playing?", ("A", "B", "both", "neither")),
             ("In time", "Which one sounds as if it was meant, in time with the tune?", ("A", "B", "both", "neither")),
             ("Back", "When the hand lets go, does the band come back cleanly?", ("in both", "only in A", "only in B", "in neither")),
             ("Tiring", "Is either one tiring, or too much?", ("A", "B", "both", "neither"))]
# title, place, [(bar down, bar up, which keys' gesture, key 1..4)], bars, anything else
PUNCH = [("Cut to pieces, or echoes: a steady beat, key 2", 0, [(8, 10, BLOOM, 2), (12, 13, BLOOM, 2)], 15, ""),
         ("The same keys in a busy place, key 4", 2, [(8, 9, BLOOM, 4), (10.5, 11, BLOOM, 4), (12, 13, BLOOM, 3)], 15, "zoom=95"),
         ("The other four keys: long notes, key 1", 4, [(8, 10, PUMP, 1), (12, 13, PUMP, 2)], 15, ""),
         ("The other four keys in a fast place, keys 3 and 4", 7, [(8, 9, PUMP, 3), (10, 10.5, PUMP, 4), (12, 12.5, PUMP, 4), (13, 14, PUMP, 2)], 16, ""),
         ("Played for a while, all eight keys", 0, [(8, 9, BLOOM, 2), (10, 11, PUMP, 1), (12, 12.5, PUMP, 3), (12.5, 13, PUMP, 4), (14, 15, BLOOM, 4), (16, 17, PUMP, 2), (17, 18, BLOOM, 3)], 20, "")]


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def trials():
    """-> [(title, a sentence under it, questions, what both are told, what only the candidate is, what only the other is, which build the candidate is)]"""
    out, seed = [], 16001
    for v, bit in WORLD:
        ask = [(k, q.format(after=AFTER[v]), o) for k, q, o in ASK_WORLD]
        out.append((f"{PLACE[v]}: one phrase, all four pets", "The same sixteen beats in every place, with its own echo and room.", ask, [f"vibe={v}", "secs=14", f"say={phrase()}"], (bit, 0), [], []))
        out.append((f"{PLACE[v]}: the pets one at a time, dry", "Pancake, Zed, Mr. Pickles, then G, each alone with no echo and no room.", ask[1:], [f"vibe={v}", "PARTS"], (bit, 0), [], []))
        bar = 240 / BPM[v]
        out.append((f"{PLACE[v]}: its own music", f"Seed {seed}, from the ninth bar; a key thrown at bar 12 and the tune caught at bar 14.", ask,
                    [f"vibe={v}", f"seed={seed}", "song=0", f"from={int(8 * bar)}", f"secs={int(10 * bar) + 1}", "do=12:key:5,14:catch:1"], (bit, 0), [], []))
        seed += 1
    for title, v, hands, bars, more in PUNCH:
        bar = 240 / BPM[v]
        first = int((hands[0][0] - 2) * bar)
        do = ",".join(f"{at:g}:{what}" for at, what in sorted([x for d, u, w, k in hands for x in ((d, f"lean:{w}:{DEEP[k]}"), (u, f"lean:{w}:0"))], key=lambda x: x[0]))
        when = [f"{int(t // 60)}:{t % 60:04.1f}" for d, u, _, _ in hands for t in (d * bar - first, u * bar - first)]
        held = ", ".join(f"{when[i]} to {when[i + 1]}" for i in range(0, len(when), 2))
        out.append((title, f"{PLACE[v]}, seed {seed}. A key is held: {held}.", ASK_PUNCH, [f"vibe={v}", f"seed={seed}", "song=0", f"from={first}", f"secs={int(bars * bar - first) + 1}", f"do={do}", *more.split()],
                    (0, 1), ["timed=15"], ["timed=3"]))
        seed += 1
    return out


def make(job):
    n, side, cand = job
    _, _, _, args, build, yes, no = TRIALS[n]
    tool = compile_(*(build if cand else (0, 0)))
    wav = OUT / f"{n + 1}-{side}.wav"
    args = [*args, *(yes if cand else no)]
    if "PARTS" in args:                                                       # each alone and dry, one after another
        rest = [a for a in args if a != "PARTS"]
        bits = []
        for p in ("lead", "spark", "chord", "bass"):
            bits.append(OUT / f"{n + 1}-{side}-{p}.wav")
            subprocess.run([tool, f"out={bits[-1]}", "bits=24", *rest, "secs=11", "dry=1", f"say={phrase((p,))}"], check=True, capture_output=True)
        ffmpeg(*[x for b in bits for x in ("-i", b)], "-filter_complex", f"concat=n={len(bits)}:v=0:a=1", "-c:a", "pcm_s24le", wav)
        for b in bits:
            b.unlink()
        args = [*rest, "secs=11", "dry=1", "say=(each of lead, spark, chord, bass alone: tools/trial/common.py phrase)"]
    else:
        subprocess.run([tool, f"out={wav}", "bits=24", *args], check=True, capture_output=True)
    said = ffmpeg("-i", wav, "-af", "ebur128=peak=true", "-f", "null", "-")
    return job, {"candidate": cand, "build": "TRIAL_WORLDS=%d TRIAL_PUNCH=%d" % (build if cand else (0, 0)), "render": " ".join(a if len(a) < 200 else a[:60] + "...(tools/trial/common.py phrase)" for a in args),
                 "LUFS": float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), "true peak dBFS": float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1]), "wav sha256": hashlib.sha256(wav.read_bytes()).hexdigest()}


def pack(job):
    name, gain = job
    wav = OUT / f"{name}.wav"
    ffmpeg("-i", wav, "-map_metadata", "-1", "-c:a", "flac", OUT / f"{name}-untouched.flac")
    ffmpeg("-i", wav, "-map_metadata", "-1", "-af", f"volume={gain}dB", "-c:a", "aac", "-b:a", "192k", OUT / f"{name}.m4a")
    wav.unlink()


def sound(n, side):
    """in the page itself: from A to B at the same moment needs a sound that can be begun anywhere, and not every server lets it. And it is one file to hand on"""
    f = OUT / f"{n}-{side}.m4a"
    data = base64.b64encode(f.read_bytes()).decode()
    f.unlink()
    return "data:audio/mp4;base64," + data


CSS = """:root{color-scheme:light dark;--ink:#26221e;--ground:#fbf8f2;--line:#d9d2c5;--soft:#6d665c;--hot:#b4481f}
@media(prefers-color-scheme:dark){:root{--ink:#efeae2;--ground:#1b1917;--line:#403a34;--soft:#a79e92;--hot:#ff9a6b}}
body{font:16px/1.55 system-ui,sans-serif;color:var(--ink);background:var(--ground);max-width:760px;margin:2rem auto;padding:0 16px}h1{line-height:1.2}a{color:inherit}
section{border-top:1px solid var(--line);padding:1.1rem 0}h2{font-size:1.05rem;margin:0}h2.part{font-size:1.3rem;margin:2rem 0 .3rem}p{margin:.4rem 0}.s{color:var(--soft);font-size:.9rem}
.p{display:flex;gap:8px;align-items:center;margin:.6rem 0;flex-wrap:wrap}button{font:inherit;color:inherit;background:none;border:1px solid var(--line);border-radius:8px;padding:.45rem 1rem;min-height:44px;cursor:pointer}
button[aria-pressed=true]{border-color:var(--hot);color:var(--hot);font-weight:600}input[type=range]{flex:1;min-width:140px;accent-color:var(--hot)}
fieldset{border:0;padding:0;margin:.35rem 0;display:flex;flex-wrap:wrap;gap:.2rem 1rem}legend{float:left;width:100%;font-size:.95rem}label{padding:.3rem 0}textarea{width:100%;box-sizing:border-box;font:13px/1.5 ui-monospace,monospace;color:inherit;background:none;border:1px solid var(--line);border-radius:8px}
code{font-size:12px;overflow-wrap:anywhere}td,th{text-align:left;padding:.4rem .8rem .4rem 0;vertical-align:top;border-top:1px solid var(--line)}"""
JS = """
const keep='zoomies-trial-%s';
let got={}; try{got=JSON.parse(localStorage.getItem(keep))||{}}catch(e){}
const clock=t=>Math.floor(t/60)+':'+String(Math.floor(t%%60)).padStart(2,'0');
document.querySelectorAll('section[data-n]').forEach(s=>{
  const n=s.dataset.n, a={A:s.querySelector('audio.A'),B:s.querySelector('audio.B')}, b={A:s.querySelector('button.A'),B:s.querySelector('button.B')}, at=s.querySelector('input[type=range]'), out=s.querySelector('output');
  let now=null;
  const stop=()=>{for(const k in a){a[k].pause();b[k].setAttribute('aria-pressed','false')}};
  for(const k in a) b[k].onclick=()=>{ // the other one, from the same moment
    const was=now&&!a[now].paused, t=now?a[now].currentTime:0, same=now===k;
    document.querySelectorAll('audio').forEach(x=>x.pause()); document.querySelectorAll('button[aria-pressed]').forEach(x=>x.setAttribute('aria-pressed','false'));
    if(same&&was) return;
    a[k].currentTime=t>=(a[k].duration||1e9)-.05?0:t; now=k; a[k].play(); b[k].setAttribute('aria-pressed','true')};
  for(const k in a){a[k].ontimeupdate=()=>{if(now===k){at.max=a[k].duration||at.max;at.value=a[k].currentTime;out.value=clock(a[k].currentTime)}}; a[k].onended=()=>{stop();a[k].currentTime=0}}
  at.oninput=()=>{now=now||'A';a[now].currentTime=+at.value;out.value=clock(+at.value)};
  s.querySelectorAll('input[type=radio]').forEach(r=>{const q=r.closest('fieldset').dataset.q; r.checked=(got[n]||{})[q]===r.value; r.onchange=()=>{(got[n]=got[n]||{})[q]=r.value; save()}});
});
function save(){ try{localStorage.setItem(keep,JSON.stringify(got))}catch(e){}
  document.getElementById('all').value='Zoomies, worlds and gestures. Set %s\\n'+Object.keys(got).sort((x,y)=>x-y).map(n=>n+'. '+Object.entries(got[n]).map(([q,v])=>q+': '+v).join('; ')).join('\\n')}
save();
document.getElementById('copy').onclick=e=>{const t=document.getElementById('all'); t.select(); (navigator.clipboard?navigator.clipboard.writeText(t.value):Promise.reject()).catch(()=>document.execCommand('copy')).then(()=>e.target.textContent='Copied')};
"""
TRIALS = trials()


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    for build in {(0, 0)} | {t[4] for t in TRIALS}:
        compile_(*build)
    sides = [True] * (len(TRIALS) // 2) + [False] * (len(TRIALS) - len(TRIALS) // 2)
    random.Random(31122026).shuffle(sides)                                   # (A is the candidate in half of them. The answers are in key.html)
    jobs = [(n, side, a_cand == (side == "a")) for n, a_cand in enumerate(sides) for side in "ab"]
    with cf.ThreadPoolExecutor(6) as ex:
        clips = {f"{n + 1}-{side}": c for (n, side, _), c in ex.map(make, jobs)}
        for n in range(1, len(TRIALS) + 1):
            two = [clips[f"{n}-a"], clips[f"{n}-b"]]
            if two[0]["wav sha256"] == two[1]["wav sha256"]:
                sys.exit(f"pair {n}: they are the same, so there is nothing to choose")
            to = min([LOUD] + [CEILING - c["true peak dBFS"] + c["LUFS"] for c in two])          # as loud as each other, each with one gain for all of it, and neither cut
            for c in two:
                c["gain on the page dB"] = round(to - c["LUFS"], 2)
        list(ex.map(pack, [(k, c["gain on the page dB"]) for k, c in clips.items()]))
    commit = built_from()
    dirty = bool(subprocess.run(["git", "status", "--porcelain", "app", "tools/trial", "tools/listen"], cwd=ROOT, capture_output=True, text=True).stdout.strip())
    which = commit.rstrip("+")[:12] + ("+" if dirty else "")
    (OUT / "key.json").write_text(json.dumps({"commit": commit, "with changes not committed": dirty, "clips": clips}, indent=1))
    pairs = []
    for n, (title, under, ask, *_rest) in enumerate(TRIALS):
        if n in (0, 3 * len(WORLD)):
            pairs.append('<h2 class=part>Part one: three places</h2><p>In each pair one is the place as it is today, and the other a candidate for it. The notes are the same to the last one.</p>' if not n else
                         '<h2 class=part>Part two: a hand on PAWS ON, in time</h2><p>In each pair a hand holds the same keys at the same moments. One is what those keys do today (BLOOM on keys 9 to 12, PUMP on 13 to 16). '
                         'The other is a candidate: the tune cut to pieces in time, or the last beat caught and going round.</p>')
        radios = "".join(f'<fieldset data-q="{k}"><legend>{html.escape(q[0].upper() + q[1:])}</legend>' + "".join(f'<label><input type=radio name="{n + 1}-{i}" value="{o}"> {o}</label>' for o in opts) + "</fieldset>" for i, (k, q, opts) in enumerate(ask))
        pairs.append(f'<section data-n="{n + 1}"><h2>{n + 1}. {html.escape(title)}</h2><p class=s>{html.escape(under)}</p><div class=p><button class=A aria-pressed=false>A</button><button class=B aria-pressed=false>B</button>'
                     f'<input type=range min=0 max=60 step=0.01 value=0 aria-label="where in the clip, pair {n + 1}"><output class=s>0:00</output></div><audio class=A preload=auto src="{sound(n + 1, "a")}"></audio><audio class=B preload=auto src="{sound(n + 1, "b")}"></audio>'
                     f'{radios}<p class=s>Untouched: <a href="{n + 1}-a-untouched.flac">A</a>, <a href="{n + 1}-b-untouched.flac">B</a></p></section>')
    head = f'<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><style>{CSS}</style>'
    (OUT / "index.html").write_text(f"""{head}<title>Zoomies: three places and two gestures, by ear</title><h1>Three places and two gestures, by ear</h1>
<p>Fourteen pairs, about twenty minutes, headphones if you have them, and once more on a phone or laptop speaker if you can: some of this is about what survives one small speaker. Which of A and B is the candidate changes from pair to pair.</p>
<p>Press A, then B: it goes on from the same moment. Go with the first feeling. "No difference" is an answer, and so is "neither". If you run out of time, pairs 1, 3, 4, 6, 7, 9, 10 and 12 are the ten-minute version.</p>
{"".join(pairs)}<section><h2>Your answers</h2><p class=s>They stay on this computer. Copy them into the conversation, and only then open <a href="key.html">which was which</a>.</p><textarea id=all rows=16 readonly aria-label="your answers"></textarea><p><button id=copy>Copy</button></p></section>
<p class=s>Made on a computer by the instrument's own code, from {html.escape(which)}. Not a recording of an FM-1. Whoever made this can't hear it: the candidates were chosen by measurement and by what each place is meant to be, and nothing here is decided until somebody listens. In each pair both are brought to the same loudness, with one gain for the whole clip; "untouched" is as it came.</p>
<script>{JS % (which, which)}</script></html>""")
    rows = "".join(f'<tr><td>{n}</td><td>{s.upper()}</td><td><b>{"candidate" if c["candidate"] else "as it is today"}</b></td><td>{c["LUFS"]:.1f} LUFS, peak {c["true peak dBFS"]:.1f} dBFS</td><td>{c["gain on the page dB"]:+.2f} dB</td>'
                   f'<td><code>{html.escape(c["build"])}: render out=x.wav bits=24 {html.escape(c["render"])}</code></td></tr>' for n in range(1, len(TRIALS) + 1) for s in "ab" for c in [clips[f"{n}-{s}"]])
    (OUT / "key.html").write_text(f"""{head}<title>Which was which</title><style>body{{max-width:1100px}}</style><h1>Which was which</h1>
<p>Pairs 1 to 9: a place as it is today, or its candidate sound (app/trial/worlds.h). Pairs 10 and 11: BLOOM, or CHOP. Pairs 12 and 13: PUMP, or SNAG. Pair 14: both.</p>
<p>What the candidates change, field by field: <code>python3 tools/trial/worlds.py</code>. Every clip can be made again: <code>python3 tools/trial/listen.py</code> builds the renderers into app/build/trial/ as render-wWpP (W: which candidate places, P: the gestures), and each row above has what its renderer was asked.</p>
<table><tr><th>Pair<th><th>It is<th>As it came<th>Gain on the page<th>Made with</tr>{rows}</table><p class=s>Commit {html.escape(commit)}.</p></html>""")
    print(f"{len(clips)} clips. open {OUT / 'index.html'}")


if __name__ == "__main__":
    main()

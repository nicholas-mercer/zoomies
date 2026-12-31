#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A page to choose by ear, without being told which is which: PAWS ON as it is, or in time with the music (docs/paws-in-time/README.md).

    python3 tools/timed/listen.py && open app/build/timed/listen/index.html

Ten pairs. In each, the two have the same tune, the same sound and the same hands at the same moments, and only the gesture differs. key.html says which was which, how each was
made, and what was done to its loudness: open it afterwards. Needs ffmpeg and python3; half a minute. Zoomies' own music only, made here."""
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

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/timed/listen"
sys.path[:0] = [str(ROOT / "tools/timed"), str(ROOT / "tests")]
import build  # noqa: E402
import timed_test  # noqa: E402

LOUD, CEILING = -18.0, -1.0
WOBBLE, SHINE, BLOOM = 0, 1, 2
NAME = {0: "BIG ROOM", 1: "BLACK FUR", 2: "RUST CLAWS", 4: "3 AM", 6: "RAINY WINDOW", 7: "LASER POINTER"}
BPM = {0: 124.0, 1: 78.0, 2: 104.0, 4: 94.0, 6: 70.0, 7: 138.0}

# what, where, [(bar down, bar up, now, instead)], bars in all, anything else. Bars count from 0. Seeds are 15001 and on, in order: nobody chose them by ear or by number
ONE, TWO = [WOBBLE], [SHINE]
TRIALS = [
    ("A steady beat. The hand goes down on a beat", 0, [(8, 12, ONE, ONE)], 14, ""),
    ("A busy place. The hand goes down between two beats", 2, [(8.36, 12.36, ONE, ONE)], 14, "zoom=95"),
    ("A quiet place with long notes. Down just after a beat", 6, [(8.06, 11, ONE, ONE)], 13, ""),
    ("The tempo drops while the hand is down", 7, [(8, 13, ONE, ONE)], 15, "TEMPO"),
    ("A steady beat. The hand goes down at the start of a bar", 0, [(8, 11, TWO, TWO)], 13, ""),
    ("A busy place. The hand goes down between two beats", 2, [(8.4, 11, TWO, TWO)], 13, "zoom=95"),
    ("A sparse place. The hand goes down late in a bar", 1, [(8.6, 11, TWO, TWO)], 13, ""),
    ("Long notes. One of the two has two gestures held at once", 4, [(8, 11, [SHINE, BLOOM], TWO)], 13, ""),
    ("Let go early, twice, before the next bar comes", 0, [(8.25, 8.8, TWO, TWO), (10.1, 10.6, TWO, TWO)], 13, ""),
    ("Played for a while", 4, [(8, 10, TWO, TWO), (11, 13, ONE, ONE), (14.5, 16, TWO, TWO), (16, 18.02, ONE, ONE), (19.25, 19.7, TWO, TWO), (20, 23, [WOBBLE, SHINE], [WOBBLE, SHINE])], 25, ""),
]


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def words(n, timed):
    """what render is told: the same hands for both, on the free gestures or on the timed ones"""
    _, vibe, hands, bars, more = TRIALS[n]
    bar = 240 / BPM[vibe]
    first = int((hands[0][0] - 2) * bar)                                     # (render wants whole seconds)
    do = []
    for down, up, free, instead in hands:
        for what in (instead if timed else free):
            do += [(down, f"lean:{what}:100"), (up, f"lean:{what}:0")]
    secs = bars * bar - first
    if more == "TEMPO":
        do += [(9.5 + i / 8, f"tempo:{t}") for i, t in enumerate((1330, 1280, 1230, 1180, 1130, 1080, 1040))]
        secs, more = secs * 1.22, ""
    do = ",".join(f"{at:g}:{what}" for at, what in sorted(do, key=lambda x: x[0]))
    return [f"vibe={vibe}", f"seed={15001 + n}", "song=0", f"from={first}", f"secs={int(secs) + 1}", f"timed={3 if timed else 0}", f"do={do}", *more.split()], first, bar


def make(job):
    n, side, timed = job
    args, _, _ = words(n, timed)
    wav = OUT / f"{n + 1}-{side}.wav"
    subprocess.run([ROOT / "app/build/timed/render", f"out={wav}", *args], check=True, capture_output=True)
    said = ffmpeg("-i", wav, "-af", "ebur128=peak=true", "-f", "null", "-")
    return job, {"in time": timed, "render": " ".join(args), "LUFS": float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), "true peak dBFS": float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1]),
                 "wav sha256": hashlib.sha256(wav.read_bytes()).hexdigest()}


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


def picture():
    """where each one puts the filter, and the swell its echo: numbers from the sound's own inside, not from the clips"""
    def trace(keys, mask, beat):
        said = subprocess.run([ROOT / "app/build/timed/test", "trace", "0", str(keys), str(mask), str(beat)], capture_output=True, text=True, check=True).stdout
        return [tuple(map(float, x.split())) for x in said.splitlines()]
    W, H, L = 860, 150, 96
    x = lambda beat: L + (beat + 1) / 13 * (W - L - 12)  # noqa: E731
    out = []
    rows = [("WOBBLE", 1, 0, 1), ("PULSE", 1, 1, 1), ("SHINE", 2, 0, 2), ("SWELL", 2, 2, 2)]
    for r, (name, keys, mask, _) in enumerate(rows):
        t, top = trace(keys, mask, 0.6), r * H + 34
        y = lambda v: top + 100 - (v + 1.8) / 4.2 * 92  # noqa: E731, B023
        for b in range(-1, 13):
            out.append(f'<line x1="{x(b):.1f}" y1="{top}" x2="{x(b):.1f}" y2="{top + 104}" stroke="{"#8a8378" if b % 4 == 0 else "#ddd6ca"}" stroke-width="{1.6 if b % 4 == 0 else 1}"/>')
        out.append(f'<rect x="{x(.6):.1f}" y="{top + 106}" width="{x(8.6) - x(.6):.1f}" height="5" fill="#b9b1a3"/>')
        if keys == 2:
            out.append(f'<polyline fill="none" stroke="#2f7f86" stroke-width="2" stroke-dasharray="5 3" points="{" ".join(f"{x(b):.1f},{top + 100 - e * 92:.1f}" for b, _, e in t[::2])}"/>')
        out.append(f'<polyline fill="none" stroke="#c2562c" stroke-width="2.2" points="{" ".join(f"{x(b):.1f},{y(c):.1f}" for b, c, _ in t[::2])}"/>')
        out.append(f'<text x="8" y="{top + 48}" font-weight="600">{name}</text><text x="8" y="{top + 66}" font-size="11">{"as it is" if not mask else "in time"}</text>')
    h = 4 * H + 34
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {h}" font-family="system-ui,sans-serif" font-size="14" fill="#2b2723"><rect width="{W}" height="{h}" fill="#fffdf8"/>'
            f'<text x="8" y="20" font-size="12.5">BIG ROOM, the key held where the bar under each row is. Solid: how far the filter is open. Dashed: how much echo. Lines: beats; dark ones: bars</text>{"".join(out)}</svg>\n')


CSS = """:root{color-scheme:light dark;--ink:#26221e;--ground:#fbf8f2;--line:#d9d2c5;--soft:#6d665c;--hot:#b4481f}
@media(prefers-color-scheme:dark){:root{--ink:#efeae2;--ground:#1b1917;--line:#403a34;--soft:#a79e92;--hot:#ff9a6b}}
body{font:16px/1.55 system-ui,sans-serif;color:var(--ink);background:var(--ground);max-width:760px;margin:2rem auto;padding:0 16px}h1{line-height:1.2}a{color:inherit}
section{border-top:1px solid var(--line);padding:1.1rem 0}h2{font-size:1.05rem;margin:0}p{margin:.4rem 0}.s{color:var(--soft);font-size:.9rem}
.p{display:flex;gap:8px;align-items:center;margin:.6rem 0;flex-wrap:wrap}button{font:inherit;color:inherit;background:none;border:1px solid var(--line);border-radius:8px;padding:.45rem 1rem;min-height:44px;cursor:pointer}
button[aria-pressed=true]{border-color:var(--hot);color:var(--hot);font-weight:600}input[type=range]{flex:1;min-width:140px;accent-color:var(--hot)}
fieldset{border:0;padding:0;margin:.35rem 0;display:flex;flex-wrap:wrap;gap:.2rem 1rem}legend{float:left;width:100%;font-size:.95rem}label{padding:.3rem 0}textarea{width:100%;box-sizing:border-box;font:13px/1.5 ui-monospace,monospace;color:inherit;background:none;border:1px solid var(--line);border-radius:8px}
code{font-size:12px;overflow-wrap:anywhere}td,th{text-align:left;padding:.4rem .8rem .4rem 0;vertical-align:top;border-top:1px solid var(--line)}svg{max-width:100%;height:auto}"""
JS = """
const ASK=%s, keep='zoomies-in-time-%s';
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
  s.querySelectorAll('input[type=radio]').forEach(r=>{r.checked=(got[n]||{})[r.name.split('-')[1]]===r.value; r.onchange=()=>{(got[n]=got[n]||{})[r.name.split('-')[1]]=r.value; save()}});
});
function save(){ try{localStorage.setItem(keep,JSON.stringify(got))}catch(e){}
  document.getElementById('all').value='Zoomies, in time or not. Set %s\\n'+Object.keys(got).sort((x,y)=>x-y).map(n=>n+'. '+ASK.map((q,i)=>q[0]+': '+(got[n][i]||'-')).join('; ')).join('\\n')}
save();
document.getElementById('copy').onclick=e=>{const t=document.getElementById('all'); t.select(); (navigator.clipboard?navigator.clipboard.writeText(t.value):Promise.reject()).catch(()=>document.execCommand('copy')).then(()=>e.target.textContent='Copied')};
"""
ASK = [("On purpose", "Which one moves with the music on purpose?", ("A", "B", "both", "neither")),
       ("Quick enough", "Which one answers the hand soon enough?", ("A", "B", "both", "neither")),
       ("Rather", "Which would you rather have under your fingers?", ("A", "B", "no difference"))]


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    build.copy(build.OUT / "app")
    app = build.OUT / "app"
    subprocess.run([*timed_test.CC, "-Wno-format-nonliteral", f"-I{app}", "-o", build.OUT / "render", "tools/listen/render.c", app / "sound/sound.c", app / "music/music.c", app / "save/creation.c", "-lm"], cwd=ROOT, check=True)
    timed_test.compile_(app, build.OUT / "test")
    sides = [True] * (len(TRIALS) // 2) + [False] * (len(TRIALS) - len(TRIALS) // 2)
    random.Random(31122026).shuffle(sides)                                   # (A is the timed one in half of them. The answers are in key.html)
    jobs = [(n, side, a_timed == (side == "a")) for n, a_timed in enumerate(sides) for side in "ab"]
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
    commit = build.commit()
    dirty = bool(subprocess.run(["git", "status", "--porcelain", "app", "tools/timed", "tools/listen"], cwd=ROOT, capture_output=True, text=True).stdout.strip())
    which = commit.rstrip("+")[:12] + ("+" if dirty else "")
    (OUT / "key.json").write_text(json.dumps({"commit": commit, "with changes not committed": dirty, "clips": clips}, indent=1))
    svg = picture()
    (OUT / "shape.svg").write_text(svg)
    pairs = []
    for n, (title, vibe, hands, _, _) in enumerate(TRIALS):
        _, first, bar = words(n, False)
        when = [f"{int(t // 60)}:{t % 60:04.1f}" for d, u, _, _ in hands for t in (d * bar - first, u * bar - first)]
        held = ", then ".join(f"{when[i]} to {when[i + 1]}" for i in range(0, len(when), 2)) if title != TRIALS[3][0] else f"{when[0]} until near the end"
        radios = "".join(f'<fieldset><legend>{q}</legend>' + "".join(f'<label><input type=radio name="{n + 1}-{i}" value="{o}"> {o}</label>' for o in opts) + "</fieldset>" for i, (_, q, opts) in enumerate(ASK))
        pairs.append(f'<section data-n="{n + 1}"><h2>{n + 1}. {title}</h2><p class=s>{NAME[vibe]}. Held: {held}</p><div class=p><button class=A aria-pressed=false>A</button><button class=B aria-pressed=false>B</button>'
                     f'<input type=range min=0 max=30 step=0.01 value=0 aria-label="where in the clip, pair {n + 1}"><output class=s>0:00</output></div><audio class=A preload=auto src="{sound(n + 1, "a")}"></audio><audio class=B preload=auto src="{sound(n + 1, "b")}"></audio>'
                     f'{radios}<p class=s>Untouched: <a href="{n + 1}-a-untouched.flac">A</a>, <a href="{n + 1}-b-untouched.flac">B</a></p></section>')
    head = f'<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><style>{CSS}</style>'
    (OUT / "index.html").write_text(f"""{head}<title>In time, or not?</title><h1>In time, or not?</h1>
<p>Ten pairs, about ten minutes, headphones if you have them. In each pair a hand holds a PAWS ON key at the same moments of the same tune. One is the gesture Zoomies has now, the other knows where the beat is. Which is which changes from pair to pair.</p>
<p>Press A, then B: it goes on from the same moment. Go with the first feeling. "No difference" is an answer.</p>
{"".join(pairs)}<section><h2>Your answers</h2><p class=s>They stay on this computer. Copy them into the conversation, and only then open <a href="key.html">which was which</a>.</p><textarea id=all rows=12 readonly aria-label="your answers"></textarea><p><button id=copy>Copy</button></p></section>
<p class=s>Made on a computer by the instrument's own code, with the experiment in it, from {html.escape(which)}. Not a recording of an FM-1. Whoever made this can't hear it. In each pair both are brought to the same loudness, with one gain for the whole clip; "untouched" is as it came.</p>
<script>{JS % (json.dumps(ASK), which, which)}</script></html>""")
    rows = "".join(f'<tr><td>{n}</td><td>{s.upper()}</td><td><b>{"in time" if c["in time"] else "as it is"}</b></td><td>{c["LUFS"]:.1f} LUFS, peak {c["true peak dBFS"]:.1f} dBFS</td><td>{c["gain on the page dB"]:+.2f} dB</td><td><code>app/build/timed/render out=x.wav {html.escape(c["render"])}</code></td></tr>'
                   for n in range(1, len(TRIALS) + 1) for s in "ab" for c in [clips[f"{n}-{s}"]])
    (OUT / "key.html").write_text(f"""{head}<title>Which was which</title><style>body{{max-width:1100px}}</style><h1>Which was which</h1><p>Pairs 1 to 4: WOBBLE, or PULSE. Pairs 5 to 9: SHINE (in 8, SHINE and BLOOM), or SWELL. Pair 10: WOBBLE and SHINE, or PULSE and SWELL.</p>
{svg}<table><tr><th>Pair<th><th>It is<th>As it came<th>Gain on the page<th>Made with</tr>{rows}</table><p class=s>All of them come from one program, the copy with the experiment in it. With <code>timed=0</code> it is the released instrument, sample for sample: tests/timed_test.py checks that. Commit {html.escape(commit)}.</p></html>""")
    print(f"{len(clips)} clips. open {OUT / 'index.html'}")


if __name__ == "__main__":
    main()

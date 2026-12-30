#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/decide.sh's page: ten questions, each with the same notes in every clip. One gain for all of a clip, to the same loudness; NAME.flac is as it came. manifest.json has the
commands, the checksums, a checksum of the events (which must be the same within a question, and it stops if they aren't) and which unnamed clip is which."""
import hashlib
import json
import pathlib
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

out = pathlib.Path(sys.argv[1])
for old in [*out.glob("*.wav"), *out.glob("*.flac"), *out.glob("*.m4a"), *out.glob("*.csv")]:
    old.unlink()
LOUD, CEILING = -18.0, -1.0
WAS, FIRST, NOW, IDEA = "render_v14", "render_pr26", "render", "render_alt"
NAME = {WAS: "1.4.0-beta1", FIRST: "the first candidate, 710e6ed", NOW: "this candidate", IDEA: "an idea, in no build"}
SMALL = "highpass=f=280:poles=2,highpass=f=280:poles=2"          # roughly what a very small speaker leaves
SHARED = 18.7                                                     # those two, in dB
Q = []


def say(who, notes, step=0.5, vel=(0.55, 0.8, 1.0), last=0.45, more=()):
    all_ = [*(f"{0.2 + i * step:.3f}:{who}:{n}:{vel[i % len(vel)]}:{last}" for i, n in enumerate(notes)), *more]
    return "say=" + ",".join(sorted(all_, key=lambda x: float(x.split(":")[0])))       # (in time: render.c takes them one after another)


def ask(title, question, when, *clips, blind=False):
    Q.append((title, question, when, clips, blind))


TUNE, LOW = (57, 60, 64, 69, 67, 72, 76, 71, 81, 76, 64, 57), (33, 33, 45, 40, 36, 48, 43, 33)
UP = (76, 79, 84, 88, 91, 93, 96, 98, 100, 103)
growl = ("vibe=0", "secs=7", "dry=1", "p8=60", say("lead", (*TUNE[:8], 84, 88, 93, 57)))
ask("GROWL, dry", "Which one growls the way you like? Is anything lost?", "One note each half second. The highest are at 0:04 to 0:06.", (WAS, "", growl), (NOW, "", growl), blind=True)
mix = ("vibe=2", "seed=50001", "secs=20", "p8=75")
ask("GROWL in a mix, RUST CLAWS", "The same question, with everybody playing.", "GROWL at 75 throughout.", (WAS, "", mix), (NOW, "", mix), blind=True)
throat = ("vibe=4", "secs=7", "dry=1", say("lead", TUNE))
ask("3 AM: Pancake, dry", "Is the new one a voice you'd want? Is it a different one?", "Low to high and back, soft to hard.", (WAS, NAME[WAS], throat), (NOW, NAME[NOW], throat))
three = ("vibe=4", "seed=50011", "secs=20")
ask("3 AM, everybody", "Is it still small, close and playful?", "", (WAS, NAME[WAS], three), (NOW, NAME[NOW], three))
black = ("vibe=1", "seed=50021", "secs=24")
ask("BLACK FUR, everybody", "Has it kept its weight?", "", (WAS, NAME[WAS], black), (NOW, NAME[NOW], black))
low = lambda b: ("vibe=3", "secs=5", "dry=1", f"p2={b}", say("bass", LOW, vel=(0.8, 0.6, 1.0)))  # noqa: E731
ask("SUNBEAM: G's pluck", "Can you hear which notes G plays, on the small one too? Is right short, or only weak?", "BOUNCY far left, middle and far right. The last two have the bottom cut off, as a very small speaker would, and share one gain: which is louder there is real.",
    *((NOW, f"BOUNCY {b}", low(b)) for b in (0, 50, 100)), (WAS, "1.4, small speaker", low(50), SMALL), (NOW, "now, small speaker", low(50), SMALL))
sun = ("vibe=3", "seed=50031", "secs=20", "p2=100")
ask("SUNBEAM with BOUNCY all the way right", "Shorter was meant. Is it too thin?", "Here both are made equally loud. As they came, the new one is 1 to 3 dB quieter, by the tune.", (WAS, NAME[WAS], sun), (NOW, NAME[NOW], sun))
high = ("vibe=3", "secs=7", "dry=1", "p5=0", "p13=70", "p14=70", say("lead", UP, 0.6, (0.8,), 1.0))
ask("Strings, all the way up", "Do the last four still sound plucked?", "One note each 0.6 s; from 0:03.8 on are notes 96, 98, 100 and 103, the highest the music ever asks for.", (FIRST, NAME[FIRST], high), (NOW, NAME[NOW], high))
turns = tuple(f"{t:.1f}:knob:0:{v}:0" for t, v in ((4.0, 0.75), (8.0, 0.88), (12.0, 1.0)))
bright = ("vibe=4", "secs=16", "dry=1", say("lead", (57, 64, 69, 76, 72, 64, 60, 67) * 4, 0.5, more=turns))
ask("BRIGHT's last quarter, 3 AM", "Worth having? In the idea the throat opens where the filter has nothing left to do.", "BRIGHT at 50, then 75 from 0:04, 88 from 0:08, 100 from 0:12.", (NOW, NAME[NOW], bright), (IDEA, NAME[IDEA], bright))
yours = lambda *k: ("vibe=3", "secs=7", "dry=1", *k, say("lead", TUNE))  # noqa: E731
ask("A tune you saved in SUNBEAM", "It keeps the knobs it was saved with. Is that a nice surprise, or a broken tune?", "SHAPE 10 and METAL 56 were 1.4's; 30 and 14 are what SUNBEAM starts with now.", (WAS, "as it was in 1.4", yours()),
    (NOW, "the same knobs, now", yours("p4=10", "p6=56")), (NOW, "METAL turned down to 30", yours("p4=10", "p6=30")), (NOW, "SUNBEAM, fresh", yours()))


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def clip(job):
    name, tool, args, after = job
    wav, log = out / f"{name}.wav", out / f"{name}.csv"
    subprocess.run([f"app/build/lab/{tool}", f"out={wav}", f"log={log}", "bits=24", *args], check=True, capture_output=True)
    sha = hashlib.sha256(wav.read_bytes()).hexdigest()
    events = "\n".join(x for x in log.read_text().splitlines() if re.search(r",(lead|spark|bass|chord|chord_off|bass_off|rest|rise|hush|slam|beat),", x))
    log.unlink()
    said = ffmpeg("-i", wav, "-af", ",".join(filter(None, (after, "ebur128=peak=true"))), "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    gain = round(min(LOUD - loud, CEILING - peak), 2)
    gain = SHARED if after == SMALL else gain
    ffmpeg("-i", wav, "-c:a", "flac", wav.with_suffix(".flac"))
    ffmpeg("-i", wav, "-af", ",".join(filter(None, (after, f"volume={gain}dB"))), "-c:a", "aac", "-b:a", "192k", wav.with_suffix(".m4a"))
    wav.unlink()
    return name, {"build": NAME[tool], "made with": " ".join((tool, *args)), "then": after or "nothing", "wav sha256": sha, "events sha256": hashlib.sha256(events.encode()).hexdigest() if events else "asked for note by note: see made with",
                  "LUFS": loud, "true peak dBFS": peak, "gain dB": gain}


JOBS, PAGE = [], ""
for i, (_, _, _, clips, blind) in enumerate(Q, 1):
    order = list(clips)
    if blind and int(hashlib.sha256(f"which {i}".encode()).hexdigest(), 16) % 2:
        order.reverse()
    Q[i - 1] = (*Q[i - 1][:3], order, blind)
    JOBS += [(f"{i}{'abcde'[k]}", c[0], c[2], c[3] if len(c) > 3 else "") for k, c in enumerate(order)]
with ThreadPoolExecutor(6) as pool:
    M = dict(pool.map(clip, JOBS))
for i, (title, *_) in enumerate(Q, 1):
    if len({c["events sha256"] for n, c in M.items() if n[:-1] == str(i)}) != 1:
        sys.exit(f"{i}, {title}: these are to be compared, and the events are not the same")
git = lambda *a: subprocess.run(["git", *a], capture_output=True, text=True, check=True).stdout.strip()  # noqa: E731
commit = git("rev-parse", "HEAD") + (" with changes not committed" if git("status", "--porcelain", "app", "tools/listen") else "")
(out / "manifest.json").write_text(json.dumps({"this candidate": commit, "app/ last changed in": git("log", "-1", "--format=%H", "--", "app"), "the first candidate": git("rev-parse", "710e6ed"), "1.4.0-beta1": git("rev-parse", "e21c13f"),
                                              "the unnamed": {f"{i}{'ab'[k]}": NAME[c[0]] for i, q in enumerate(Q, 1) if q[4] for k, c in enumerate(q[3])}, "clips": M}, indent=1))
for i, (title, question, when, clips, blind) in enumerate(Q, 1):
    cells = ""
    for k, c in enumerate(clips):
        n, label = f"{i}{'abcde'[k]}", f"{'ABCDE'[k]}" + ("" if blind else f": {c[1]}")
        more = "" if blind else f'<small>{M[n]["gain dB"]:+.1f} dB; <a href="{n}.flac">as it came</a></small>'
        cells += f'<div class=c><b>{label}</b><audio controls preload=none src="{n}.m4a" aria-label="{i}, {label}"></audio>{more}</div>'
    picks = "".join(f'<label><input type=radio name=q{i} value="{x}"> {x}</label>' for x in (*"ABCDE"[:len(clips)], "neither", "no difference"))
    PAGE += (f'<section data-n="{i}" data-t="{title}"><h2>{i}. {title}</h2><p><b>{question}</b> {when}</p><div class=r>{cells}</div><fieldset><legend>I\'d keep</legend>{picks}</fieldset>'
             f'<textarea aria-label="{i}, notes" placeholder="What to keep, what bothers you, and when (0:12)"></textarea></section>')
css = """body{font:16px/1.5 system-ui;margin:2rem auto;max-width:900px;padding:0 16px;color:#191919;background:#fff}h2{font-size:19px;margin:2.2rem 0 .3rem}p{margin:.3rem 0 .7rem}.r{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:10px}
.c{border:1px solid #ddd;border-radius:8px;padding:10px}audio{width:100%;margin:.3rem 0}small{color:#555}fieldset{border:0;padding:0;margin:.7rem 0 .4rem}legend{float:left;margin-right:12px}label{margin-right:14px;white-space:nowrap}textarea,output{display:block;box-sizing:border-box;width:100%;font:inherit;border:1px solid #bbb;border-radius:8px;padding:8px}textarea{height:3.4rem}button{font:inherit;padding:.6rem 1rem;margin:1.5rem 0 .6rem}output{white-space:pre-wrap;min-height:3rem}"""
js = """document.querySelector('button').onclick=()=>{const t=['Zoomies, what I heard. '+document.body.dataset.c];document.querySelectorAll('section').forEach(s=>{const r=s.querySelector('input:checked'),w=s.querySelector('textarea').value.trim();if(r||w)t.push(s.dataset.n+'. '+s.dataset.t+': '+(r?r.value:'-')+(w?' ('+w+')':''))});const o=document.querySelector('output');o.textContent=t.join('\\n');navigator.clipboard?.writeText(o.textContent).catch(()=>{})}"""
(out / "index.html").write_text(f"""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Zoomies: ten things to decide</title><style>{css}</style><body data-c="{commit}"><h1>Ten things to decide</h1>
<p>The FM-1's own code on a computer. In each question every clip has the same notes, made equally loud with one gain for the whole clip. <b>Whoever built this can't hear it, nobody has listened, and no FM-1 played it.</b> Skip what you like: no answer means no answer, not yes.</p>
<p>The first two are unnamed. The names are in <a href="manifest.json">manifest.json</a>: look afterwards.</p>{PAGE}<button>Put my answers together, and copy them</button><output aria-live=polite></output><script>{js}</script></body></html>""")
print(len(M), "clips in", len(Q), "questions; the events are the same within each")

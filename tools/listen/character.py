#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/character.sh's page. Every pair is the same notes, to the frame. A clip has one gain for all of it, so that two are as loud as each other; NAME.flac is as it came.
manifest.json says how to make any of them again, and which of the unnamed ones is which."""
import hashlib
import json
import pathlib
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

out = pathlib.Path(sys.argv[1])
for old in [*out.glob("*.wav"), *out.glob("*.flac"), *out.glob("*.m4a"), *out.glob("*.png")]:
    old.unlink()
LOUD, CEILING = -18.0, -1.0
PLACE = ["BIG ROOM", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
TOOL = {"was": "render_v14", "now": "render"}
JOBS, ROWS = {}, []


def pair(name, title, *args, ways=("was", "now"), picture=False, blind=False):
    clips = []
    for w in ways:
        JOBS[f"{name}-{w}"] = (TOOL[w], *args)
        clips.append((f"{name}-{w}", {"was": "1.4.0-beta1", "now": "now"}[w]))
    ROWS.append((name.split("-")[0], title, clips, picture, blind))


def say(who, notes, step, vel=(0.55, 0.8, 1.0), last=0.45):
    return "say=" + ",".join(f"{0.2 + i * step:.3f}:{who}:{n}:{vel[i % len(vel)]}:{last}" for i, n in enumerate(notes))


# our own phrases, up and down each one's keyboard, soft and hard. Dry: no echo, no room
TUNE, HIGH, LOW = (57, 60, 64, 69, 67, 72, 76, 71, 81, 76, 64, 57), (76, 83, 88, 81, 91, 86, 79, 76), (33, 33, 45, 40, 36, 48, 43, 33)
for who, kind, notes, places in (("Pancake", "lead", TUNE, (1, 3, 4, 5, 8)), ("Zed", "spark", HIGH, (0, 2, 6, 7, 8)), ("G", "bass", LOW, (1, 2, 3, 4))):
    for v in places:
        pair(f"dry-{kind}-{v}", f"{who}, {PLACE[v]}", f"vibe={v}", "secs=7", "dry=1", say(kind, notes, 0.5), picture=True)
for v in range(9):
    pair(f"world-{v}", PLACE[v], f"vibe={v}", "seed=20031", "secs=24")
for at in (60, 100):
    pair(f"growl-{at}", f"GROWL at {at}, BIG ROOM", "vibe=0", "secs=7", "dry=1", f"p8={at}", say("lead", TUNE[:8] + (84, 88, 93, 57), 0.5), picture=True)
pair("growl-80", "SHAPE at 80, where the note itself used to go missing", "vibe=0", "secs=7", "dry=1", "p4=80", say("lead", TUNE, 0.5))
for k, n in ((0, "BRIGHT"), (1, "FUZZY"), (2, "BOUNCY"), (3, "DREAMY")):
    for at in (0, 25, 75, 100):
        pair(f"knob-{k}-{at}", f"{n} at {at}, 3 AM", "vibe=4", "seed=20041", "secs=12", f"p{k}={at}")
for i, v in enumerate((8, 3, 1, 6)):
    pair(f"blind-{i + 1}", f"Pair {i + 1}", f"vibe={v}", f"seed={20051 + i}", "secs=20", blind=True)
for v in (0, 3, 8):
    pair(f"long-{v}", f"{PLACE[v]}, five minutes", f"vibe={v}", "seed=20061", "secs=300", ways=("now",))


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def clip(name):
    tool, *args = JOBS[name]
    wav = out / f"{name}.wav"
    subprocess.run([f"app/build/lab/{tool}", f"out={wav}", "bits=24", *args], check=True, capture_output=True)
    said = ffmpeg("-i", wav, "-af", "ebur128=peak=true", "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    gain = round(min(LOUD - loud, CEILING - peak), 2)
    sha = hashlib.sha256(wav.read_bytes()).hexdigest()
    ffmpeg("-i", wav, "-c:a", "flac", wav.with_suffix(".flac"))
    ffmpeg("-i", wav, "-af", f"volume={gain}dB", "-c:a", "aac", "-b:a", "192k", wav.with_suffix(".m4a"))
    if name.startswith(("dry", "growl")):
        ffmpeg("-i", wav, "-lavfi", "aformat=channel_layouts=mono,showspectrumpic=s=480x200:legend=0:scale=log:fscale=log:drange=90", wav.with_suffix(".png"))
    wav.unlink()
    return name, {"made with": " ".join((tool, *args)), "wav sha256": sha, "LUFS": loud, "true peak dBFS": peak, "gain dB": gain}


with ThreadPoolExecutor(6) as pool:
    M = dict(pool.map(clip, JOBS))
same = [t for _, t, c, _, _ in ROWS if len(c) == 2 and M[c[0][0]]["wav sha256"] == M[c[1][0]]["wav sha256"]]
SWAP = {n: int(hashlib.sha256(n.encode()).hexdigest(), 16) % 2 == 1 for n in ("Pair 1", "Pair 2", "Pair 3", "Pair 4")}
git = lambda *a: subprocess.run(["git", *a], capture_output=True, text=True, check=True).stdout.strip()  # noqa: E731
commit, dirty = git("rev-parse", "HEAD"), bool(git("status", "--porcelain", "app", "tools/listen"))
(out / "manifest.json").write_text(json.dumps({"now is": commit, "with changes not committed": dirty, "1.4.0-beta1 is": "e21c13f (app/ is 1d8a5eb's)", "pairs that are the same": same,
                                              "the unnamed": {n: "first is now" if s else "first is 1.4.0-beta1" for n, s in SWAP.items()}, "clips": M}, indent=1))


def play(n, label, picture, hide):
    c, more = M[n], ""
    if not hide:
        more = f'<details><summary>{c["gain dB"]:+.1f} dB, <a href="{n}.flac">as it came</a></summary><code>{c["made with"]}</code></details>'
    pic = f'<img src="{n}.png" alt="" loading=lazy>' if picture else ""
    return f'<div class=c><b>{label}</b><audio controls preload=none src="{n}.m4a" aria-label="{label}"></audio>{pic}{more}</div>'


def section(kind):
    s = ""
    for k, title, clips, picture, blind in ROWS:
        if k == kind:
            if blind:
                clips = list(reversed(clips)) if SWAP[title] else clips
                clips = [(n, w) for (n, _), w in zip(clips, ("first", "second"))]
            s += f"<h3>{title}{' (the same: nothing changed here)' if title in same else ''}</h3><div class=r>" + "".join(play(n, x, picture, blind) for n, x in clips) + "</div>"
    return s


body = f"""<h1>Zoomies: how it sounds now</h1>
<p>The FM-1's own code on a computer, commit <code>{commit[:12]}</code>{" with changes not committed" if dirty else ""}, beside 1.4.0-beta1. Every pair is the same notes. <b>Nobody has listened to these, and no FM-1 played them.</b></p>
<h2>1. Four pairs, unnamed</h2><p>First, before you know anything. Which would you rather leave on? The answers are in <a href="manifest.json">manifest.json</a>.</p>{section("blind")}
<h2>2. The nine places</h2>{section("world")}
<h2>3. One at a time, dry</h2><p>No echo, no room. Low to high, soft to hard. Would you play this by itself?</p>{section("dry")}
<h2>4. GROWL, and SHAPE</h2><p>GROWL: listen high up, for notes that aren't in the tune.</p>{section("growl")}
<h2>5. The four big knobs</h2>{section("knob")}
<h2>6. Five minutes, nobody touching it</h2>{section("long")}"""
css = "body{font:16px/1.5 system-ui;margin:2rem auto;max-width:1000px;padding:0 16px;color:#191919;background:#fff}h2{margin-top:2.2rem}h3{font-size:15px;margin:1rem 0 .3rem}.r{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:12px}.c{border:1px solid #ddd;border-radius:8px;padding:10px}audio,img{width:100%;margin:.3rem 0}code{font-size:12px;overflow-wrap:anywhere}details{font-size:13px;color:#555}"
(out / "index.html").write_text(f"<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Zoomies: how it sounds now</title><style>{css}</style>{body}</html>")
print(len(M), "clips;", "the same in both:", same or "none")

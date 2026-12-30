#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/short.sh's page. Each clip has one gain for all of it, so that they are as loud as each other; NAME.flac is as it came. manifest.json says how to make any of them again."""
import concurrent.futures
import hashlib
import json
import pathlib
import re
import subprocess
import sys

out = pathlib.Path(sys.argv[1])
LOUD, CEILING = -18.0, -1.0
WHICH = {"render": "now", "render_last": "3667f14", "render_before": "26194ca (released)"}


def git(*a):
    return subprocess.run(["git", *a], capture_output=True, text=True, check=True).stdout.strip()


commit = git("rev-parse", "HEAD")
dirty = bool(git("status", "--porcelain", "app", "tools/listen"))


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *map(str, a)], capture_output=True, text=True, check=True).stderr


def make(name, tool, *args):
    (out / f"{name}.args").write_text(" ".join((tool, *args)))
    subprocess.run([f"app/build/listen/{tool}", f"out={out / name}.wav", *args], check=True, capture_output=True)
    return hashlib.sha256((out / f"{name}.wav").read_bytes()).hexdigest()


def differ(first, many, *ways, most=60):
    """The first seeds, counting up from `first`, where no two of these ways to make them come out the same. A change that does nothing to a seed has nothing to be heard in it.
    Nothing else is looked at, so none is here because it is a good one"""
    got, n = [], 0
    probe = concurrent.futures.ThreadPoolExecutor(6)
    for s in range(first, first + most):
        names = [f"probe-{s}-{i}" for i in range(len(ways))]
        sums = list(probe.map(lambda x: make(x[0], x[1][0], *x[1][1:], f"seed={s}"), zip(names, ways)))
        for x in names:
            (out / f"{x}.wav").unlink()
            (out / f"{x}.args").unlink()
        n += 1
        if len(set(sums)) == len(sums):
            got.append(s)
            if len(got) == many:
                break
    TRIED[" | ".join(" ".join(w) for w in ways)] = f"{len(got)} of the first {n} seeds from {first}"
    return got


TRIED, JOBS, DIFFERENT = {}, [], []


def jobs(*group):
    JOBS.extend(group)
    DIFFERENT.append([g[0] for g in group])


OPEN, ROOM = {}, {}
for v in (0, 3, 6):
    OPEN[v] = differ(13001, 2, *((t, f"vibe={v}", "secs=24", "plain=1") for t in WHICH))         # (plain: it is the notes that have to differ)
    for s in OPEN[v]:
        jobs(*((f"open-{v}-{s}-{n}", t, f"vibe={v}", f"seed={s}", "secs=24") for t, n in (("render_before", "released"), ("render_last", "last"), ("render", "now"))))
for v in (1, 3, 6):
    for what, keep, words in (("zed", 50, "about half of Zed"), ("chords", 30, "Mr. Pickles strikes less")):
        for s in differ(13601, 1, *(("render", f"vibe={v}", "song=0", "secs=24", "do=0:tangle:4:0", f"{what}={k}") for k in (100, keep))):
            ROOM[v, what] = (s, words)
            jobs(*((f"{what}-{v}-{k}", "render", f"vibe={v}", f"seed={s}", "song=0", "secs=24", "do=0:tangle:4:0", f"{what}={k}") for k in (100, keep)))
jobs(*((f"far-{k}", "render", "vibe=8", "seed=13201", "song=0", "secs=50", f"do=0:tangle:4:{k}") for k in (0, 20, 100)))
LENGTHS = ("vibe=4", "seed=13301", "song=0", "secs=45")
jobs(("even", "render", *LENGTHS, "do=0:tangle:4:0,0:leash:0:16,0:leash:2:16"), ("apart", "render", *LENGTHS, "do=0:tangle:4:0,0:leash:0:12,0:leash:2:10,9:leash:0:16,9:leash:2:16"))
FOUR = [",".join(f"{at + i / 4}:note:{n}" for i, n in enumerate((65, 72, 68, 75))) for at in (8, 10)]
jobs(*((n, "render", "vibe=3", "seed=13501", "song=0", "secs=60", "do=0:tangle:4:15," + p) for n, p in (("once", FOUR[0]), ("twice", ",".join(FOUR)))))
jobs(*((f"fixed-{n}", t, "vibe=6", f"seed={OPEN[6][0]}", "secs=30", "plain=1") for t, n in (("render_before", "before"), ("render_last", "last"), ("render", "now"))))
jobs(*((f"long-{v}", "render", f"vibe={v}", "seed=13901", "secs=360") for v in (0, 6)))
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    SUM = dict(zip([j[0] for j in JOBS], pool.map(lambda j: make(*j), JOBS)))
for g in DIFFERENT:
    if len({SUM[n] for n in g}) != len(g):
        sys.exit(f"these are to be compared, and two of them are the same: {g}")


def clip(wav):
    said = ffmpeg("-i", wav, "-af", "ebur128=peak=true", "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    gain = round(min(LOUD - loud, CEILING - peak), 2)
    sha = hashlib.sha256(wav.read_bytes()).hexdigest()
    ffmpeg("-i", wav, "-c:a", "flac", wav.with_suffix(".flac"))
    ffmpeg("-i", wav, "-af", f"volume={gain}dB", "-c:a", "aac", "-b:a", "160k", wav.with_suffix(".m4a"))
    wav.unlink()
    tool, args = wav.with_suffix(".args").read_text().strip().split(" ", 1)
    return wav.stem, {"build": WHICH[tool], "made with": f"{tool} {args}", "wav sha256": sha, "LUFS": loud, "true peak dBFS": peak, "gain dB": gain}


with concurrent.futures.ThreadPoolExecutor(6) as pool:
    M = dict(sorted(pool.map(clip, out.glob("*.wav"))))
(out / "manifest.json").write_text(json.dumps({"now is": commit, "with changes not committed": dirty, "compiler": subprocess.run(["cc", "--version"], capture_output=True, text=True).stdout.splitlines()[0],
                                              "ffmpeg": subprocess.run(["ffmpeg", "-version"], capture_output=True, text=True).stdout.split()[2], "how seeds were chosen": TRIED, "clips": M}, indent=1))


def play(n, label):
    c = M[n]
    return (f'<div class=c><b>{label}</b><audio controls preload=none src="{n}.m4a" aria-label="{label}, {n}"></audio><details><summary>{c["gain dB"]:+.1f} dB, <a href="{n}.flac">as it came</a></summary>'
            f'<code>{c["made with"]}</code></details></div>')


def row(title, *clips):
    return f"<h3>{title}</h3><div class=r>" + "".join(play(n, x) for n, x in clips) + "</div>"


def three(v, s):
    return [(f"open-{v}-{s}-released", "released"), (f"open-{v}-{s}-last", "the draft before"), (f"open-{v}-{s}-now", "now")]


openings = "".join(row(f"{n}, idea {i}", *three(v, s)) for v, n in ((0, "BIG ROOM"), (3, "SUNBEAM"), (6, "RAINY WINDOW")) for i, s in enumerate(OPEN[v], 1))
PLACE = {1: "BLACK FUR", 3: "SUNBEAM", 6: "RAINY WINDOW"}
fuller = "".join(row(f"{PLACE[v]}, seed {s}", (f"{what}-{v}-100", "as it is"), (f"{what}-{v}-{50 if what == 'zed' else 30}", words)) for (v, what), (s, words) in ROOM.items())
body = f"""<h1>Zoomies, to listen to</h1>
<p>Made by the FM-1's own code on a computer, commit <code>{commit[:12]}</code>{" with changes not committed" if dirty else ""}. Nobody has listened to these yet, and no FM-1 played them. What you hear decides; the numbers don't.</p>
<h2>1. The first half minute</h2><p>Three places the tests said were too alike. Do two new ideas in one place sound like two ideas? Does it still sound like that place?</p>{openings}
<h2>2. More room, or not?</h2><p>The new engine plays more in the quiet places than the released one. That is a matter of taste, and yours. Only the thing named is different.</p>{fuller}
<h2>3. One idea, and how far it goes</h2><p>UNDER THE SOFA. Is it still the same idea in the last one?</p>{row("TANGLE", ("far-0", "0"), ("far-20", "20"), ("far-100", "100"))}
<h2>4. Lengths against each other</h2><p>3 AM. The same notes. In the second, Pancake goes round in 12 steps and G in 10; about two thirds in, both go back to 16.</p>{row("LEASH", ("even", "all 16"), ("apart", "12 and 10, then 16"))}
<h2>5. Teaching them something</h2><p>SUNBEAM. Four notes are played once, or twice the same way. Only the second time should it stay.</p>{row("Four notes", ("once", "once"), ("twice", "twice"))}
<h2>6. The notes, without the sound</h2><p>RAINY WINDOW, every voice the same plain one: only the notes and their timing are left to judge.</p>{row("Plain", ("fixed-before", "released"), ("fixed-last", "the draft before"), ("fixed-now", "now"))}
<h2>7. Six minutes, nobody touching it</h2>{row("Does it go somewhere?", ("long-0", "BIG ROOM"), ("long-6", "RAINY WINDOW"))}"""
css = "body{font:16px/1.5 system-ui;margin:2rem auto;max-width:1000px;padding:0 16px;color:#191919;background:#fff}h2{margin-top:2.2rem}h3{font-size:15px;margin:1rem 0 .3rem}.r{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:12px}.c{border:1px solid #ddd;border-radius:8px;padding:10px}audio{width:100%;margin:.3rem 0}code{font-size:12px;overflow-wrap:anywhere}details{font-size:13px;color:#555}"
(out / "index.html").write_text(f"<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Zoomies, to listen to</title><style>{css}</style>{body}</html>")
print(len(M), "clips")

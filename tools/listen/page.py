#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/make.sh's page: as loud as each other, what to play, and what to listen for."""
import concurrent.futures
import html
import pathlib
import re
import subprocess
import sys

out = pathlib.Path(sys.argv[1])
VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER"]
AFTER = {0: "Enormous and moving. A long singing line over a room that breathes with the beat",
         1: "Heavy and slow, close to the floor. Something large is asleep and you are careful",
         2: "Metal, teeth, a machine that is nearly broken",
         3: "Warm, unhurried, a little behind the beat",
         4: "Alone, close, almost dry. The house ticks. Mostly gaps",
         5: "Small, quick, wound up. Everything short and plucked",
         6: "Staying in. Slow, low, soft at the edges, long tails",
         7: "Narrow, tight, hypnotic. One thing, chased"}
LOUD, CEILING = -18.0, -1.0
commit = subprocess.run(["git", "describe", "--always", "--dirty", "--exclude=*"], capture_output=True, text=True).stdout.strip()


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *a], capture_output=True, text=True, check=True).stderr


def level(wav):
    said = ffmpeg("-i", str(wav), "-af", "ebur128=peak=true", "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    reach = re.findall(r"LRA:\s+(\S+) LU", said)[-1]
    gain = min(LOUD - loud, CEILING - peak)                 # one number for all of it: what is quiet in it stays quiet
    ffmpeg("-i", str(wav), "-c:a", "flac", str(wav.with_suffix(".flac")))
    ffmpeg("-i", str(wav), "-af", f"volume={gain:.2f}dB", "-c:a", "aac", "-b:a", "160k", str(wav.with_suffix(".m4a")))
    wav.unlink()
    return wav.stem, (loud, peak, float(reach), gain)


with concurrent.futures.ThreadPoolExecutor(6) as pool:
    LEVEL = dict(pool.map(level, sorted(out.glob("*.wav"), key=lambda p: -p.stat().st_size)))
held = {m[1]: m[2] for f in out.glob("*.lev") for m in re.finditer(r"(\S+)\.wav.*?limiter at work (\d+)%", f.read_text())}
held = {pathlib.Path(k.rstrip(":")).name: v for k, v in held.items()}
rows = [f"| {n} | {a:.1f} | {p:.1f} | {r:.1f} | {g:+.1f} | {held.get(n, '?')} |" for n, (a, p, r, g) in sorted(LEVEL.items())]
(out / "levels.md").write_text("| clip | as it came, LUFS | true peak, dBFS | range, LU | gain for the page, dB | limiter at work, % of the time |\n| --- | --- | --- | --- | --- | --- |\n" + "\n".join(rows) + "\n")


def play(name):
    if name not in LEVEL:
        return ""
    loud, peak, _, gain = LEVEL[name]
    return (f'<audio controls preload="none" src="{name}.m4a"></audio><br><small>{loud:.1f} LUFS, peak {peak:.1f}; here {gain:+.1f} dB. '
            f'<a href="{name}.flac">as it came</a></small>')


def table(head, lines):
    return "<table><tr>" + "".join(f"<th>{h}</th>" for h in head) + "</tr>" + "".join("<tr>" + "".join(f"<td>{c}</td>" for c in x) + "</tr>" for x in lines) + "</table>"


def log(vibe, seed, minutes):
    said = subprocess.run([str(out / "study"), "hour", "1", str(seed), str(vibe)], capture_output=True, text=True, check=True).stdout.splitlines()
    lines = [[html.escape(c.strip()) for c in x.strip("|").split("|")] for x in said if not x.startswith("| ---")]
    keep = [x for x in lines[1:] if int(x[0].split(":")[0]) < minutes]
    return f'<details><summary>What happens when</summary><div class="log">{table(lines[0], keep)}</div></details>'


FOUR = (0, 4, 5, 6)
part = [f"""<h2>1. The four that were too alike</h2>
<p>Left: the build you heard. Right: now. Same seeds, 1 minute each.</p>
{table(["", "Before", "Now"], [[f"<b>{VIBES[v]}</b><br>{AFTER[v]}<br><small>seed {s}</small>", play(f"four-{v}-{s}-0"), play(f"four-{v}-{s}-1")] for v in FOUR for s in (21, 22)])}
<p><b>Listen for.</b> The first 10 seconds: would you know which one it is? From 0:30: is it still only itself?</p>
<h3>3 AM: which one?</h3><p>The one direction I am least sure of. The first is what is in the build; the second is only here.</p>
{table(["", "Alone: close, dry, ticking", "Weightless: soft, far off, floating"], [[f"seed {s}", play(f"four-4-{s}-1"), play(f"other-4-{s}")] for s in (21, 22)])}"""]
if "all-0-41" in LEVEL:
    order = [5, 2, 6, 0, 7, 3, 1, 4]                        # (written down once; not by how they sound)
    part += [f"""<h2>2. Which is which?</h2><p>Eight vibes, one key, one mood, one loudness, from 20 seconds in. Tempo and swing are their own. Say it out loud before you look.</p>
{table(["", ""], [[f"<b>{i + 1}</b>", play(f"blind-{v}").replace(f"blind-{v}.flac", "#").split("<br>")[0].replace(f"blind-{v}.m4a", f"which-{i + 1}.m4a")] for i, v in enumerate(order)])}
<details><summary>Answers</summary>{", ".join(f"{i + 1}: {VIBES[v]}" for i, v in enumerate(order))}</details>""",
             f"""<h2>3. All eight</h2><p>Three seeds each, 40 seconds. The same vibe three times over should be three tunes in one world.</p>
{table(["", "seed 41", "seed 42", "seed 43"], [[f"<b>{VIBES[v]}</b><br>{AFTER[v]}"] + [play(f"all-{v}-{s}") for s in (41, 42, 43)] for v in range(8)])}""",
             f"""<h2>4. Left alone</h2><p>Ten minutes each, seed 31.</p>{"".join(f"<h3>{VIBES[v]}</h3>{play(f'ten-{v}')}{log(v, 31, 10)}" for v in (0, 4, 6))}
<h3>Looking in on one hour of BIG ROOM</h3>{table(["", ""], [[f"{m} minutes in", play(f"hour-{m}")] for m in (0, 15, 30, 59)])}""",
             f"""<h2>5. With the easy differences taken away</h2><p>One key (A), one tempo (100), one mood (cozy), no swing. If two are the same here, it is not the tempo that kept them apart.</p>
{table(["", "Its own music and sound", "BIG ROOM's music, in its sound"], [[f"<b>{VIBES[v]}</b>", play(f"even-{v}"), play(f"tune-{v}")] for v in FOUR])}"""]
    for i, v in enumerate(order):
        (out / f"which-{i + 1}.m4a").write_bytes((out / f"blind-{v}.m4a").read_bytes())
(out / "index.html").write_text(f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Zoomies: every vibe worth choosing</title>
<style>body{{font:16px/1.5 system-ui;max-width:1080px;margin:2rem auto;padding:0 1rem;color:#222;background:#faf8f4}}td,th{{padding:.5rem .9rem .5rem 0;text-align:left;vertical-align:top}}td:first-child{{max-width:17rem}}
audio{{width:270px}}small{{color:#777}}.log{{font-size:13px;max-height:24rem;overflow:auto}}.log td,.log th{{padding:.1rem .7rem .1rem 0}}summary{{cursor:pointer;margin:.6rem 0}}
@media(prefers-color-scheme:dark){{body{{color:#eee;background:#1c1a18}}a{{color:#9cf}}small{{color:#aaa}}}}</style>
<h1>Every vibe worth choosing</h1>
<p>Build {commit}. The FM-1's own code, run on a computer. <b>Whoever made these could not hear them</b>: they were worked out and measured, and every word about how one sounds is what was meant, not what is known. No clip was swapped for a better one.
Each is brought to {LOUD:.0f} LUFS with one gain, so none wins by being louder.</p>
<h2>While you listen</h2><ol><li>Which would I choose today, and for what mood?</li><li>Can I tell the worlds apart without the labels?</li><li>Does each have a sound I want to touch?</li>
<li>Is any pair still interchangeable?</li><li>Do I want to keep listening?</li></ol>
{"".join(part)}
<h2>Levels</h2><p><a href="levels.md">levels.md</a>: every clip as it came, and the gain it got here.</p></html>""")

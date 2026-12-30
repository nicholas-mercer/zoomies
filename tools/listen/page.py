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
NAME = {0: "BIG ROOM, SMALL CAT", 4: "3 AM", 8: "UNDER THE SOFA", 6: "RAINY WINDOW"}
MEANT = {0: "Dance alone and feel it. A pulse you can lean on, G pulling you forward between the beats, and a room that opens with the chords",
         4: "One lamp on, making something. Close, warm and a little lonely, with small answers",
         8: "G has the tune. Heavy, low, a little strange; something small answers from far off, or doesn't dare",
         6: "As you liked it. Only the dive is new: it goes half as deep, so it no longer all but disappears"}
KNOBS = ("BRIGHT", "FUZZY", "BOUNCY", "DREAMY")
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


def film(v):
    return f'<video controls preload="metadata" width="300" src="film-{v}.mp4"></video>'


def who(v):
    return f"<b>{NAME[v]}</b><br>{MEANT[v]}"


NEW = (0, 4, 8)
part = [f"""<h2>1. What you heard, and now</h2><p>Same seeds, 75 seconds. Left is the build you listened to (d8de7c0).</p>
{table(["", "What you heard", "Now"], [[who(v) + f"<br><small>seed {s}" + (". Left is TOY BOX, whose place it takes" if v == 8 else "") + "</small>", play(f"pair-{v}-{s}-1"), play(f"pair-{v}-{s}-2")] for v in NEW for s in (121, 122)])}
<h3>RAINY WINDOW, the one to leave alone</h3><p>The same, sample for sample, as what you heard, until you dive.</p>{play("pair-6-121-2")}<br>{play("pair-6-122-2")}""",
        f"""<h2>2. In their rooms</h2><p>Forty seconds each of the screen and the sound together, on one clock, straight from the simulator.</p>
{table(["", ""], [[who(v), film(v)] for v in (0, 4, 8, 6)])}
<p><b>How far this was checked.</b> Whoever made it looked at still pictures and strips of frames, and can't watch it with sound. A test confirms that the room is told of G's and Zed's notes in the same tick they are played, and of
nothing that wasn't. How a real FM-1's screen keeps up is not known.</p>""",
        f"""<h2>3. Tunes nobody chose</h2><p>Four new seeds each, 45 seconds.</p>
{table(["", "141", "142", "143", "144"], [[f"<b>{NAME[v]}</b>"] + [play(f"more-{v}-{s}") for s in (141, 142, 143, 144)] for v in NEW])}""",
        f"""<h2>4. Left alone</h2><p>Ten minutes each, seed 131.</p>{"".join(f"<h3>{NAME[v]}</h3>{play(f'ten-{v}')}{log(v, 131, 10)}" for v in (8, 4, 0, 6))}""",
        f"""<h2>5. The four knobs</h2><p>One seed, 20 seconds, one knob at 10, 50 and 90, the others in the middle. Loudness is evened out here too, so listen for the character.</p>
{"".join(f"<h3>{NAME[v]}</h3>" + table(["", "10", "50", "90"], [[KNOBS[k]] + [play(f"knob-{v}-{k}-{x}") for x in (10, 50, 90)] for k in range(4)]) for v in (0, 4, 8, 6))}
<h3>For a pedal of your own</h3><p>ECHO, ROOMY and SWIRL at 0.</p>{table(["", ""], [[NAME[v], play(f"dry-{v}")] for v in NEW])}"""]
(out / "index.html").write_text(f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Zoomies: four worlds</title>
<style>body{{font:16px/1.5 system-ui;max-width:1240px;margin:2rem auto;padding:0 1rem;color:#222;background:#faf8f4}}td,th{{padding:.5rem .9rem .5rem 0;text-align:left;vertical-align:top}}td:first-child{{max-width:17rem}}
audio{{width:250px}}small{{color:#777}}.log{{font-size:13px;max-height:24rem;overflow:auto}}.log td,.log th{{padding:.1rem .7rem .1rem 0}}summary{{cursor:pointer;margin:.6rem 0}}
@media(prefers-color-scheme:dark){{body{{color:#eee;background:#1c1a18}}a{{color:#9cf}}small{{color:#aaa}}}}</style>
<h1>Four worlds</h1>
<p>Build {commit}. The FM-1's own code, run on a computer. <b>Whoever made these can't hear them</b>: every word about how one sounds is what was meant. What you said about the last build says nothing about this one.
No clip was swapped for a better one. Each is brought to {LOUD:.0f} LUFS with one gain, so none wins by being louder; "as it came" is untouched.</p>
<h2>While you listen</h2><ol><li><b>UNDER THE SOFA:</b> would you hum what G plays? Is it a character, or only dark?</li><li><b>3 AM:</b> is it somebody making something, or background? Is it far enough from SUNBEAM?</li>
<li><b>BIG ROOM:</b> do you want to move before the first big landing?</li><li><b>All of them:</b> which one do you want to stay in?</li></ol>
{"".join(part)}
<h2>Levels</h2><p><a href="levels.md">levels.md</a>: every clip as it came, and the gain it got here.</p></html>""")

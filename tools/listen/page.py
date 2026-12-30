#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/make.sh's page: as loud as each other, exactly what each one is, and what to listen for."""
import concurrent.futures
import pathlib
import re
import subprocess
import sys

out = pathlib.Path(sys.argv[1])
NAME = {0: "BIG ROOM, SMALL CAT", 1: "BLACK FUR", 2: "RUST CLAWS", 3: "SUNBEAM", 4: "3 AM", 6: "RAINY WINDOW", 7: "LASER POINTER", 8: "UNDER THE SOFA"}
LOUD, CEILING = -18.0, -1.0
git = lambda *a: subprocess.run(["git", *a], capture_output=True, text=True).stdout.strip()
commit = git("rev-parse", "HEAD") + (" with changes not committed" if git("status", "--porcelain", "app") else "")
before = "26194ca"                                          # (baseline.sh)


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *a], capture_output=True, text=True, check=True).stderr


def level(wav):
    said = ffmpeg("-i", str(wav), "-af", "ebur128=peak=true", "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    gain = min(LOUD - loud, CEILING - peak)                 # one number for all of it: what is quiet in it stays quiet
    ffmpeg("-i", str(wav), "-c:a", "flac", str(wav.with_suffix(".flac")))
    ffmpeg("-i", str(wav), "-af", f"volume={gain:.2f}dB", "-c:a", "aac", "-b:a", "160k", str(wav.with_suffix(".m4a")))
    wav.unlink()
    return wav.stem, (loud, peak, gain)


with concurrent.futures.ThreadPoolExecutor(6) as pool:
    LEVEL = dict(pool.map(level, sorted(out.glob("*.wav"), key=lambda p: -p.stat().st_size)))
ARGS = {f.stem: f.read_text().strip() for f in out.glob("*.args")}
(out / "levels.md").write_text(f"Now: {commit}. Before: {before}.\n\n| clip | as it came, LUFS | true peak, dBFS | gain for the page, dB | made with |\n| --- | --- | --- | --- | --- |\n"
                               + "\n".join(f"| {n} | {a:.1f} | {p:.1f} | {g:+.1f} | `{ARGS[n]}` |" for n, (a, p, g) in sorted(LEVEL.items())) + "\n")


def play(name):
    loud, peak, gain = LEVEL[name]
    short = loud + gain < LOUD - 0.5
    return (f'<audio controls preload="none" src="{name}.m4a" aria-label="{name}"></audio><br><small>{gain:+.1f} dB{", still quieter than the rest" if short else ""}. <a href="{name}.flac">as it came</a>'
            f'<br><code>{ARGS[name].split(" ", 1)[1]}</code></small>')


def table(head, lines):
    return "<div class=wide><table><tr>" + "".join(f"<th>{h}</th>" for h in head) + "</tr>" + "".join("<tr>" + "".join(f"<td>{c}</td>" for c in x) + "</tr>" for x in lines) + "</table></div>"


def hour(tool, vibe):
    """an hour with nobody touching it: for each ten minutes, what the tune does. A bar is its (step, pitch class)es"""
    said = subprocess.run([str(out / tool), str(vibe), "9101", "1", "2400"], capture_output=True, text=True, check=True).stdout.splitlines()
    many = int(60 * int(said[0].split()[3]) / 10 / 4)
    who = 2 if vibe == 8 else 0
    bars, parts = [set() for _ in range(2401)], [set() for _ in range(2401)]
    for x in said[1:]:
        t, kind, note, *_ = map(int, x.split())
        parts[min(t // 384, 2400)].add(kind)
        if kind == who:
            bars[min((t + 8) // 384, 2400)].add(((t + 8) // 24 % 16, note % 12))
    first = [b for b in bars[:32] if b]
    rows, seen = [], set()
    for k in range(6):
        a, z = many * k // 6, many * (k + 1) // 6
        mine, new = [b for b in bars[a:z] if b], 0
        for b in mine:
            new += frozenset(b) not in seen
            seen.add(frozenset(b))
        like = sum(max(len(b & f) / len(b | f) for f in first) for b in mine) / max(1, len(mine))
        rows.append([f"{k * 10} to {k * 10 + 10} min", f"{sum(map(len, mine)) / max(1, len(mine)):.1f}", f"{100 * new // max(1, len(mine))}%", f"{100 * like:.0f}%", f"{sum(len(p) for p in parts[a:z]) / max(1, z - a):.1f}"])
    return table(["", "tune notes a bar", "bars never heard before", "how like the opening", "parts at once, of 4"], rows)


WORLDS = (0, 1, 2, 3, 4, 8, 6, 7)
SEEDS = (9001, 9002, 9003, 9004)
part = [f"""<h2>1. Eight places, four fresh tunes each</h2><p>Press ARP four times: is it four ideas, or one idea four times? The top row of each is the build before this one, the bottom one is now. Same seeds, same sound settings, 32 seconds.</p>
{"".join(f"<h3>{NAME[v]}</h3>" + table([""] + [f"tune {s}" for s in SEEDS], [["before"] + [play(f"was-{v}-{s}") for s in SEEDS], ["now"] + [play(f"fresh-{v}-{s}") for s in SEEDS]]) for v in WORLDS)}""",
        f"""<h2>2. One idea, let off the leash</h2><p>The same tune each time. Only TANGLE differs. "Held" is the control: the four patterns are locked and just go round.</p>
{table(["", "held (TANGLE 0)", "gentle (20)", "strong (100)", "loose at bar 8, back at 0 from bar 20", "loose, then caught at bar 16"], [[NAME[v]] + [play(f"{k}-{v}") for k in ("hold", "gentle", "strong", "home", "keep")] for v in (0, 8)])}""",
        f"""<h2>3. Lengths that don't match</h2><p>Same tune, nothing strays. Only how many steps go round is different, so every change you hear is two patterns passing each other.</p>
{table(["", "tune 16, bass 16", "tune 12, bass 16", "tune 12, bass 10", "12 and 10, then both 16 again at bar 12"], [[NAME[v]] + [play(f"{k}-{v}") for k in ("even", "tune", "both", "back")] for v in (4, 1)])}""",
        f"""<h2>4. The same notes, played by somebody</h2><p>Left: every note exactly on its step, equally hard. Right: each pet's own accents and place in the beat. The notes and their order are the same.
The second row of each is a plain sound that only hears the MIDI, so nothing but timing, length and strength can tell them apart.</p>
{table(["", "flat", "as they play it"], [[NAME[v] + ("<br>plain sound" if p else ""), play(f"groove-{v}-{p}-1"), play(f"groove-{v}-{p}-0")] for v in (0, 3) for p in (0, 1)])}""",
        f"""<h2>5. A phrase from outside</h2><p>Four notes from a keyboard at bar 8. In the second one, the same four again at bar 10: shown twice, it becomes the tune.</p>
{table(["", "shown once", "shown twice"], [[NAME[3], play("once"), play("twice")]])}""",
        f"""<h2>6. What another synth would be told</h2><p>One plain sound for everything, driven only by the MIDI that goes out. "Shuffled" is the other control: this build's own notes in any order, at any time.</p>
{table(["", "before", "now", "shuffled"], [[NAME[v], play(f"outwas-{v}"), play(f"out-{v}"), play(f"shuffled-{v}")] for v in (0, 4, 7)])}""",
        f"""<h2>7. Left alone</h2><p>Ten minutes, nobody touching anything. Below each: an hour of the same tune, counted, not rendered.</p>
{"".join(f"<h3>{NAME[v]}</h3>{play(f'ten-{v}')}<details><summary>An hour of it, in numbers</summary><h4>Now</h4>{hour('events', v)}<h4>Before</h4>{hour('events_before', v)}</details>" for v in (0, 4, 8, 6))}"""]
(out / "index.html").write_text(f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Zoomies: design by playing</title>
<style>body{{font:16px/1.5 system-ui;max-width:1240px;margin:2rem auto;padding:0 1rem;color:#222;background:#faf8f4}}td,th{{padding:.5rem .9rem .5rem 0;text-align:left;vertical-align:top}}td:first-child{{min-width:7rem}}
audio{{width:230px}}small{{color:#6b6b6b}}code{{font-size:11px;overflow-wrap:anywhere}}.wide{{overflow-x:auto}}summary{{cursor:pointer;margin:.6rem 0}}
@media(prefers-color-scheme:dark){{body{{color:#eee;background:#1c1a18}}a{{color:#9cf}}small{{color:#aaa}}}}</style>
<h1>Design by playing</h1>
<p>Now: <code>{commit}</code>. Before: <code>{before}</code>. The FM-1's own code, run on a computer, not recorded from an FM-1.
<b>Whoever made these can't hear them.</b> Every word here about how something sounds is what was meant. No clip was swapped for a better one. Each is brought to {LOUD:.0f} LUFS with one gain, or as near as its peaks allow; "as it came" is untouched.</p>
<h2>While you listen</h2><ol><li>In part 1, does any place still tell you the same thing four times?</li><li>In part 2, can you still hear the first idea in "gentle"? Is "strong" somewhere new, or only a mess?</li>
<li>In part 3, which one would you leave running?</li><li>In part 4, which one would you rather nod to?</li><li>In part 5, do you recognise the phrase when it comes back?</li><li>In part 7, when did you stop listening?</li></ol>
{"".join(part)}
<h2>Levels</h2><p><a href="levels.md">levels.md</a>: every clip as it came, the gain it got here, and the exact words it was made with.</p></html>""")

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/listen/make.sh's page: what to play, and what to listen for."""
import html
import pathlib
import subprocess
import sys

out = pathlib.Path(sys.argv[1])
VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER"]
commit = subprocess.run(["git", "describe", "--always", "--dirty", "--exclude=*"], capture_output=True, text=True).stdout.strip()


def play(name):
    return f'<audio controls preload="none" src="{name}.m4a"></audio>'


def pairs(rows):
    return ("<table><tr><th></th><th>The loop (1.2.4)</th><th>The living band</th></tr>"
            + "".join(f"<tr><td>{html.escape(what)}</td><td>{play(name + '-0')}</td><td>{play(name + '-1')}</td></tr>" for what, name in rows) + "</table>")


log = "".join("<tr>" + "".join(f"<td>{html.escape(c.strip())}</td>" for c in line.strip("|\n").split("|")) + "</tr>"
              for line in (out / "hour-band.md").read_text().splitlines() if not line.startswith("| ---"))
(out / "index.html").write_text(f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>The loop and the living band</title>
<style>body{{font:16px/1.5 system-ui;max-width:900px;margin:2rem auto;padding:0 1rem;color:#222;background:#faf8f4}}td,th{{padding:.3rem .8rem .3rem 0;text-align:left;vertical-align:middle}}
audio{{width:280px}}.log{{font-size:13px;max-height:24rem;overflow:auto;display:block}}@media(prefers-color-scheme:dark){{body{{color:#eee;background:#1c1a18}}}}</style>
<h1>The loop and the living band</h1>
<p>Build {commit}. The FM-1's own code, run on a computer. In each row: the same seed, vibe, knobs and gain. Nothing was picked after hearing it, and nobody has judged these yet.</p>
<h2>Listen for</h2><ol><li>Does the opening invite attention?</li><li>Does it develop without losing itself?</li><li>Are returns satisfying?</li>
<li>Does any behaviour annoy after ten minutes?</li><li>Would I leave it running?</li></ol>
<h2>The first minute, a vibe each</h2>{pairs([(v, f"open-{i}") for i, v in enumerate(VIBES)])}
<h2>Ten minutes, left alone</h2>{pairs([("BIG ROOM, SMALL CAT, seed 1", "ten"), ("RAINY WINDOW, seed 7", "rain")])}
<h2>Looking in on the same hour</h2><p>BIG ROOM, SMALL CAT, seed 1, 45 seconds each.</p>{pairs([(f"{m} minutes in", f"hour-{m}") for m in (0, 10, 20, 30, 45, 59)])}
<h2>Where the tune comes from</h2><p>The band each time; only its two first tunes are chosen another way.</p>
<table><tr><th></th><th>The first that comes</th><th>The best of 8 (what it does)</th><th>A bank made beforehand</th></tr>
{"".join(f"<tr><td>{VIBES[v]}</td>" + "".join(f"<td>{play(f'forge-{v}-{w}')}</td>" for w in range(3)) + "</tr>" for v in (0, 3, 5))}</table>
<h2>What the band did in that hour</h2><table class="log">{log}</table>
</html>""")

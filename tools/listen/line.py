#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""line.sh's page: each clip as it came, and with one gain to the same loudness as the rest."""
import concurrent.futures
import pathlib
import re
import subprocess
import sys

out = pathlib.Path(sys.argv[1])
LOUD, CEILING = -18.0, -1.0


def ffmpeg(*a):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", *a], capture_output=True, text=True, check=True).stderr


def level(wav):
    said = ffmpeg("-i", str(wav), "-af", "ebur128=peak=true", "-f", "null", "-")
    loud, peak = float(re.findall(r"I:\s+(\S+) LUFS", said)[-1]), float(re.findall(r"Peak:\s+(\S+) dBFS", said)[-1])
    gain = min(LOUD - loud, CEILING - peak)
    ffmpeg("-i", str(wav), "-c:a", "flac", str(wav.with_suffix(".flac")))
    ffmpeg("-i", str(wav), "-af", f"volume={gain:.2f}dB", "-c:a", "aac", "-b:a", "160k", str(wav.with_suffix(".m4a")))
    wav.unlink()
    return wav.stem, (loud, gain)


with concurrent.futures.ThreadPoolExecutor(6) as pool:
    LEVEL = dict(pool.map(level, sorted(out.glob("*.wav"))))
commit = subprocess.run(["git", "describe", "--always", "--dirty", "--exclude=*"], capture_output=True, text=True).stdout.strip()


def play(n):
    if n not in LEVEL:
        return "<td>No such thing: A stays where it is"
    return f'<td><audio controls preload="none" src="{n}.m4a"></audio><br><small>{LEVEL[n][0]:.1f} LUFS, here {LEVEL[n][1]:+.1f} dB. <a href="{n}.flac">as it came</a></small>'


rows = "".join(f"<tr><td><b>{key}</b><br><small>tune {s}</small>" + "".join(play(f"{s}-{k}-{w}") for w in ("before", "now", "up")) for s in (121, 122, 141) for k, key in ((7, "G"), (8, "G#"), (9, "A, its own key")))
(out / "index.html").write_text(f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>G's tune, in three keys</title>
<style>body{{font:16px/1.5 system-ui;max-width:1100px;margin:2rem auto;padding:0 1rem;color:#222;background:#faf8f4}}td,th{{padding:.5rem 1rem .5rem 0;text-align:left;vertical-align:top}}audio{{width:240px}}small{{color:#777}}
@media(prefers-color-scheme:dark){{body{{color:#eee;background:#1c1a18}}a{{color:#9cf}}small{{color:#aaa}}}}</style>
<h1>UNDER THE SOFA: G's tune, in three keys</h1>
<p>Build {commit}, the FM-1's own code run on a computer. 24 seconds each, the same tune across and down. <b>Whoever made these can't hear them.</b></p>
<ul><li><b>Before:</b> as in 44c47f9. A note that went too low was put an octave up by itself, so the tune changed shape: about four in ten notes in G.</li>
<li><b>Now:</b> the tune as it was written, in every key. G and G# are the lowest keys, just under A.</li>
<li><b>Not taken:</b> the whole tune an octave up in G and G#. Its shape is right too, but the two lowest keys become the two highest.</li></ul>
<p><b>Listen for:</b> is "now" the same tune in all three keys? On a small speaker, can you still tell which notes G plays in G and G#? If you can't, the third column is the way out.</p>
<table><tr><th><th>Before<th>Now<th>Not taken{rows}</table></html>""")

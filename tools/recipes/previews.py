#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The two short clips the Play page offers with each sound on its shelf (site/sounds/): the same few bars in the sound's place, once with the knobs where the place starts
and once with the sound's. A maintainer runs this when the shelf or a place's sound changes; nothing else does, and no test renders audio.

    ./build.sh --web && python3 site/build.py && python3 tools/recipes/previews.py     writes site/sounds/previews/*.m4a and previews.json. Needs ffmpeg, numpy, scipy, node
    python3 tools/recipes/previews.py --page        also app/build/recipes/index.html: every pair side by side with the untouched WAVs, to listen to before committing
    python3 tools/recipes/previews.py --listen      only that page, of the clips as they are in the repository: nothing in site/ is written, and it needs no node and no ffmpeg
    node site/make_sounds.mjs --check               are the clips still of these sounds, in these places, by this engine? (part of tests/run_site.sh; renders nothing)

Both clips of a pair come from one renderer (tools/listen/render.c, this tree's sound.c), one phrase (tools/trial/common.py: sixteen beats in A minor, written for this
project), the place's own room, and nothing after: no gain, no limiter. If one is louder, it is louder. Only the 28 knobs differ.
Each pair is put down with what it was made of: the place, the place's mark and the engine as the website's own code gives them, and the knobs. The page plays a pair
only if all of that is still so (site/js/recipe.js clipsOf). An AAC file isn't the same to the byte from one ffmpeg to the next, so the WAVs' SHA-256 are put down too."""
import hashlib
import html
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/trial"))
from common import compile_, phrase, render  # noqa: E402

SOUNDS, OUT, SECS, MOST = ROOT / "site/sounds", ROOT / "app/build/recipes", 11, 12
PHRASE = "sixteen beats in A minor at 100, all four pets: tools/trial/common.py phrase()"


def main():
    trial = (ROOT / "app/trial.h").read_text()
    worlds, punch = (int(re.search(rf"^#define {k} (\d+)$", trial, re.M).group(1)) for k in ("TRIAL_WORLDS", "TRIAL_PUNCH"))
    shelf = json.loads((SOUNDS / "shelf.json").read_text())
    if "--listen" in sys.argv:
        return page(shelf, json.loads((SOUNDS / "previews/previews.json").read_text())["clips"], compile_(worlds, punch))
    asked = subprocess.run(["node", ROOT / "site/make_sounds.mjs", "--marks"], capture_output=True, text=True)
    if asked.returncode:
        sys.exit(asked.stderr + "\nthe website has to be built first: ./build.sh --web && python3 site/build.py")
    is_ = json.loads(asked.stdout)
    if len(shelf) > MOST:
        sys.exit(f"{len(shelf)} sounds on the shelf: clips are for a handful, {MOST} at most")
    tool, say, clips = compile_(worlds, punch), phrase(), {}
    (OUT / "wav").mkdir(parents=True, exist_ok=True)
    shutil.rmtree(SOUNDS / "previews", ignore_errors=True)
    (SOUNDS / "previews").mkdir()
    for s in shelf:
        r = json.loads((SOUNDS / s["file"]).read_text())
        stem, v, pcm, names = s["file"].removesuffix(".zoomies-sound"), r["world"]["id"], {}, {}
        for which, knobs in (("before", {}), ("after", {f"p{i}": k for i, k in enumerate(r["knobs"])})):
            wav = render(tool, OUT / "wav" / f"{stem}.{which}.wav", vibe=v, secs=SECS, say=say, **knobs)
            names[which] = f"{stem}.{which}.m4a"
            subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-y", "-i", wav, "-map_metadata", "-1", "-fflags", "+bitexact", "-c:a", "aac", "-b:a", "96k", "-movflags", "+faststart",
                            SOUNDS / "previews" / names[which]], check=True, capture_output=True)
            pcm[which] = hashlib.sha256(wav.read_bytes()).hexdigest()
        if pcm["before"] == pcm["after"]:
            sys.exit(f"{s['file']}: with and without it the clip is the same. Its knobs are where {r['world']['name']} starts")
        clips[s["file"]] = {"world": v, "mark": is_["marks"][v], "knobs": r["knobs"], **names, "seconds": SECS, "wav sha256": pcm}
    book = {"what": "Clips for the shelf's sounds, made by tools/recipes/previews.py. Nobody has judged them: they are the numbers, played", "phrase": PHRASE, "engine": is_["engine"],
            "build": f"TRIAL_WORLDS {worlds}, TRIAL_PUNCH {punch}", "clips": clips}
    text = json.dumps(book, indent=1)
    for c in clips.values():             # (a sound's knobs on one line, as its own file has them)
        text = text.replace(json.dumps(c["knobs"], indent=1).replace("\n", "\n   "), json.dumps(c["knobs"], separators=(",", ":")), 1)
    (SOUNDS / "previews/previews.json").write_text(text + "\n")
    size = sum(f.stat().st_size for f in (SOUNDS / "previews").iterdir())
    print(f"previews: {2 * len(clips)} clips of {SECS} s for {len(clips)} sounds, {size // 1024} KB in site/sounds/previews")
    if "--page" in sys.argv:
        page(shelf, clips)


def page(shelf, clips, tool=None):
    """app/build/recipes/index.html. tool: render the untouched WAVs now (they are there already when the clips were just made)"""
    (OUT / "wav").mkdir(parents=True, exist_ok=True)
    body = ["<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>The shelf's sounds, before and after</title>"
            "<style>body{font:16px/1.5 system-ui,sans-serif;max-width:50rem;margin:1.5rem auto;padding:0 1rem}audio{width:100%}small{color:#666}</style><h1>The shelf's sounds, before and after</h1>"
            f"<p>The same phrase ({html.escape(PHRASE)}) in each sound's place: as the place starts, then with the sound. Nothing is made louder. These are the files the Play page "
            "offers. <b>If you listen to one and want the shelf to say so, that is a line in site/sounds/shelf.json (<code>listened</code>, <code>heard</code>): site/sounds/README.md.</b></p>"]
    for s in shelf:
        c = clips.get(s["file"])
        if not c:
            continue
        body.append(f"<h2>{html.escape(s['name'])} <small>{html.escape(s['world'])}</small></h2><p>Meant to be: {html.escape(s.get('intent', ''))}. {html.escape('Listened to: ' + s['heard'] if s.get('listened') is True and s.get('heard') else 'Nobody has listened to it')}.</p>")
        for which, says in (("before", "As the place starts"), ("after", "With the sound")):
            shutil.copy(SOUNDS / "previews" / c[which], OUT / c[which])
            if tool:
                render(tool, OUT / "wav" / c[which].replace(".m4a", ".wav"), vibe=c["world"], secs=SECS, say=phrase(), **({} if which == "before" else {f"p{i}": k for i, k in enumerate(c["knobs"])}))
            body.append(f"<p>{says} <small><a href='wav/{c[which].replace('.m4a', '.wav')}'>untouched WAV</a></small><br><audio controls preload=none src='{c[which]}'></audio></p>")
    (OUT / "index.html").write_text("\n".join(body))
    print(OUT / "index.html")

if __name__ == "__main__":
    main()

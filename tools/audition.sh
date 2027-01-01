#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Two pages to listen to, from the code as it is (docs/trust-and-share/README.md): what one loudspeaker loses in each place, with the experiment for RUST CLAWS beside
# what it is; and the shelf's sounds, before and after. About a minute. Needs numpy and scipy (tools/lab/requirements.txt). Nothing in the repository is written, and
# nothing is installed, sent or played by itself.
set -e
cd "$(dirname "$0")/.."
python3 tools/mono/check.py
python3 tools/recipes/previews.py --listen
cat > app/build/audition.html <<PAGE
<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zoomies: two things to listen to</title>
<body style="font:18px/1.6 system-ui,sans-serif;max-width:40rem;margin:2rem auto;padding:0 1rem">
<h1>Two things to listen to</h1>
<p><a href="mono/index.html">One loudspeaker: what is left</a>. RUST CLAWS as it is and the experiment, TOY BOX, BLACK FUR: both sides, each side, and the two added.</p>
<p><a href="recipes/index.html">The shelf's sounds, before and after</a>. The six clips the Play page offers, with the untouched files.</p>
<p>What to decide, in five minutes: docs/trust-and-share/README.md</p>
PAGE
echo "$PWD/app/build/audition.html"
if [ -z "$ZOOMIES_NO_OPEN" ] && command -v open > /dev/null; then open app/build/audition.html; fi

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The listening tools, from the FM-1's own code: render, events and ideas, each for this build, for the one before it (_last) and, but for ideas, for the released one (_before).
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen
b=app/build/baseline/app
l=app/build/last/app
mkdir -p "$out"
sh tools/listen/baseline.sh
sh tools/listen/baseline.sh 3667f14 last
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
now="app/save/creation.c app/music/music.c"
last="$l/save/creation.c $l/music/music.c"
was="$b/save/creation.c $b/music/music.c $b/music/band.c"
$cc -Iapp -o "$out/render" tools/listen/render.c app/sound/sound.c $now -lm & p="$!"
$cc -Iapp -o "$out/events" tools/listen/events.c $now & p="$p $!"
$cc -Iapp -o "$out/ideas" tools/listen/ideas.c app/save/creation.c & p="$p $!"
$cc -I$l -o "$out/render_last" tools/listen/render.c $l/sound/sound.c $last -lm & p="$p $!"
$cc -I$l -o "$out/events_last" tools/listen/events.c $last & p="$p $!"
$cc -DBASELINE -I$b -o "$out/render_before" tools/listen/render.c $b/sound/sound.c $was -lm & p="$p $!"
$cc -DBASELINE -I$b -o "$out/events_before" tools/listen/events.c $was & p="$p $!"
for i in $p; do wait "$i"; done

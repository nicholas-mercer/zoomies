#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Four worlds, to hear and to see: app/build/listen/index.html. The FM-1's own code on this computer. A minute or two. Needs ffmpeg, python3.
# The seeds were written down here before any of these was heard, and none is one the worlds were tuned with. NAME.flac is what came out; NAME.m4a is that with
# one gain for all of it, so that every one is as loud as the next (page.py; the gains are in levels.md). Nothing is pressed or limited.
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen
mkdir -p "$out"
rm -f "$out"/*.wav "$out"/*.m4a "$out"/*.flac "$out"/*.lev "$out"/*.mp4
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music="app/save/creation.c app/music/music.c app/music/band.c"
$cc -o "$out/render" tools/listen/render.c app/sound/sound.c $music -lm
$cc -o "$out/study" tools/listen/study.c $music
{
    for v in 8 4 0 6; do echo "ten-$v vibe=$v seed=131 secs=600"; done                                   # (the longest first)
    for s in 121 122; do                                                                                 # as he heard them, and now
        for v in 0 4; do for l in 1 2; do echo "pair-$v-$s-$l vibe=$v seed=$s look=$l secs=75"; done; done
        echo "pair-8-$s-1 vibe=5 seed=$s look=1 secs=75"
        echo "pair-8-$s-2 vibe=8 seed=$s look=2 secs=75"
        echo "pair-6-$s-2 vibe=6 seed=$s look=2 secs=75"
    done
    for v in 0 4 8; do for s in 141 142 143 144; do echo "more-$v-$s vibe=$v seed=$s secs=45"; done; done
    for v in 0 4 8 6; do for k in 0 1 2 3; do for x in 10 50 90; do echo "knob-$v-$k-$x vibe=$v seed=151 secs=20 from=16 p$k=$x"; done; done; done
    for v in 0 4 8; do echo "dry-$v vibe=$v seed=121 secs=40 p20=0 p22=0 p19=0"; done                    # ECHO, ROOMY and SWIRL off: for a pedal of your own
} | xargs -P 6 -L 1 sh -c 'd=$0; n=$1; shift; "$d/render" out="$d/$n.wav" "$@" > "$d/$(echo $n | tr -d %).lev"' "$out"
./build.sh --host > "$out/host.txt" 2>&1 || { cat "$out/host.txt"; exit 1; }
sh tools/listen/film.sh "$out/film-0.mp4" 0 40 & sh tools/listen/film.sh "$out/film-4.mp4" 4 40 & sh tools/listen/film.sh "$out/film-8.mp4" 5 40 &
sh tools/listen/film.sh "$out/film-6.mp4" 6 40 & wait
python3 tools/listen/page.py "$out"
echo "open $out/index.html"

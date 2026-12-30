#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The vibes, to hear: app/build/listen/index.html. The FM-1's own code on this computer. About a minute. Needs ffmpeg, python3.
#   make.sh first     only the first part of the page: the four that were too alike
# The seeds were written down here before any of them was heard, and none is one the vibes were tuned with. NAME.flac is what came out; NAME.m4a is that with one
# gain for all of it, so that every one is as loud as the next (page.py; the gains are in levels.md). Nothing is pressed or limited.
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen
mkdir -p "$out"
rm -f "$out"/*.wav "$out"/*.m4a "$out"/*.flac "$out"/*.lev
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music="app/save/creation.c app/music/music.c app/music/band.c"
$cc -o "$out/render" tools/listen/render.c app/sound/sound.c $music -lm
$cc -o "$out/study" tools/listen/study.c $music
{
    if [ "$1" != first ]; then
        for v in 0 4 6; do echo "ten-$v vibe=$v seed=31 secs=600"; done                                  # (the longest first)
        echo "hour-%u vibe=0 seed=31 secs=45 from=0,900,1800,3540"
        for v in 0 1 2 3 4 5 6 7; do for s in 41 42 43; do echo "all-$v-$s vibe=$v seed=$s secs=40"; done; done
        for v in 0 4 5 6; do                                                                             # the same key, tempo and mood
            echo "even-$v vibe=$v seed=51 secs=40 key=9 bpm=1000 mood=2 swing=0"
            echo "tune-$v vibe=0 sound=$v seed=51 secs=40 key=9 bpm=1000 mood=2 swing=0"                 # and one vibe's music in all four sounds
        done
        for v in 0 1 2 3 4 5 6 7; do echo "blind-$v vibe=$v seed=61 secs=25 key=9 mood=2 from=20"; done
    fi
    for v in 0 4 5 6; do for s in 21 22; do for l in 0 1; do echo "four-$v-$s-$l vibe=$v seed=$s look=$l secs=60"; done; done; done
    # 3 AM the other way: weightless instead of alone
    for s in 21 22; do echo "other-4-$s vibe=4 seed=$s secs=60 p4=20 p5=46 p12=34 p13=60 p14=62 p15=8 p17=16 p20=34 p22=66 trim=60"; done
} | xargs -P 6 -L 1 sh -c 'd=$0; n=$1; shift; "$d/render" out="$d/$n.wav" "$@" > "$d/$(echo $n | tr -d %).lev"' "$out"
python3 tools/listen/page.py "$out"
echo "open $out/index.html"

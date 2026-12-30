#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# G's tune in G, G# and A, before (as in 44c47f9: some notes an octave out), now, and the way not taken (all of it an octave up in the two lowest keys):
# app/build/line/index.html. Same seeds and everything else the same. Seeds written down before anything was heard, as make.sh's. Needs ffmpeg, python3.
set -e
cd "$(dirname "$0")/../.."
out=app/build/line
mkdir -p "$out"
rm -f "$out"/*.wav "$out"/*.m4a "$out"/*.flac
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
$cc -o "$out/render" tools/listen/render.c app/sound/sound.c app/save/creation.c app/music/music.c app/music/band.c -lm
{
    for s in 121 122 141; do
        for k in 7 8 9; do
            echo "$s-$k-before key=$k seed=$s look=2"
            echo "$s-$k-now key=$k seed=$s look=3"
            [ $k = 9 ] || echo "$s-$k-up key=$k seed=$s look=3 up=1"
        done
    done
} | xargs -P 6 -L 1 sh -c 'd=$0; n=$1; shift; "$d/render" out="$d/$n.wav" vibe=8 secs=24 "$@" > /dev/null' "$out"
python3 tools/listen/line.py "$out"
echo "open $out/index.html"

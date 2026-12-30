#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The loop and the living band, side by side, to hear: app/build/listen/index.html. The FM-1's own code on this computer, the same seeds, sound, knobs and gain,
# nothing made louder. The seeds were written down here before any of them was heard: 1 to 8, a vibe each. About a minute. Needs ffmpeg.
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen
mkdir -p "$out"
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music="app/save/creation.c app/music/music.c app/music/band.c"
$cc -o "$out/render" tools/listen/render.c app/sound/sound.c $music -lm
$cc -o "$out/study" tools/listen/study.c $music
$cc -o "$out/forge" tools/listen/forge.c $music
{
    for e in 0 1; do echo "$e 1 0 45 0,600,1200,1800,2700,3540 hour-%u-$e"; done       # (the longest first)
    for v in 0 1 2 3 4 5 6 7; do for e in 0 1; do echo "$e $((v + 1)) $v 60 0 open-$v-$e"; done; done
    for e in 0 1; do echo "$e 1 0 600 0 ten-$e"; echo "$e 7 6 600 0 rain-$e"; done
    for v in 0 3 5; do for w in 0 1 2; do echo "1 $((v + 21)) $v 35 0 forge-$v-$w -1 $w"; done; done
} | xargs -P 6 -L 1 sh -c '"$0/render" $1 $2 $3 $4 $5 "$0/$6.wav" $7 $8 >> "$0/$6.level"' "$out"
ls "$out"/*.wav | xargs -P 6 -I @ sh -c 'ffmpeg -v error -y -i "$0" -c:a aac -b:a 160k "${0%.wav}.m4a" && rm "$0"' @
cat "$out"/*.level | sed "s|$out/||" | sort > "$out/levels.txt"
rm "$out"/*.level
"$out/study" dev > "$out/dev.md" & "$out/study" last > "$out/last.md" & "$out/forge" > "$out/forge.md" &
"$out/study" hour 1 1 0 > "$out/hour-band.md" & "$out/study" hour 0 1 0 > "$out/hour-loop.md" &
wait
python3 tools/listen/page.py "$out"
echo "open $out/index.html"

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Design by playing, to hear: app/build/listen/index.html. The FM-1's own code on this computer, and beside it the build before this one (baseline.sh), through the
# same renderer. Two minutes or so. Needs ffmpeg and python3. The seeds were written down here before anything was rendered, and none is one it was made with.
# NAME.flac is what came out; NAME.m4a is that with one gain for all of it, so that every one is as loud as the next (page.py; the gains are in levels.md).
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen
b=app/build/baseline/app
mkdir -p "$out"
rm -f "${out:?}"/*.wav "${out:?}"/*.m4a "${out:?}"/*.flac "${out:?}"/*.lev "${out:?}"/*.args
sh tools/listen/baseline.sh
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
now="app/save/creation.c app/music/music.c"
was="$b/save/creation.c $b/music/music.c $b/music/band.c"
$cc -Iapp -o "$out/render" tools/listen/render.c app/sound/sound.c $now -lm &
$cc -Iapp -o "$out/events" tools/listen/events.c $now &
$cc -DBASELINE -I$b -o "$out/render_before" tools/listen/render.c $b/sound/sound.c $was -lm &
$cc -DBASELINE -I$b -o "$out/events_before" tools/listen/events.c $was &
wait
{
    for v in 0 4 8 6; do echo "render ten-$v vibe=$v seed=9101 secs=600"; done                          # (the longest first)
    for v in 0 1 2 3 4 8 6 7; do for s in 9001 9002 9003 9004; do                                        # fresh, one after the other
        echo "render fresh-$v-$s vibe=$v seed=$s secs=32"
        echo "render_before was-$v-$s vibe=$v seed=$s secs=32"
    done; done
    for v in 0 8; do                                                                                      # one idea, and how far it goes
        echo "render hold-$v vibe=$v seed=9201 song=0 secs=75 do=0:tangle:4:0"
        echo "render gentle-$v vibe=$v seed=9201 song=0 secs=75 do=0:tangle:4:20"
        echo "render strong-$v vibe=$v seed=9201 song=0 secs=75 do=0:tangle:4:100"
        echo "render home-$v vibe=$v seed=9201 song=0 secs=75 do=0:tangle:4:0,8:tangle:4:60,20:tangle:4:0"
        echo "render keep-$v vibe=$v seed=9201 song=0 secs=75 do=0:tangle:4:60,16:catch:1"
    done
    for v in 4 1; do                                                                                      # lengths against each other: nothing else differs
        echo "render even-$v vibe=$v seed=9301 song=0 secs=60 do=0:tangle:4:0,0:leash:0:16,0:leash:2:16"
        echo "render tune-$v vibe=$v seed=9301 song=0 secs=60 do=0:tangle:4:0,0:leash:0:12,0:leash:2:16"
        echo "render both-$v vibe=$v seed=9301 song=0 secs=60 do=0:tangle:4:0,0:leash:0:12,0:leash:2:10"
        echo "render back-$v vibe=$v seed=9301 song=0 secs=60 do=0:tangle:4:0,0:leash:0:12,0:leash:2:10,12:leash:0:16,12:leash:2:16"
    done
    for v in 0 3; do for p in 0 1; do for f in 0 1; do echo "render groove-$v-$p-$f vibe=$v seed=9401 song=0 secs=30 plain=$p flat=$f do=0:tangle:4:0"; done; done; done
    p="note:65,8.25:note:72,8.5:note:68,8.75:note:75"
    q="note:65,10.25:note:72,10.5:note:68,10.75:note:75"
    echo "render once vibe=3 seed=9501 song=0 secs=80 do=0:tangle:4:15,8:$p"
    echo "render twice vibe=3 seed=9501 song=0 secs=80 do=0:tangle:4:15,8:$p,10:$q"
    for v in 0 4 7; do                                                                                    # what somebody else's synth is told
        echo "render out-$v vibe=$v seed=9001 secs=45 plain=1"
        echo "render_before outwas-$v vibe=$v seed=9001 secs=45 plain=1"
        echo "render shuffled-$v vibe=$v seed=9001 secs=45 plain=1 shuffle=1"
    done
} | xargs -P 6 -L 1 sh -c 'd=$0; t=$1; n=$2; shift 2; echo "$t $*" > "$d/$n.args"; "$d/$t" out="$d/$n.wav" "$@" > "$d/$n.lev"' "$out"
python3 tools/listen/page.py "$out"
echo "open $out/index.html"

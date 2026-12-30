#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The page to listen to: app/build/listen-short/index.html, some 35 short clips. The FM-1's own code on this computer: this build, the one before it (3667f14) and the
# released one (26194ca), through the same renderer. The seeds were written down here before anything was rendered. Needs ffmpeg and python3; under a minute.
set -e
cd "$(dirname "$0")/../.."
t=app/build/listen
out=app/build/listen-short
mkdir -p "$out"
rm -f "${out:?}"/*.wav "${out:?}"/*.m4a "${out:?}"/*.flac "${out:?}"/*.args
sh tools/listen/build.sh
{
    for v in 0 6; do echo "render long-$v vibe=$v seed=13901 secs=360"; done
    for v in 0 3 6; do for s in 13001 13002; do
        echo "render_before open-$v-$s-released vibe=$v seed=$s secs=24"
        echo "render_last open-$v-$s-last vibe=$v seed=$s secs=24"
        echo "render open-$v-$s-now vibe=$v seed=$s secs=24"
    done; done
    for k in 0 20 100; do echo "render far-$k vibe=8 seed=13201 song=0 secs=50 do=0:tangle:4:$k"; done
    echo "render even vibe=4 seed=13301 song=0 secs=45 do=0:tangle:4:0,0:leash:0:16,0:leash:2:16"
    echo "render apart vibe=4 seed=13301 song=0 secs=45 do=0:tangle:4:0,0:leash:0:12,0:leash:2:10,9:leash:0:16,9:leash:2:16"
    p="note:65,8.25:note:72,8.5:note:68,8.75:note:75"
    q="note:65,10.25:note:72,10.5:note:68,10.75:note:75"
    echo "render once vibe=3 seed=13501 song=0 secs=60 do=0:tangle:4:15,8:$p"
    echo "render twice vibe=3 seed=13501 song=0 secs=60 do=0:tangle:4:15,8:$p,10:$q"
    for w in before last; do echo "render_$w fixed-$w vibe=6 seed=13001 secs=30 plain=1"; done
    echo "render fixed-now vibe=6 seed=13001 secs=30 plain=1"
    for v in 1 3 6; do for z in 100 50; do echo "render zed-$v-$z vibe=$v seed=13601 song=0 secs=24 do=0:tangle:4:0 zed=$z"; done; done
    for v in 1 6; do echo "render chords-$v-30 vibe=$v seed=13601 song=0 secs=24 do=0:tangle:4:0 chords=30"; done
} | xargs -P 6 -L 1 sh -c 'd=$0; t=$1; n=$2; shift 2; echo "$t $*" > "$d/$n.args"; "app/build/listen/$t" out="$d/$n.wav" "$@" > /dev/null' "$out"
python3 tools/listen/short.py "$out"
echo "open $out/index.html"

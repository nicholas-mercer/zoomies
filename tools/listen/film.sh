#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# film.sh OUT.mp4 TURNS SECS [WAIT_MS]: the simulator's screen and its sound, kept together: 25 pictures a second on the clock that the sound runs on. TURNS: how
# often PRESETS is turned first. ./build.sh --host before it; needs ffmpeg. The picture is what the FM-1's screen is sent; how fast a real screen shows it isn't here.
set -e
out=$1 turns=$2 secs=$3 first=${4:-6000}
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
{
    echo "wait 600"
    i=0; while [ $i -lt "$turns" ]; do printf 'turn PRESET 1\nwait 60\n'; i=$((i + 1)); done
    printf 'wait %s\nwav a.wav\n' "$first"
    i=0; while [ $i -lt $((secs * 25)) ]; do printf 'shot f%05d.png\nwait 40\n' $i; i=$((i + 1)); done
    echo wavstop
} > "$d/script.txt"
"$(dirname "$0")/../../app/build/host/zoomies_host" "$d/script.txt" "$d" > "$d/log.txt" || { cat "$d/log.txt"; exit 1; }
loud=$(ffmpeg -hide_banner -nostats -i "$d/a.wav" -af ebur128 -f null - 2>&1 | sed -n 's/^ *I: *\(-[0-9.]*\) LUFS.*/\1/p' | tail -1)
ffmpeg -hide_banner -loglevel error -y -framerate 25 -i "$d/f%05d.png" -i "$d/a.wav" -vf "scale=480:480:flags=neighbor,format=yuv420p" -c:v libx264 -crf 20 -preset fast \
    -af "volume=$(python3 -c "print(min(-18-($loud), 6))")dB" -c:a aac -b:a 160k -movflags +faststart -shortest "$out"
[ -z "$KEEP" ] || { mkdir -p "$KEEP"; cp "$d"/f*.png "$d/a.wav" "$KEEP/"; }

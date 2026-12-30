#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The page to listen to for the sound round: app/build/listen-character/index.html. The same notes through 1.4.0-beta1's sound (e21c13f) and through this one's.
# What is made, and which seeds, is in character.py. Needs ffmpeg and python3; under a minute.
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen-character
was=app/build/v14
mkdir -p "$out" app/build/lab
[ -d "$was/app" ] || { mkdir -p "$was"; git archive e21c13f app | tar -x -C "$was"; }
flags="-O2 -std=gnu99 -Wno-unused-function -DPLAT_HOST -DLAB -ffp-contract=off -Ibase/include -Ibase/device"
${CC:-cc} $flags -I"$was/app" -o app/build/lab/render_v14 tools/listen/render.c "$was/app/sound/sound.c" "$was/app/save/creation.c" "$was/app/music/music.c" -lm &
${CC:-cc} $flags -Iapp -o app/build/lab/render tools/listen/render.c app/sound/sound.c app/save/creation.c app/music/music.c -lm &
wait
python3 tools/listen/character.py "$out"
echo "open $out/index.html"

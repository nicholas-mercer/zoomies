#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Ten short comparisons and a form: app/build/decide/index.html. The same notes through 1.4.0-beta1 (e21c13f), the first candidate (710e6ed) and this one, and one idea that isn't in
# any of them (bright_opens.py). Half a minute. The long page is character.sh's. Needs ffmpeg and python3.
set -e
cd "$(dirname "$0")/../.."
lab=app/build/lab
mkdir -p app/build/decide "$lab"
flags="-O2 -std=gnu99 -Wno-unused-function -DPLAT_HOST -DLAB -ffp-contract=off -Ibase/include -Ibase/device"
old() { [ -d "app/build/$1/app" ] || { mkdir -p "app/build/$1"; git archive "$2" app | tar -x -C "app/build/$1"; }; }
make() { ${CC:-cc} $flags -I"$1" -o "$lab/$2" tools/listen/render.c "$1/sound/sound.c" "$1/save/creation.c" "$1/music/music.c" -lm; }
old v14 e21c13f
old pr26 710e6ed
rm -rf app/build/alt && mkdir -p app/build/alt/app
cp -R app/sound app/save app/music app/*.h app/build/alt/app/
python3 tools/listen/bright_opens.py app/build/alt/app
make app/build/v14/app render_v14 & a=$!
make app/build/pr26/app render_pr26 & b=$!
make app/build/alt/app render_alt & c=$!
make app render & d=$!
for p in $a $b $c $d; do wait $p; done
python3 tools/listen/decide.py app/build/decide
echo "open app/build/decide/index.html"

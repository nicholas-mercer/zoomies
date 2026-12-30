#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# What a block of sound costs on this computer, by stage: 1.4.0-beta1 (e21c13f), the first candidate (710e6ed) and this one, with the same notes. A minute, one at a time so that
# they don't disturb each other. It compares builds; it does not say how full an FM-1 is.
set -e
cd "$(dirname "$0")/../.."
o=app/build/cost
mkdir -p "$o"
build() {                                # NAME COMMIT-or-nothing FLAGS
    rm -rf "${o:?}/$1"; mkdir -p "$o/$1"
    if [ -n "$2" ]; then git archive "$2" app | tar -x -C "$o/$1"; else mkdir "$o/$1/app"; cp -R app/sound app/save app/music app/*.h "$o/$1/app/"; fi
    sed -i.was 's/#define ZOOMIES_MEASURE 0/#define ZOOMIES_MEASURE 1/' "$o/$1/app/measure.h"
    ${CC:-cc} -O2 -std=gnu99 -Wno-unused-function -DPLAT_HOST $3 -ffp-contract=off -Ibase/include -Ibase/device -I"$o/$1/app" -o "$o/$1/cost" tools/lab/cost.c "$o/$1/app/sound/sound.c" -lm
}
build v14 e21c13f -DBEFORE & build pr26 710e6ed & build now "" & wait
echo "us a block of 256: median/95th/most.  this core's two voices | chords, bass | the other core's four | effects | all of it on one core | on two"
row() { for b in v14 pr26 now; do printf '%-34s %-5s ' "$1" $b; "$o/$b/cost" $2; done; }
i=0
for n in "BIG ROOM" "BLACK FUR" "RUST CLAWS" "SUNBEAM" "3 AM" "TOY BOX" "RAINY WINDOW" "LASER POINTER" "UNDER THE SOFA"; do row "$n" "$i -1 0 2 52"; i=$((i + 1)); done
row "3 AM, six of Pancake's" "4 -1 0 0 52"
row "3 AM, six, everything up" "4 -1 1 0 52"
row "BLACK FUR, six, everything up" "1 -1 1 0 52"
row "BIG ROOM, six, everything up" "0 -1 1 0 52"
row "SUNBEAM, six low ones, up" "3 -1 1 0 33"

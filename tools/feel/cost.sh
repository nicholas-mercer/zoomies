#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# What a block of sound costs on this computer, by stage: the ordinary instrument, the one before and gentle, the same notes in each (tools/lab/cost.c says what is timed).
# It compares builds; it does not say how full an FM-1 is. Alone, please: anything else that runs is in the numbers. Under a minute.
set -e
cd "$(dirname "$0")/../.."
o=app/build/feel/cost
rm -rf "$o" && mkdir -p "$o/app" && cp -R app/sound app/save app/music app/*.h "$o/app/"
sed -i.was 's/#define ZOOMIES_MEASURE 0/#define ZOOMIES_MEASURE 1/' "$o/app/measure.h"
for p in 0 1 2; do ${CC:-cc} -O2 -std=gnu99 -Wno-unused-function -DPLAT_HOST -DFEEL_MOVE=$p -DFEEL_TOUCH=$p -ffp-contract=off -Ibase/include -Ibase/device -I"$o/app" -o "$o/cost$p" tools/lab/cost.c "$o/app/sound/sound.c" -lm & done; wait
echo "us a block of 256: median/95th/most.  this core's two voices | chords, bass | the other core's four | effects | all of it on one core | on two"
row() { for p in 0 1 2; do printf '%-30s %-9s' "$1" "$(echo "before gentle ordinary" | cut -d' ' -f$((p + 1)))"; "$o/cost$p" $2; done; }
i=0
for n in "BIG ROOM" "BLACK FUR" "RUST CLAWS" "SUNBEAM" "3 AM" "TOY BOX" "RAINY WINDOW" "LASER POINTER" "UNDER THE SOFA"; do row "$n" "$i -1 0 2 52"; i=$((i + 1)); done
row "RUST CLAWS, six, everything up" "2 -1 1 2 52"
row "3 AM, six, everything up" "4 -1 1 0 52"
row "BLACK FUR, six, everything up" "1 -1 1 0 52"

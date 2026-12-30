#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music's rules, what is kept, the MIDI, the household and the sound's limits, without the simulator. Side by side.
set -e
cd "$(dirname "$0")/.."
out=app/build/sound
mkdir -p "$out"
rm -f "$out"/*.txt
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music=app/music/music.c
all="app/sound/sound.c $music app/save/creation.c"
$cc -o "$out/music_test" tests/music_test.c $music & a=$!
$cc -o "$out/save_test" tests/save_test.c app/save/creation.c app/pets/pets.c $music & b=$!
$cc -o "$out/pets_test" tests/pets_test.c app/pets/pets.c $music & c=$!
$cc -o "$out/midi_test" tests/midi_test.c $all -lm & d=$!
$cc -DFM1B_CPU2=1 -o "$out/sound_test" tests/sound_test.c $all -lm & e=$!
$cc -o "$out/shape_test" tests/shape_test.c app/save/creation.c $music & f=$!
for p in $a $b $c $d $e $f; do wait $p; done
pids=
for t in music save pets midi shape; do "$out/${t}_test" > "$out/$t.txt" 2>&1 & pids="$pids $!"; done
"$out/sound_test" load > "$out/load.txt" 2>&1 & pids="$pids $!"
v=0
n=$("$out/sound_test" count)
while [ $v -lt "$n" ]; do "$out/sound_test" $v > "$out/vibe$v.txt" 2>&1 & pids="$pids $!"; v=$((v + 1)); done
bad=0
for p in $pids; do wait "$p" || bad=1; done
for t in music shape save pets midi load; do cat "$out/$t.txt"; done
cat "$out"/vibe*.txt
exit $bad

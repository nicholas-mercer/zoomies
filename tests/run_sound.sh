#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music's rules, what is kept, the MIDI, the household and the sound's limits, without the simulator. Side by side.
set -e
cd "$(dirname "$0")/.."
out=app/build/sound
mkdir -p "$out"
rm -f "$out"/*.txt
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music="app/music/music.c app/music/band.c"
all="app/sound/sound.c $music app/save/creation.c"
$cc -o "$out/music_test" tests/music_test.c $music & a=$!
$cc -o "$out/save_test" tests/save_test.c app/save/creation.c app/pets/pets.c $music & b=$!
$cc -o "$out/pets_test" tests/pets_test.c app/pets/pets.c $music & c=$!
$cc -o "$out/midi_test" tests/midi_test.c $all -lm & d=$!
$cc -DFM1B_CPU2=1 -o "$out/sound_test" tests/sound_test.c $all -lm & e=$!
$cc -o "$out/shape_test" tests/shape_test.c app/save/creation.c $music & f=$!
$cc -o "$out/band_test" tests/band_test.c app/save/creation.c $music & g=$!
for p in $a $b $c $d $e $f $g; do wait $p; done
pids=
for t in music save pets shape band; do "$out/${t}_test" > "$out/$t.txt" 2>&1 & pids="$pids $!"; done
for e in 0 1 2; do for n in 1 2 3 4 5 6 7; do "$out/midi_test" $n $e > "$out/midi$n$e.txt" 2>&1 & pids="$pids $!"; done; done
"$out/midi_test" 8 2 > "$out/midi82.txt" 2>&1 & pids="$pids $!"      # (the vibe that only the band has)
"$out/midi_test" 8 3 > "$out/midi83.txt" 2>&1 & pids="$pids $!"
for l in 0 1 2 3; do "$out/sound_test" load $l > "$out/load$l.txt" 2>&1 & pids="$pids $!"; done
"$out/sound_test" gate > "$out/gate.txt" 2>&1 & pids="$pids $!"
v=0
n=$("$out/sound_test" count)
while [ $v -lt "$n" ]; do "$out/sound_test" $v > "$out/vibe$v.txt" 2>&1 & pids="$pids $!"; v=$((v + 1)); done
bad=0
for p in $pids; do wait "$p" || bad=1; done
cat "$out"/midi??.txt
for t in music shape save pets band load0 load1 load2 load3 gate; do cat "$out/$t.txt"; done
cat "$out"/vibe*.txt
exit $bad

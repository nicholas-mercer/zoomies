#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music's rules, what is kept, the MIDI, the household and the sound's limits, without the simulator. Side by side.
set -e
cd "$(dirname "$0")/.."
out=${SOUND_OUT:-app/build/sound}          # (an experiment of app/sound/feel.h, beside the ordinary one: CC="cc -DFEEL_MOVE=1 -DFEEL_TOUCH=1" SOUND_OUT=app/build/sound-11)
mkdir -p "$out"
rm -f "$out"/*.txt
cc="${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device"
music="app/music/music.c"
all="app/sound/sound.c $music app/save/creation.c"
$cc -o "$out/music_test" tests/music_test.c app/save/creation.c $music & a=$!
$cc -o "$out/save_test" tests/save_test.c app/save/creation.c app/pets/pets.c $music & b=$!
$cc -o "$out/pets_test" tests/pets_test.c app/pets/pets.c $music & c=$!
$cc -o "$out/midi_test" tests/midi_test.c $all -lm & d=$!
$cc -DFM1B_CPU2=1 -o "$out/sound_test" tests/sound_test.c $all -lm & e=$!
$cc -o "$out/lean_test" tests/lean_test.c $music app/save/creation.c -lm & g=$!
$cc -o "$out/contract_test" tests/contract_test.c $all -lm & f=$!
for p in $a $b $c $d $e $f $g; do wait $p; done
pids=
for t in music save pets; do "$out/${t}_test" > "$out/$t.txt" 2>&1 & pids="$pids $!"; done
for n in 1 2 3 4 5 6 7 8 9 10; do "$out/midi_test" $n > "$out/midi$n.txt" 2>&1 & pids="$pids $!"; done
"$out/contract_test" > "$out/contract.txt" 2>&1 & pids="$pids $!"
for n in 0 3 6; do "$out/contract_test" owners $n $((n + 3)) > "$out/contract$n.txt" 2>&1 & pids="$pids $!"; done
"$out/sound_test" load > "$out/load.txt" 2>&1 & pids="$pids $!"
"$out/sound_test" gate > "$out/gate.txt" 2>&1 & pids="$pids $!"
v=0
n=$("$out/sound_test" count)
while [ $v -lt "$n" ]; do "$out/sound_test" $v > "$out/vibe$v.txt" 2>&1 & pids="$pids $!"; "$out/lean_test" $v > "$out/lean$v.txt" 2>&1 & pids="$pids $!"; v=$((v + 1)); done
bad=0
for p in $pids; do wait "$p" || bad=1; done
cat "$out"/midi*.txt
for t in music save pets load gate; do cat "$out/$t.txt"; done
cat "$out"/contract*.txt "$out"/vibe*.txt
grep -h FAIL "$out"/lean*.txt || echo "paws on: heard, never a jump, never too loud, and back to where the knobs are, in every place"
exit $bad

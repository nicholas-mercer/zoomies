#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music's rules and every sound control, without the simulator. Everything runs side by side.
set -e
cd "$(dirname "$0")/.."
out=app/build/sound
mkdir -p "$out"
cc=${CC:-cc}
$cc -O2 -std=gnu99 -Wall -Wextra -o "$out/music_test" tests/music_test.c app/music/music.c
$cc -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device \
    -o "$out/sound_test" tests/sound_test.c app/sound/sound.c app/music/music.c -lm
"$out/music_test" > "$out/music.txt" 2>&1 & pids="$!"
for v in 0 1 2 3 4 5 6 7; do "$out/sound_test" $v > "$out/vibe$v.txt" 2>&1 & pids="$pids $!"; done
bad=0
for p in $pids; do wait "$p" || bad=1; done
cat "$out/music.txt" "$out"/vibe*.txt
exit $bad

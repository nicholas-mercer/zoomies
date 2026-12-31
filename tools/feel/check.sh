#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# tests/run_sound.sh with both numbers of feel.h at 0, and both at 1, side by side: everything the ordinary instrument's sound promises (gates, taking over, times, whose each knob is, never too loud,
# PAWS ON and back) is asked of them too. Two to three minutes. app/build/sound-00.log, sound-11.log
cd "$(dirname "$0")/../.."
for p in 0 1; do CC="${CC:-cc} -DFEEL_MOVE=$p -DFEEL_TOUCH=$p" SOUND_OUT=app/build/sound-$p$p sh tests/run_sound.sh > app/build/sound-$p$p.log 2>&1 & eval "p$p=$!"; done
bad=0
for p in 0 1; do
    eval "wait \$p$p" && echo "move $p, touch $p: every promise kept" || { bad=1; echo "move $p, touch $p: BROKEN"; grep "FAIL\|BROKEN\|warning\|error" app/build/sound-$p$p.log | head -20; }
done
exit $bad

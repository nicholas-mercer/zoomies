#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Everything: the music's rules, the sound's limits, and the app in the simulator. Side by side, to keep it quick.
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build
sh tests/run_sound.sh > app/build/sound.log 2>&1 & sound=$!
./build.sh --host > app/build/host.log 2>&1 || { cat app/build/host.log; exit 1; }
pids=
for t in app/tests/*.txt; do
    n=$(basename "$t" .txt)
    mkdir -p "app/build/shots/$n"
    app/build/host/zoomies_host "$t" "app/build/shots/$n" > "app/build/shots/$n/log" 2>&1 & pids="$pids $n:$!"
done
python3 tests/share_test.py > app/build/share.log 2>&1 & pids="$pids share:$!"
python3 tests/help_test.py > app/build/ask.log 2>&1 & pids="$pids ask:$!"
python3 tests/boxes_test.py > app/build/unread.log 2>&1 & pids="$pids unread:$!"
python3 tests/session_test.py > app/build/session.log 2>&1 & pids="$pids session:$!"
python3 tests/workbench_test.py > app/build/workbench.log 2>&1 & pids="$pids workbench:$!"
python3 tests/route_test.py > app/build/route.log 2>&1 & pids="$pids route:$!"
python3 tests/accept_test.py > app/build/accept.log 2>&1 & pids="$pids accept:$!"
python3 tests/bundle_test.py > app/build/bundle.log 2>&1 & pids="$pids bundle:$!"
python3 tests/measuring_test.py > app/build/measuring.log 2>&1 & pids="$pids measuring:$!"
python3 tests/timed_test.py > app/build/timed.log 2>&1 & pids="$pids timed:$!"
python3 tests/feel_test.py > app/build/feel.log 2>&1 & pids="$pids feel:$!"
python3 tests/trial_test.py > app/build/trial.log 2>&1 & pids="$pids trial:$!"
python3 tests/perform_test.py > app/build/perform.log 2>&1 & pids="$pids perform:$!"
python3 tests/groove_test.py > app/build/groove.log 2>&1 & pids="$pids groove:$!"
python3 tests/mono_test.py > app/build/mono.log 2>&1 & pids="$pids mono:$!"
python3 tests/sound_only_test.py > app/build/sound-only.log 2>&1 & pids="$pids sound-only:$!"
python3 tests/fmhub_test.py > app/build/fmhub.log 2>&1 & pids="$pids fmhub:$!"
# every note over MIDI is let go, playing or napping (tests/stopped_test.c)
(${CC:-cc} -O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST -ffp-contract=off -Ibase/include -Ibase/device -Iapp -o app/build/stopped tests/stopped_test.c app/music/music.c app/save/creation.c -lm \
    && app/build/stopped) > app/build/stopped.log 2>&1 & pids="$pids stopped:$!"
bad=0
wait $sound || bad=1
cat app/build/sound.log
for p in $pids; do
    ok=passed
    wait "${p#*:}" || { ok=FAILED; bad=1; cat "app/build/shots/${p%:*}/log" 2>/dev/null || cat "app/build/${p%:*}.log"; }
    echo "simulator ${p%:*}: $ok"
done
[ $bad = 0 ] && echo "all tests passed"
exit $bad

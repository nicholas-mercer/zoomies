#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The website: build the browser version and the site around it, then test sharing against the simulator, and every page and link.
# Needs what ./build.sh --web needs (base/tools/setup_toolchain.sh --only zig,fm1-reader), and Node
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build
./build.sh --host > app/build/host.log 2>&1 & host=$!
./build.sh --web > app/build/web.log 2>&1 || { cat app/build/web.log; exit 1; }
wait $host || { cat app/build/host.log; exit 1; }
python3 tools/get_release.py
python3 site/build.py
python3 site/make_examples.py --check
node site/make_sounds.mjs --check
node tests/now_test.mjs
node tests/share_test.mjs > app/build/sharing.log 2>&1 & sharing=$!
node tests/play_test.mjs > app/build/playing.log 2>&1 & playing=$!
node tests/keep_test.mjs sums > app/build/keeping.log 2>&1 & sums=$!
node tests/keep_test.mjs browser > app/build/keeping-browser.log 2>&1 & keeping=$!
node tests/easy_test.mjs > app/build/easy.log 2>&1 & easy=$!
bad=0
python3 tests/site_test.py || bad=1
wait $sharing || bad=1
wait $playing || bad=1
wait $sums || bad=1
wait $keeping || bad=1
wait $easy || bad=1
cat app/build/sharing.log app/build/playing.log app/build/keeping.log app/build/keeping-browser.log app/build/easy.log
exit $bad

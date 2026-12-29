#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the simulator and run every script in app/tests.
set -e
cd "$(dirname "$0")/.."
./build.sh --host
out=app/build/shots
mkdir -p "$out"
for t in app/tests/*.txt; do
    echo "== $t"
    app/build/host/zoomies_host "$t" "$out"
done
echo "all tests passed"

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The build before this engine, to compare with: a clean copy of 26194ca (main, 1.3.0-beta1 as released) in app/build/baseline. Nothing there is ever changed or shipped.
set -e
cd "$(dirname "$0")/../.."
to=app/build/baseline
if [ ! -f "$to/.whole" ]; then
    rm -rf "$to" && mkdir -p "$to"
    git archive 26194ca app | tar -x -C "$to"
    touch "$to/.whole"
fi

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The page to listen to: app/build/listen-short/index.html, some 35 short clips. The FM-1's own code on this computer: this build, the one before it (3667f14) and the
# released one (26194ca), through the same renderer. What is made, and which seeds, is in short.py. Needs ffmpeg and python3; a minute.
set -e
cd "$(dirname "$0")/../.."
out=app/build/listen-short
mkdir -p "$out"
rm -f "${out:?}"/*.wav "${out:?}"/*.m4a "${out:?}"/*.flac "${out:?}"/*.args
sh tools/listen/build.sh
python3 tools/listen/short.py "$out"
echo "open $out/index.html"

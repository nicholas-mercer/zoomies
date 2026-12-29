#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build Zoomies: ./build.sh (the FM-1), --host (the simulator), --web (the browser), --release X.Y
set -e
cd "$(dirname "$0")"
exec python3 base/tools/build.py app "$@"

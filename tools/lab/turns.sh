#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# What a moment costs on this computer: starting, another place, a core that gives up (tools/lab/turns.c). By itself, or what else runs is in the numbers. Under a minute.
set -e
cd "$(dirname "$0")/../.."
mkdir -p app/build/cost
${CC:-cc} -O2 -std=gnu99 -Wall -Wno-unused-function -DPLAT_HOST -DFM1B_CPU2=1 -ffp-contract=off -Ibase/include -Ibase/device -Iapp -o app/build/cost/turns tools/lab/turns.c app/sound/sound.c app/save/creation.c app/music/music.c -lm
app/build/cost/turns

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# An earlier build, to compare with: baseline.sh COMMIT NAME puts a clean copy of its app/ in app/build/NAME. Nothing there is ever changed or shipped.
# Without either: 26194ca (main, 1.3.0-beta1 as released, the band before this engine) in app/build/baseline.
set -e
cd "$(dirname "$0")/../.."
of=${1:-26194ca}
to=app/build/${2:-baseline}
if [ "$(cat "$to/.whole" 2>/dev/null)" != "$of" ]; then
    mkdir -p "$to"
    rm -rf "${to:?}/app" "${to:?}/.whole"
    git archive "$of" app | tar -x -C "$to"
    echo "$of" > "$to/.whole"
fi

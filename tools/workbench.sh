#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The Zoomies Workbench: an FM-1, the simulator, a demo or an old session, in this terminal.  tools/workbench.sh  (--help for the rest)
# The first time it makes a Python of its own in app/build/workbench/venv, and says so. After that it installs nothing until what it needs changes.
# Nothing goes anywhere else: no sudo, and your own Python stays as it is.  --setup only does that part.  --python runs that Python (for the tests)
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
here=$root/tools/workbench
venv=$root/app/build/workbench/venv
[ -f "$root/base/tools/fm1_companion.py" ] || { echo "base/ is empty. Once: git -C '$root' submodule update --init --recursive" >&2; exit 1; }
want=$(cat "$here/requirements.txt" "$here/requirements-midi.txt")
if [ ! -x "$venv/bin/python" ] || [ "$(cat "$venv/ready" 2>/dev/null)" != "$want" ]; then
    py=
    # (3.12 and 3.11 first: python-rtmidi has nothing ready made for later ones)
    for p in ${WORKBENCH_PYTHON:-python3.12 python3.11 python3 python3.13 python3.14}; do
        command -v "$p" >/dev/null 2>&1 && "$p" -c 'import sys, venv; sys.exit(sys.version_info < (3, 11))' 2>/dev/null && { py=$p; break; }
    done
    [ -n "$py" ] || { echo "It needs Python 3.11 or later. On a Mac: https://www.python.org/downloads/ or brew install python@3.12" >&2; exit 1; }
    echo "Once: Textual (the screen) and python-rtmidi (MIDI) from PyPI, into"
    echo "  $venv"
    echo "with $("$py" --version). About a minute. Your own Python stays as it is, and deleting that folder takes it all away again."
    rm -rf "$venv"
    "$py" -m venv "$venv"
    "$venv/bin/python" -m pip install -q --disable-pip-version-check -r "$here/requirements.txt" || { echo "That didn't work. Is there a network? Nothing else was changed; run it again." >&2; rm -rf "$venv"; exit 1; }
    if "$venv/bin/python" -m pip install -q --disable-pip-version-check -r "$here/requirements-midi.txt" > "$venv/midi.log" 2>&1; then
        :
    else
        echo "MIDI could not be installed, so a real FM-1 can't be reached. The demo, the simulator and old sessions work. Why: $venv/midi.log"
        echo "Most often: a Python later than 3.12 without a compiler (then: WORKBENCH_PYTHON=python3.12 $0 after deleting $venv), or on Linux no libasound2-dev."
        [ -t 0 ] && { printf "Enter to go on "; read -r _; }
    fi
    printf %s "$want" > "$venv/ready"
fi
export PYTHONPATH="$root/tools${PYTHONPATH:+:$PYTHONPATH}"
case ${1:-} in
--setup) echo "Ready: $venv"; exit ;;
--python) shift; exec "$venv/bin/python" "$@" ;;
esac
exec "$venv/bin/python" -m workbench "$@"

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Not in the FM-1: an idea to listen to. BRIGHT's last third has nothing left to let through in 3 AM; here it opens the throat itself a little instead. Changes a copy of app/ (argument 1)."""
import sys
from pathlib import Path

f = Path(sys.argv[1]) / "sound/sound.c"
s = f.read_text()
was = "    mouth = sat01(2.2f * shape - 0.9f)"
assert s.count(was) == 1
f.write_text(s.replace(was, "    by *= 1.0f + 0.5f * fm_clampf(cutoff_oct * (1.0f / 1.4f) - 1.0f, 0.0f, 1.0f);\n" + was))

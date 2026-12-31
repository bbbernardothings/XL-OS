#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the app part of a SLOOP tree with the FM-1's own compiler and report its real size (no package, no SDK).
  JIELI_TOOLCHAIN=... chip_size.py SLOOP_OR_TRIMMED_DIR [--generate]     (get it with SLOOP's tools/get_toolchain.sh)
--generate: make build/gen first. Not for a trimmed tree: its recordings would come back."""
import os
import sys
from pathlib import Path

d = Path(sys.argv[1]).resolve()
os.chdir(d)
sys.path.insert(0, str(d / "tools"))
import build  # noqa: E402

build.OUT.mkdir(parents=True, exist_ok=True)
if "--generate" in sys.argv:
    build.generate()
try:
    r = build.build_app()
except SystemExit:
    os.environ["FELUCCA_LOGO_TEXT"] = "1"
    print("overflow: again with the boot logo as text")
    r = build.build_app()
errors, notes = build.check(*r)
print(*notes, sep="\n")
print("problems:", errors or "none", "| app slot", build.APP_SLOT, "| free", 581564 - len(r[0]))

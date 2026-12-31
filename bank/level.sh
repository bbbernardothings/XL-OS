#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Level-match the bank with SLOOP's own meter:  ./level.sh TRIMMED_DIR   (needs cc, numpy, scipy). Three passes: the trims add up.
set -euo pipefail
cd "$1"; mkdir -p build/host
grep -q 'REESE PAD' tests/preset_level.c || sed -i 's|^{\r\?$|&|; /^static int role_of(const char \*n)$/,/^{$/ s|^{$|{\n    if (has(n, "REESE PAD") \|\| has(n, "TREM") \|\| has(n, "SWELL") \|\| has(n, "PIPE") \|\| has(n, "TAPE") \|\| has(n, "GRAIN"))\n        return R_HELD;|' tests/preset_level.c
for i in 1 2 3; do
  cc -O2 -w -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/preset_level.c -lm -o build/host/preset_level
  (cd build/host && ./preset_level p.wav p.txt p.raw)
  python3 tools/level_presets.py build/host/p.raw build/host/p.txt
done

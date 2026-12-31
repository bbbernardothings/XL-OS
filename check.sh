#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# After ./build.sh: SLOOP's own tests of saving, rescue and installing, on every file in out/. Simulated: no FM-1 needed.
set -euo pipefail
cd "$(dirname "$0")"; out=$PWD/out; t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
cd build/tree; sloop=$(ls ../sloop/docs/firmware/*.fwsc)
for n in storage recovery ota ldr; do cc -O1 -w -o "$t/$n" "tests/${n}_test.c"; done
"$t/storage"; "$t/recovery"
for f in "$out"/*.fwsc; do
  echo "== $(basename "$f")"
  "$t/ota" "$f"
  "$t/ldr" "$sloop" "$f"                               # SLOOP -> XL OS
  "$t/ldr" "$f" "$sloop"                               # and back
done
echo "all good"

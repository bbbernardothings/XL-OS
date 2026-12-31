#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds XL OS from scratch into files an FM-1 can install.
#   ./build.sh                all three editions, into out/
#   ./build.sh phill|maty|james ...     only those
#   ./build.sh web            only the version that plays in a browser (firmware/page/firmware.js)
# Linux x86-64 (the FM-1's compiler runs nowhere else) with git, curl, python3 (numpy, scipy, pillow), clang and lld.
# No such computer? The "Build XL OS" action on GitHub runs this for you.
# Downloads: SLOOP from GitHub, and the compiler from JieLi, the maker of the FM-1's chip.
set -euo pipefail
cd "$(dirname "$0")"; here=$PWD; w=$here/build; out=$here/out
SLOOP_URL=https://github.com/isod89/sloop-fm1
SLOOP=bac9c05ea7627449405aa10e48da21d75b6c8c56      # XL OS changes SLOOP's files line by line, so it needs this exact version
[ $# -gt 0 ] || set -- phill maty james
for e in "$@"; do case $e in phill|maty|james|web) ;; *) echo "unknown: $e (phill, maty, james or web)"; exit 1;; esac; done
mkdir -p "$w" "$out"

if [ ! -f "$w/sloop/.ready" ]; then
  rm -rf "$w/sloop"; git init -q "$w/sloop"
  git -C "$w/sloop" fetch -q --depth 1 "$SLOOP_URL" "$SLOOP"; git -C "$w/sloop" checkout -q FETCH_HEAD
  python3 "$w/sloop/tools/build_preview.py"           # SLOOP's tables and recordings
  (cd "$w/sloop" && python3 -c 'import sys; sys.path.insert(0, "tools"); import build; build.OUT.mkdir(parents=True, exist_ok=True); build.generate()')   # its fonts and icons
  touch "$w/sloop/.ready"
fi

rm -rf "$w/trimmed" "$w/tree"
python3 bank/trim_sloop.py "$w/sloop" slice9/raw_samples.h "$w/trimmed"
cp bank/preset_trim.levelled.h "$w/trimmed/firmware/src/preset_trim.h"
python3 firmware/add_xlos.py "$w/trimmed" slice9 "$w/tree"

if [ "$*" = web ]; then bash firmware/build_web.sh "$w/tree" "$w"; cp "$w/firmware.js" firmware/page/firmware.js; exit; fi

TC=${JIELI_TOOLCHAIN:-$w/jieli/toolchain}
if [ ! -d "$TC" ]; then
  for i in 1 2 3 4 5; do sh "$w/sloop/tools/get_toolchain.sh" "$w/jieli" && break; [ $i = 5 ] && { echo "JieLi's server is not answering: try again later"; exit 1; }; sleep 20; done
fi
export JIELI_TOOLCHAIN=$TC AC79_SDK=$w/sdk
python3 firmware/sdk_from_pkg.py "$w/sloop" "$AC79_SDK"

pids=()
for e in "$@"; do                                     # the editions side by side, each in its own copy
  case $e in phill) n=0;; maty) n=1;; james) n=2;; web) continue;; esac
  ( rm -rf "$w/tree-$e"; cp -r "$w/tree" "$w/tree-$e"
    python3 firmware/mk_package.py "$w/tree-$e" $n "$out/XL-OS-$e.fwsc" > "$w/$e.log" 2>&1 || { cat "$w/$e.log"; exit 1; }
    tail -1 "$w/$e.log" ) & pids+=($!)
done
bad=0; for p in "${pids[@]}"; do wait "$p" || bad=1; done
for e in "$@"; do [ "$e" = web ] && { bash firmware/build_web.sh "$w/tree" "$w"; cp "$w/firmware.js" firmware/page/firmware.js; }; done
[ $bad = 0 ] && (cd "$out" && sha256sum ./*.fwsc)
exit $bad

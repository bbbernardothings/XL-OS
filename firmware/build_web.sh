#!/usr/bin/env bash
# The whole firmware as WebAssembly for the page:  bash build_web.sh XL_TREE OUT_DIR   (XL_TREE: from add_xlos.py)
set -euo pipefail
s=$(realpath "$1"); out=$(realpath "$2"); here=$(cd "$(dirname "$0")" && pwd); t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
F="--target=wasm32 -O2 -ffreestanding -nostdlib -w"
clang $F -fno-builtin -c "$s/tools/wasm_shim/mem.c" -o "$t/mem.o"
clang $F -fwrapv -fno-strict-aliasing -I"$s/tools/wasm_shim" -I"$s/build/gen" -I"$s/firmware/src" -I"$s/firmware/hal" \
  "$here/xl_web.c" "$t/mem.o" -Wl,--no-entry -Wl,--export-memory -Wl,--initial-memory=16777216 -Wl,-z,stack-size=131072 -o "$t/a.wasm"
printf '/* XL OS on SLOOP, GPL-3.0: (c) isod89, Leo Kuroshita / Huegelton Instruments and others (github.com/isod89/sloop-fm1 LICENSING.md), PHRAGMENTS (the big space). Built by build_web.sh */\nself.XLFW="%s";\n' "$(base64 -w0 "$t/a.wasm")" > "$out/firmware.js"
cp "$t/a.wasm" "$out/firmware.wasm"
ls -l "$out/firmware.js"

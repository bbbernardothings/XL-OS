#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Takes pages out of memes.h and puts finished 240 x 240 1-bit PNGs in, for everyone (owner 3).
  swap_memes.py IN_memes.h OUT_memes.h -"NAME TO DROP" ... picture.png ...     (A-the-grin.png becomes THE GRIN)"""
import re, sys
from pathlib import Path
from PIL import Image
h = Path(sys.argv[1]).read_text()
names = re.findall(r'"([^"]+)"', re.search(r"MEME_NAME\[MEME_N\] = \{(.*?)\};", h)[1])
own = re.search(r"MEME_OWNER\[MEME_N\] = \{([\d, ]+)\}", h)[1].split(", ")
a = h.index("MEMES[MEME_N][7200] = {\n") + len("MEMES[MEME_N][7200] = {\n"); z = h.index("\n};", a)
P = list(zip(names, own, h[a:z].split("\n")))
assert len(P) == len(names) == len(own)
for x in sys.argv[3:]:
    if x[0] == "-":
        n = len(P); P = [p for p in P if p[0] != x[1:]]; assert len(P) == n - 1, x
    else:
        im = Image.open(x).convert("L"); assert im.size == (240, 240)
        b = bytearray(7200)
        for i, v in enumerate(im.tobytes()):
            if v < 128: b[i >> 3] |= 1 << (i & 7)
        P.append((Path(x).stem[2:].upper().replace("-", " "), "3", "    {" + ",".join(map(str, b)) + "},"))
h = h[:a] + "\n".join(p[2] for p in P) + h[z:]
h = re.sub(r"#define MEME_N \d+u", f"#define MEME_N {len(P)}u", h)
h = re.sub(r"(MEME_NAME\[MEME_N\] = \{).*?\};", lambda m: m[1] + ", ".join(f'"{p[0]}"' for p in P) + "};", h)
h = re.sub(r"(MEME_OWNER\[MEME_N\] = \{)[\d, ]+\}", lambda m: m[1] + ", ".join(p[1] for p in P) + "}", h)
Path(sys.argv[2]).write_text(h)
print(len(P), [p[:2] for p in P])

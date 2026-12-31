#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""New pictures for pages that are in memes.h already; order and owners stay.  replace_memes.py IN.h OUT.h picture.png ...   (A-the-grin.png is THE GRIN)"""
import re, sys
from pathlib import Path
from PIL import Image
h = Path(sys.argv[1]).read_text()
names = re.findall(r'"([^"]+)"', re.search(r"MEME_NAME\[MEME_N\] = \{(.*?)\};", h)[1])
k = "MEMES[MEME_N][7200] = {\n"; a = h.index(k) + len(k); z = h.index("\n};", a); R = h[a:z].split("\n")
assert len(R) == len(names)
for x in sys.argv[3:]:
    im = Image.open(x).convert("L"); assert im.size == (240, 240)
    b = bytearray(7200)
    for i, v in enumerate(im.tobytes()):
        if v < 128: b[i >> 3] |= 1 << (i & 7)
    R[names.index(Path(x).stem[2:].upper().replace("-", " "))] = "    {" + ",".join(map(str, b)) + "},"
Path(sys.argv[2]).write_text(h[:a] + "\n".join(R) + h[z:])

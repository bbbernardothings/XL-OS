#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copies SLOOP and cuts it down to the XL OS bank (bank.py):  trim_sloop.py SLOOP_DIR RAW_SAMPLES_H OUT_DIR
SLOOP_DIR: github.com/isod89/sloop-fm1 at bac9c05 after `python3 tools/build_preview.py` (and chip_size.py --generate, for an FM-1 build). RAW_SAMPLES_H: slice 9's
raw_samples.h (the BOW and PIPES recordings, 12 bit): stored here in SLOOP's own 4-bit format as two more sets."""
import re
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bank  # noqa: E402

src, raw_h, out = Path(sys.argv[1]).resolve(), Path(sys.argv[2]), Path(sys.argv[3]).resolve()
sys.path.insert(0, str(src / "tools"))
from sampleio import ima_encode  # noqa: E402

ENG = ["ANALOG", "DIGITAL", "PHASE", "LOFI", "SAMPLE", "FORMANT", "TRIO", "DRAWBAR", "GRAIN", "FM6", "PHYS", "NOISE"]
NX = 6                                                   # extra parameters a preset may carry (SLOOP: 4)
if out.exists():
    sys.exit(f"{out} exists: give a new folder")
shutil.copytree(src, out, ignore=shutil.ignore_patterns(".git", "genwav", "*.cache", "preview"))
fw, gen = out / "firmware/src", out / "build/gen"


def sub(path, old, new, count=1):
    s = path.read_text()
    if s.count(old) != count:
        sys.exit(f"{path.name}: {s.count(old)} of {old!r}, expected {count}")
    path.write_text(s.replace(old, new))


# ---- the recordings
h = (gen / "felucca_samples.h").read_text()
data = bytes(int(v) for v in re.search(r"SMP_DATA\[\d+\] = \{(.*?)\};", h, re.S)[1].split(",") if v.strip())
zones = [[int(v) for v in z.split(",")] for z in
         re.findall(r"^\s*\{([-\d, ]+)\}", re.search(r"SMP_ZONES\[\] = \{(.*?)\n\};", h, re.S)[1], re.M)]
sets = [(n, int(a), int(b)) for n, a, b in re.findall(r'\{"(\w+)", (\d+), (\d+)\}', h[h.index("SMP_SETS[]"):])]
nd, nz, ns = bytearray(), [], []
for name in bank.SETS:
    _, z0, n = next(s for s in sets if s[0] == name)
    ns.append((name, len(nz), n))
    for z in zones[z0:z0 + n]:
        nz.append([len(nd), *z[1:]])
        nd += data[z[0]:z[0] + (z[1] + 1) // 2]
r = raw_h.read_text()
raws = [bytes(int(v) for v in m.split(",")) for m in re.findall(r"RAW_\d\[\d+\] = \{([\d,]+)\}", r)]
info = [(int(c), [int(v) for v in land.split(",")]) for c, land in re.findall(r"\{RAW_\d, (\d+)u, \{([\d, ]+)\}\}", r)]
jump = int(re.search(r"RAW_JUMP (\d+)u", r)[1])
snr = []
for k, (b, (cycle, land)) in enumerate(zip(raws, info)):
    pcm = []
    for i in range(0, len(b), 3):
        for v in (b[i] | (b[i + 1] & 15) << 8, b[i + 1] >> 4 | b[i + 2] << 4):
            pcm.append((v - 4096 if v > 2047 else v) * 12)     # (12: below the 4-bit coder's top step)
    # cycle: source samples a period, Q8 / 65536 of slice 9's phase turn -> the recording's own pitch
    import math
    hz = 22050 / (cycle / 256)
    root16 = round((69 + 12 * math.log2(hz / 440)) * 16)
    code, (pred, idx) = ima_encode(pcm, min(land))
    if k % 2 == 0:
        ns.append((["BOW", "PIPES"][k // 2], len(nz), 2))
    nz.append([len(nd), len(pcm), min(land), jump, 32768, root16, pred, idx, *((0, 49) if k % 2 == 0 else (50, 127)), 1])
    nd += code
    snr.append((hz, root16 / 16))
print("recordings:", len(data), "->", len(nd), "bytes;", ", ".join(f"{a:.1f} Hz = note {b:.2f}" for a, b in snr))


# ---- the presets: SLOOP's tables read, ours written in their place
def split(s):                                            # top-level commas
    o, d, c = [], 0, ""
    for ch in s:
        d += ch in "({"
        d -= ch in ")}"
        if ch == "," and not d:
            o.append(c.strip())
            c = ""
        else:
            c += ch
    return [*o, c.strip()] if c.strip() else o


def nums(s):
    return [v if not re.fullmatch(r"-?\d+", v) else int(v) for v in split(s.strip()[1:-1])]


def parse(body):
    t = {}
    for row in split(re.sub(r"/\*.*?\*/", "", body, flags=re.S)):
        f = split(row[1:-1])
        p = dict(e=nums(f[1]), env=nums(f[2]), fenv=int(f[3]), mono=int(f[4]), fx=None, x={}, arp=None)
        for g in f[5:]:
            if g.startswith("FX("):
                p["fx"] = nums(g[2:])
            elif g.startswith("ARP("):
                p["arp"] = nums(g[3:])
            elif g.startswith(("XP(", ".x")):
                v = split(g[g.index("(" if g[0] == "X" else "{") + 1:-1])
                p["x"] = {a.split()[0]: int(b) for a, b in zip(v[::2], v[1::2])}
            else:
                sys.exit(f"{f[0]}: {g}")
        t[f[0].strip('"')] = p
    return t


def table(path, name):
    s = path.read_text()
    m = re.search(rf"static const preset_t {name}\[\] = \{{(.*?)\n\}};", s, re.S)
    return s, m


where = {e: (fw / f"eng_{e.lower()}.c", f"{e}_PRESETS") for e in ENG if e != "SAMPLE"}
(gen / "felucca_samples.h").write_text(h)
where["SAMPLE"] = (gen / "felucca_samples.h", "SMP_PRESET_TABLE")
theirs = {e: parse(table(*where[e])[1][1]) for e in ENG}
ours, order = {e: [] for e in ENG}, []
for cat, (kind, sounds) in enumerate(bank.BANK.items()):
    for s in sounds:
        p = {**theirs[s["engine"]][s["of"]]}
        p["e"] = [s.get("e", {}).get(i, v) for i, v in enumerate(p["e"])]
        for k in ("env", "fenv", "mono", "fx", "arp"):
            p[k] = s.get(k, p[k])
        p["x"] = {**p["x"], **s.get("x", {})}
        assert len(p["x"]) <= NX and len(s["name"]) <= 10, s["name"]
        assert all(q["name"] != s["name"] for *_, q in order), s["name"]
        ours[s["engine"]].append((s["name"], p))
        order.append((cat, ENG.index(s["engine"]), s))
for e in ENG:
    path, name = where[e]
    s, m = table(path, name)
    rows = []
    for n, p in ours[e]:
        row = f'"{n}", {{{", ".join(map(str, p["e"]))}}}, {{{", ".join(map(str, p["env"]))}}}, {p["fenv"]}, {p["mono"]}'
        if p["fx"]:
            row += f', FX({", ".join(map(str, p["fx"]))})'
        if p["arp"]:
            row += f', ARP({", ".join(map(str, p["arp"]))})'
        if p["x"]:
            row += f', XP({", ".join(f"{k} + 1, {v}" for k, v in p["x"].items())})'
        rows.append("    {" + row + "},")
    path.write_text(s[:m.start(1)] + "\n" + "\n".join(rows) + s[m.end(1):])
sub(fw / "core.h", "int8_t x[8]; ", f"int8_t x[{2 * NX}];")
sub(fw / "params.c", "for (i = 0; i + 1u < 8u; i += 2u) {\n        int32_t id = pr->x[i]", f"for (i = 0; i + 1u < {2 * NX}u; i += 2u) {{\n        int32_t id = pr->x[i]")

s = (gen / "felucca_samples.h").read_text()
s = re.sub(r"SMP_DATA\[\d+\] = \{.*?\};", lambda _: f"SMP_DATA[{len(nd)}] = {{{','.join(map(str, nd))}}};", s, count=1, flags=re.S)
s = re.sub(r"(SMP_ZONES\[\] = \{).*?(\n\};)", lambda m: m[1] + "\n" + "\n".join("    {" + ", ".join(map(str, z)) + "}," for z in nz) + m[2], s, count=1, flags=re.S)
s = re.sub(r"(SMP_SETS\[\] = \{).*?(\n\};)", lambda m: m[1] + "\n" + "\n".join(f'    {{"{a}", {b}, {c}}},' for a, b, c in ns) + m[2], s, count=1, flags=re.S)
s = re.sub(r"#define SMP_NSETS \d+", f"#define SMP_NSETS {len(ns)}", s)
names = ", ".join(f'"{a}"' for a, *_ in ns)
s = re.sub(r"(#define SMP_SET_NAMES_INIT ).*", lambda m: m[1] + names, s)
s = re.sub(r"(SMP_SET_NAMES\[\] = \{)[^}]*", lambda m: m[1] + names, s)
(gen / "felucca_samples.h").write_text(s)

# ---- the shared echo and room
s = (fw / "params.c").read_text()
for g, v in bank.GLOBALS.items():
    s, n = re.subn(rf"(\[{g}\] = P[DE]\(.*?, )\d+\)", rf"\g<1>{v})", s, count=1)
    assert n == 1, g
(fw / "params.c").write_text(s)

# ---- the bank in browsing order, by mood
u = (fw / "ui.c").read_text()
a, b = u.index("enum { BK_BASS"), u.index("};", u.index("} BANK[] = {")) + 2
kinds = ", ".join("BK_" + k.upper().replace(" ", "_") for k in bank.BANK)
rows = "\n".join(f'    {{{c}, {e}, "{q["name"]}"}},' for c, e, q in order)
short = ", ".join(f'"{k.replace(" ", "")[:4].upper()}"' for k in bank.BANK)       # (the screen has room for four letters)
bk = f"enum {{ {kinds} }};\nstatic const char *const BANK_KIND[] = {{{short}}};\nstatic const struct {{ uint8_t kind, e; const char *name; }} BANK[] = {{\n{rows}\n}};"
(out / "bank.h").write_text(bk + "\n")
(fw / "ui.c").write_text(u[:a] + bk + u[b:])
u = (fw / "ui.c").read_text()                              # the sounds the three parts start with
start = ", ".join(f"{{{ENG.index(e)}, {next(i for i, (n, _) in enumerate(ours[e]) if n == name)}}}" for e, name in bank.START)
u, n = re.subn(r"(TRK_DEF\[NPART\]\[2\] = \{).*?\};.*", lambda m: m[1] + start + "};", u, count=1)
assert n == 1
(fw / "ui.c").write_text(u)
print(len(order), "sounds:", ", ".join(f"{k} {len(v)}" for k, v in bank.BANK.items()))
kept = {(q["engine"], q["of"]) for *_, q in order}
print("not used from SLOOP:", ", ".join(n for e in ENG for n in theirs[e] if (e, n) not in kept))

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The DRUMS of XL OS: the place to tune them.  xl_drums.py  writes xl_drums.h beside it.
Each is one of SLOOP's synthesised kits (isod89), its 16 sounds tuned and cut or stretched, the knobs as it starts, and a
beat. A beat is a line a sound, a character a sixteenth: . rest, o ghost, x hit, X accent; spaces and | are for the eye.
Up to 32 steps, any length (28: two bars of 7/8)."""
from pathlib import Path

KITS = ("808 909 606 80S VINTAGE TRAP DRILL BOOMBAP LO-FI PHONK HOUSE D.HOUSE TECHNO MINIMAL ELECTRO DISCO GARAGE JUNGLE DUBSTEP "
        "DEMBOW AMAPIANO AFRO LATIN TRIBAL SYNTHWV CHIP ARCADE GLITCH INDUSTR HYPER AMBIENT JAZZ").split()
LANES = "KICK KICK2 SNARE CLAP HAT OPEN PEDAL RIM SNARE2 TOML TOMH CRASH RIDE SHAKER CONGA BELL".split()   # the white keys, F3 up

# name, kit, BPM, swing % (50 straight .. 75), knobs (AGE 0..40, DREAD, SALT, VIBES 0..99), SPACE 0..22, echo 0..127,
# {sound: (semitones -8..7, length -4..3)}, the beat
DRUMS = [
    ("MOTORIK", "VINTAGE", 148, 50, (4, 0, 0, 0), 4, 0, {"KICK": (-2, 1), "SNARE": (-2, 0)}, """
        KICK   X.x...x.X.x...x. X.x...x.X.x...x.
        SNARE  ....X.......X... ....X.......X.oo
        HAT    x.o.x.o.x.o.x.o. x.o.x.o.x.o.x...
        OPEN   ................ ..............x."""),
    ("DUSTY BREAK", "BOOMBAP", 84, 59, (9, 0, 28, 0), 3, 0, {"KICK": (-1, 0), "SNARE": (-2, 0), "HAT": (-2, -1)}, """
        KICK   X......x..x..... X......x..x..o..
        SNARE  ....X..o.o..X... ....X..o.o..X..o
        HAT    x.x.x.x.x.x.x.xo x.x.x.x.x.x.x...
        OPEN   ................ ..............x."""),
    ("LAST TRAIN", "LO-FI", 72, 62, (13, 12, 35, 10), 9, 26, {"SNARE": (-3, 1), "RIM": (-4, 0)}, """
        KICK   X.....x...x..... X.....x....x.x..
        SNARE  ....X.......X... ....X.......X...
        RIM    ..........o..... .......o......x.
        HAT    x.xox.x.x.xox.x. x.xox.x.x.x.xoo.
        SHAKER ..o...o...o...o. ..o...o...o...o."""),
    ("BREAKNECK", "JUNGLE", 164, 52, (0, 0, 8, 25), 3, 0, {"KICK": (0, -1), "SNARE": (1, 0)}, """
        KICK   X.X.......xx.... X.X.......X.....
        SNARE  ....X..o.o..X..o .o..X..o.o....X.
        RIDE   x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x.
        CRASH  ................ ..........x....."""),
    ("PAPER JAM", "GLITCH", 126, 50, (0, 0, 10, 45), 5, 20, {"BELL": (-5, -2), "TOMH": (5, -2)}, """
        KICK   X.....x...X...x. X..x......x.X...
        SNARE  ....X.....o..... ....X.......X..o
        HAT    x.xx.x..x.xxx.x. .x.xx.x.xx..x.xx
        RIM    ..o..x.o....o.x. ...x.o..o.x...oo
        TOMH   .........x...... ...............x
        BELL   .............o.. .......o........"""),
    ("NERVOUS TIC", "MINIMAL", 138, 55, (0, 0, 0, 30), 6, 24, {"KICK": (2, -1), "SNARE2": (4, -2), "CONGA": (5, -2)}, """
        KICK   X....x....x.... X....x.x......x
        SNARE2 ...X......X.... ...X.....oX..oo
        HAT    xoxxoxxoxxoxxox xoxxoxxoxxoxxxx
        CONGA  .o...o.x....o.. .o..x....o.x...
        RIM    ........x...... ..x.........x.."""),
    ("SORTING OFFICE", "ELECTRO", 112, 50, (0, 0, 0, 12), 4, 18, {"KICK": (-2, 0), "BELL": (3, -2)}, """
        KICK   X.....x...X..... X..x..x...X.....
        SNARE  ....X.......X... ....X.......X..x
        HAT    x.xxx.xxx.xxx.xx x.xxx.xxx.xxx.xx
        CLAP   ................ ............x...
        BELL   ..x..x........x. ..x..x....x....."""),
    ("SLOW CLIMB", "TRIBAL", 76, 50, (3, 20, 0, 0), 14, 0, {"TOML": (-3, 1), "TOMH": (-3, 1), "KICK": (-2, 1)}, """
        KICK   X.......x....... X.......x...x...
        TOML   ..x.x..x..x.x.x. ..x.x..x..x.xxxX
        TOMH   ......x.......xo ......x...x.o.o.
        SNARE  ................ ............oxxX
        CRASH  X............... ................"""),
    ("SEVEN DEADLY", "80S", 132, 50, (0, 6, 0, 0), 7, 0, {"SNARE": (-2, 0)}, """
        KICK   X.....x...x... X.....x...x.x.
        SNARE  ....X.......X. ....X.......Xx
        HAT    x.x.x.x.x.x.x. x.x.x.x.x.x.x.
        TOML   .............. .........x.x..
        CRASH  x............. .............."""),
    ("FUNERAL MARCH", "INDUSTR", 58, 50, (10, 45, 12, 0), 12, 0, {"SNARE": (-3, 1), "RIDE": (-5, 1)}, """
        KICK   X.....x.x....... X..x..x.x.....x.
        SNARE  ........X....... ........X.....o.
        RIDE   x...x...x...x... x...x...x...x...
        TOML   ................ ............x.xX"""),
    ("BASEMENT DUB", "DUBSTEP", 70, 56, (8, 10, 6, 0), 8, 62, {"KICK": (-2, 1), "RIM": (-2, 0)}, """
        KICK   ........X....... ........X.....x.
        RIM    ........X..x.... ........X....x..
        HAT    x.x.x.xox.x.x.xo x.x.x.xox.x.x.x.
        OPEN   ................ ......x.........
        CONGA  ...o......o..... ...o.........o.."""),
    ("FIVE PAST TWO", "JAZZ", 62, 66, (5, 0, 14, 0), 6, 0, {"RIDE": (-1, 0), "SNARE": (-1, -1)}, """
        RIDE   X.xxX.xxX. X.xxX.xxX.
        PEDAL  ..x...x... ..x...x...
        KICK   x.....o... x....o....
        SNARE  ...o...... .o...o..xo"""),
    ("WARDANCE", "AFRO", 116, 50, (2, 0, 0, 0), 7, 16, {"CONGA": (-2, 0), "BELL": (-3, 0)}, """
        KICK   X.....x..... X.....x..x..
        BELL   x.x.xx.x.x.x x.x.xx.x.x.x
        SHAKER x.ox.ox.ox.o x.ox.ox.ox.o
        CONGA  ..xx....xx.. ..xx.x..xx.x
        TOML   ......x..... ......x...x."""),
    ("NIGHT BUS", "SYNTHWV", 98, 50, (5, 10, 0, 0), 9, 0, {"SNARE": (-2, 1)}, """
        KICK   X...x...X...x... X...x...X...x.x.
        SNARE  ....X.......X... ....X.......X...
        HAT    x.xox.xox.xox.xo x.xox.xox.xox.xo
        TOMH   ................ ..........x.x...
        TOML   ................ ..............xx"""),
    ("SEA FOG", "AMBIENT", 60, 50, (12, 0, 0, 20), 19, 40, {"KICK": (-3, 1)}, """
        KICK   X............... ......o.x.......
        RIDE   ......o......... ..o.........o...
        RIM    ...........o.... ..............o.
        SHAKER ....o.......o... ....o.......o..."""),
    ("8 BIT TANTRUM", "CHIP", 172, 50, (0, 0, 0, 40), 2, 0, {}, """
        KICK   X.x.X.x.X.xxX.x. X.x.X.x.XxxxX.x.
        SNARE  ....X.......X.x. ....X..x....XxXx
        HAT    x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x.
        BELL   ................ x..x..x........."""),
]

# how loud, 0..127 (100: as SLOOP has it): a kick just touches the limiter, so a drone under it is not pushed down
LEVEL = {"MOTORIK": 62, "DUSTY BREAK": 95, "LAST TRAIN": 84, "BREAKNECK": 95, "PAPER JAM": 86, "NERVOUS TIC": 62, "SORTING OFFICE": 74,
         "SLOW CLIMB": 60, "SEVEN DEADLY": 62, "FUNERAL MARCH": 92, "BASEMENT DUB": 94, "FIVE PAST TWO": 102, "WARDANCE": 60,
         "NIGHT BUS": 60, "SEA FOG": 74, "8 BIT TANTRUM": 60}


def main():
    rows, kits = [], []
    for name, kit, bpm, swing, k, space, echo, tweak, beat in DRUMS:
        r0, length = len(rows), 0
        for line in beat.strip().splitlines():
            lane, s = line.split(None, 1)
            s = s.replace(" ", "").replace("|", "")
            assert length in (0, len(s)) and len(s) <= 32 and not set(s) - set(".oxX"), (name, lane, s)
            length = len(s)
            # (decimal: the build takes some hex numbers for hardware addresses)
            v = [".oxX".index(c) for c in s]
            rows.append(f"    {{{LANES.index(lane):2}, {sum((x & 1) << i for i, x in enumerate(v))}u, "
                        f"{sum((x >> 1) << i for i, x in enumerate(v))}u}},")
        tw = []
        for lane in LANES:
            t, d = tweak.get(lane, (0, 0))
            assert -8 <= t <= 7 and -4 <= d <= 3
            tw.append((t + 8) << 4 | (d + 4))
        assert not set(tweak) - set(LANES) and 50 <= swing <= 75 and k[0] <= 40 and max(k) <= 99 and space <= 22 and len(name) <= 15
        kits.append(f'    {{"{name}", {KITS.index(kit)}, {bpm}, {swing}, {length}, {{{", ".join(map(str, k))}}}, {space}, {echo}, {LEVEL.get(name, 100)}, '
                    f"{r0}, {len(rows) - r0},\n     {{{', '.join(map(str, tw))}}}}},")
    (Path(__file__).resolve().parent / "xl_drums.h").write_text(
        "/* SPDX-License-Identifier: GPL-3.0-only */\n/* GENERATED by xl_drums.py: tune the drums there */\n#pragma once\n"
        "typedef struct { uint8_t lane; uint32_t b0, b1; } xl_row_t;   /* a bit a step: 0 rest, 1 ghost, 2 hit, 3 accent */\n"
        "typedef struct { const char *name; uint8_t kit, bpm, swing, len, k[4], space, echo, level, row, nrow;\n"
        "                 uint8_t tw[16]; } xl_kit_t;                  /* tw: a sound's tune + 8, length + 4 */\n"
        "static const xl_row_t XL_ROW[] = {\n" + "\n".join(rows) + "\n};\nstatic const xl_kit_t XL_KIT[] = {\n" + "\n".join(kits) +
        "\n};\n#define XL_NKIT (sizeof XL_KIT / sizeof XL_KIT[0])\n")
    print(len(DRUMS), "drums,", len(rows), "lines")


main()

# SPDX-License-Identifier: GPL-3.0-only
"""The XL OS sound bank: which SLOOP factory sounds stay, and how each is tuned for art rock, post rock, drone,
ambient, IDM, glitch and psych. trim_sloop.py reads this. Every entry starts from a SLOOP preset (or `of=`).

  S(name, engine, of=SLOOP name, e={slot: value}, env=(ATK, DEC, SUS, REL), fx=(DIST, CHORUS, DELAY, REVERB),
    x={track parameter: value} (at most 6 with the preset's own), arp=(MODE, RATE, OCT, GATE))
Left out = as SLOOP has it."""

SETS = ["PIANO", "FLUTE"]           # SLOOP's recordings that stay; then ours, 4-bit: BOW, PIPES
PIANO, FLUTE, BOW, PIPES = range(4)

# the echo and the room every sound shares: a dotted-eighth echo that repeats longer, a bigger, brighter room
GLOBALS = {"G_DTIME": 6, "G_DFDBK": 74, "G_RSIZE": 112, "G_RDAMP": 48}

START = [("ANALOG", "SUB BASS"), ("DIGITAL", "RHODES"), ("SAMPLE", "LOFI FLUTE")]   # the three parts at power-on


def S(name, engine, of=None, **k):
    return dict(name=name, engine=engine, of=of or name, **k)


PHASER = {"P_ITYPE": 6, "P_IA": 34, "P_IB": 100, "P_IC": 70}


def crush(bits, rate, mix=127):
    return {"P_ITYPE": 5, "P_IA": bits, "P_IB": rate, "P_IMIX": mix}


BANK = {
    "Ambient": [
        S("WARM PAD", "ANALOG", env=(82, 90, 118, 108), fx=(0, 55, 35, 85)),
        S("DARK STR", "ANALOG", e={4: 42}, env=(74, 90, 120, 104), fx=(0, 50, 30, 90)),
        S("ATMOS PAD", "ANALOG", env=(94, 100, 120, 112), fx=(0, 60, 45, 100)),
        S("SINE PAD", "ANALOG", env=(86, 90, 118, 108), fx=(0, 60, 40, 95)),
        S("SAW PAD", "TRIO", e={5: 62}, env=(72, 90, 115, 102), fx=(0, 45, 30, 85)),
        S("GLASS PAD", "DIGITAL", env=(70, 92, 112, 106), fx=(0, 50, 45, 90)),
        S("SOFT PAD", "FM6", fx=(0, 60, 45, 95)),
        S("CZ STRING", "PHASE", env=(64, 90, 108, 96), fx=(0, 55, 30, 85)),
        S("CHOIR AAH", "FORMANT", env=(88, 90, 115, 106), fx=(0, 60, 30, 95)),
        S("SOUL OOH", "FORMANT", env=(80, 90, 115, 104), fx=(0, 60, 30, 95)),
        S("VOX PAD", "FORMANT", env=(86, 90, 118, 106), fx=(0, 60, 35, 95)),
        S("LOFI CLOUD", "GRAIN", e={0: PIANO}, fx=(0, 45, 40, 90)),
        S("SHIMMER", "GRAIN", e={0: PIANO}, fx=(0, 40, 50, 105)),
        S("PNO FREEZE", "GRAIN", e={0: PIANO}, fx=(0, 30, 35, 95)),
        S("FLUTE DUST", "GRAIN", e={0: FLUTE}, fx=(0, 30, 40, 95)),
        S("GLASS BOWL", "PHYS", fx=(0, 30, 35, 95)),
        S("BOWED MTL", "PHYS", fx=(0, 40, 35, 90)),
        S("WIND", "NOISE", fx=(0, 30, 30, 95)),
        S("OCEAN", "NOISE", fx=(0, 20, 0, 85)),
    ],
    "Drone": [                      # SLOOP's cloud engine on two recordings, and the long physical ones
        S("BOW CLOUD", "GRAIN", of="STR CLOUD", e={0: BOW, 7: 96}, fx=(0, 30, 30, 90)),
        S("BOW DRONE", "GRAIN", of="DRONE", e={0: BOW, 4: 0, 7: 78}, fx=(12, 20, 15, 85)),
        S("PIPE HAZE", "GRAIN", of="VIBE HAZE", e={0: PIPES}, fx=(0, 35, 35, 90)),
        S("PIPE SHIMR", "GRAIN", of="SHIMMER", e={0: PIPES}, fx=(0, 40, 45, 105)),
        S("CELLO BOW", "PHYS", env=(70, 90, 127, 92), fx=(0, 20, 25, 85)),
        S("TANPURA", "PHYS", fx=(0, 15, 25, 80)),
        S("CHAPEL", "DRAWBAR", env=(52, 64, 127, 88), fx=(0, 20, 0, 95)),
        S("REESE PAD", "ANALOG", of="REESE", e={4: 46, 5: 12}, env=(70, 90, 122, 100), fx=(14, 40, 20, 75),
          x={"P_TRANS": -12, "P_LRATE": 14, "P_LD_FLT": 14}),
    ],
    "Post rock": [
        S("STEEL GTR", "PHYS", fx=(0, 15, 55, 70)),
        S("TREM GTR", "PHYS", of="STEEL GTR", e={3: 96, 5: 124}, env=(0, 100, 127, 60), fx=(30, 25, 60, 100),
          arp=(6, 3, 1, 110)),          # REPEAT at 1/32: hold a chord, it keeps picking
        S("SWELL GTR", "PHYS", of="STEEL GTR", e={3: 112}, env=(74, 100, 127, 92), fx=(18, 35, 70, 105)),
        S("FUZZ GTR", "PHYS", of="STEEL GTR", e={2: 70, 3: 110}, env=(0, 100, 127, 70), fx=(0, 15, 45, 75),
          x={"P_ITYPE": 4, "P_IA": 88, "P_IB": 78, "P_IC": 118}),
        S("MUTED GTR", "PHYS", fx=(0, 10, 80, 60)),
        S("NYLON GTR", "PHYS", fx=(0, 10, 40, 65)),
        # three pianos from one recording: the grand as it was recorded, in a hall;
        # a pub's, the strings below sped up (P_TRANS down, TUNE up), short, driven, two strings out of tune (CHORUS), dry; a tape's, the strings
        # above at a third of the speed, a soft attack, few bits, wow
        S("GRAND PNO", "SAMPLE", e={0: PIANO, 4: 127}, env=(0, 122, 0, 74), fx=(0, 0, 6, 78)),
        S("DUSTY PNO", "SAMPLE", e={0: PIANO, 1: 12, 2: 26, 4: 122, 6: 90}, env=(0, 84, 0, 38), fx=(8, 92, 0, 26),
          x={"P_TRANS": -12}),
        S("LOFI KEYS", "SAMPLE", e={0: PIANO, 1: -24, 2: 44, 4: 50, 6: 50}, env=(22, 116, 40, 78), fx=(0, 24, 52, 84),
          x={"P_TRANS": 24, "P_LD_PIT": 2, "P_LRATE": 52}),
        S("GLOCKEN", "DIGITAL", fx=(0, 0, 55, 80)),
        S("CELESTA", "DIGITAL", fx=(0, 15, 45, 75)),
        S("MUSIC BOX", "DIGITAL", fx=(0, 14, 50, 75)),
        S("TUBE BELL", "DIGITAL", fx=(0, 10, 40, 85)),
        S("PHYS HARP", "PHYS", fx=(0, 20, 45, 80)),
        S("VIBRA BAR", "PHYS", fx=(0, 25, 40, 75)),
        S("BELL TREE", "PHYS", fx=(0, 20, 50, 85)),
        S("BIG BELL", "PHYS", fx=(0, 10, 30, 95)),
        S("ENSEMBLE", "TRIO", env=(62, 90, 118, 94), fx=(0, 90, 25, 80)),
    ],
    "Psych": [
        S("RHODES", "DIGITAL", fx=(0, 20, 30, 50), x=PHASER),
        S("WURLI", "DIGITAL", fx=(18, 20, 28, 45)),
        S("CLAV", "DIGITAL", fx=(16, 10, 30, 30), x=PHASER),
        S("SOUL ORGAN", "DRAWBAR", fx=(0, 0, 15, 50)),
        S("DIRTY B3", "DRAWBAR", fx=(40, 0, 20, 45)),
        S("ROCK ORGAN", "DRAWBAR", fx=(30, 0, 15, 45)),
        S("LOFI FLUTE", "SAMPLE", e={0: FLUTE}, fx=(0, 24, 36, 60)),
        S("MELO FLUTE", "SAMPLE", of="LOFI FLUTE", e={0: FLUTE, 2: 26, 4: 86}, env=(8, 80, 120, 40), mono=0,
          fx=(0, 30, 24, 60), x={"P_LD_PIT": 2, "P_LRATE": 70, "P_LFADE": 0}),   # chords, wobbling tape
        S("SITAR", "PHYS", fx=(0, 15, 45, 70)),
        S("KOTO", "PHYS", fx=(0, 10, 50, 70)),
        S("HARMONICA", "FORMANT", fx=(16, 10, 40, 60)),
        S("PAN FLUTE", "ANALOG", fx=(0, 15, 50, 75)),
        S("SYNC LEAD", "TRIO", fx=(16, 15, 50, 45)),
        S("FUZZ LEAD", "ANALOG", of="FAT LEAD", fx=(0, 10, 50, 45),
          x={"P_ITYPE": 4, "P_IA": 74, "P_IB": 88, "P_IC": 84}),
        S("PWM LEAD", "ANALOG", fx=(0, 20, 50, 50)),
        S("80S POLY", "TRIO", fx=(0, 55, 36, 60)),
        S("SYN BRASS", "ANALOG", env=(24, 74, 100, 50), fx=(0, 30, 28, 55)),
        S("DUB CHORD", "TRIO", fx=(0, 15, 90, 60)),
    ],
    "IDM": [
        S("FM PLUCK", "DIGITAL", fx=(0, 10, 45, 45), x={"P_LWAVE": 4, "P_LRATE": 84, "P_LD_SHP": 30}),
        S("KALIMBA", "DIGITAL", fx=(0, 8, 45, 55)),
        S("THUMB PNO", "PHYS", fx=(0, 10, 45, 55)),
        S("MODAL BAR", "PHYS", fx=(0, 8, 45, 55)),
        S("WOOD BARS", "FM6", fx=(0, 0, 45, 50)),
        S("GLASS BELL", "FM6", fx=(0, 15, 50, 80)),
        S("STR PLUCK", "PHYS", fx=(0, 10, 50, 50)),
        S("RESO PLUCK", "PHASE", fx=(0, 10, 55, 50)),
        S("CZ RESO", "PHASE", fx=(8, 10, 45, 45), x={"P_LWAVE": 4, "P_LRATE": 80, "P_LD_SHP": 24}),
        S("SOFT KEYS", "PHASE", fx=(0, 45, 30, 50), x={"P_LD_PIT": 1, "P_LRATE": 34}),
        S("8BIT ARP", "LOFI", fx=(0, 0, 45, 35), arp=(4, 2, 3, 40)),
        S("WAVE LEAD", "LOFI", fx=(0, 15, 45, 45)),
        S("TABLA", "PHYS", fx=(0, 0, 35, 45)),
        S("MEMB TOMS", "PHYS", fx=(8, 0, 20, 50)),
    ],
    "Glitch": [
        S("STUT PIANO", "SAMPLE", of="DUSTY PNO", e={0: PIANO}, fx=(0, 10, 30, 55),
          x={"P_SLCR": 2, "P_SLPAT": 8, "P_SLRATE": 2}),
        S("GATE CHOIR", "FORMANT", of="CHOIR AAH", env=(20, 90, 115, 60), fx=(0, 40, 45, 70),
          x={"P_SLCR": 1, "P_SLPAT": 10, "P_SLRATE": 1}),
        S("GRAIN DUST", "GRAIN", of="LOFI CLOUD", e={0: PIANO, 2: 34, 3: 62, 5: 90, 6: 70, 7: 110},
          env=(0, 90, 120, 70), fx=(0, 20, 50, 60)),
        S("TAPE CHEW", "GRAIN", of="FLUTE DUST", e={0: FLUTE, 2: 52, 3: 70, 5: 70, 6: 48}, env=(4, 100, 127, 70),
          fx=(10, 20, 45, 65)),
        S("CRUSH KEYS", "DIGITAL", of="WURLI", fx=(0, 15, 40, 40), x=crush(46, 66)),
        S("ROBOT", "FORMANT", fx=(16, 10, 40, 35)),
        S("1BIT BEEP", "LOFI", fx=(0, 0, 45, 30)),
        S("NZ ARCADE", "NOISE", fx=(0, 0, 40, 35)),
        S("NZ METAL", "NOISE", fx=(0, 20, 45, 55)),
        S("BITCRUSH", "NOISE", fx=(0, 0, 40, 40)),
        S("RADIO", "NOISE", fx=(0, 10, 45, 55)),
        S("VINYL", "NOISE"),
        S("RISER", "NOISE", fx=(0, 20, 45, 80)),
    ],
    "Bass": [
        S("SUB BASS", "ANALOG"),
        S("MONO BASS", "ANALOG"),
        S("REESE", "ANALOG", fx=(10, 26, 0, 14)),
        S("ACID 303", "ANALOG", fx=(34, 0, 36, 20)),
        S("FAT BASS", "TRIO"),
        S("CZ BASS", "PHASE"),
        S("FM BASS", "DIGITAL"),
        S("BASS GTR", "DIGITAL", fx=(10, 0, 0, 10)),
        S("PLUCK BASS", "PHYS", fx=(8, 0, 0, 12)),
        S("FUZZ BASS", "ANALOG", of="SAW BASS", fx=(0, 0, 0, 10), x={"P_ITYPE": 4, "P_IA": 84, "P_IB": 74, "P_IC": 84}),
    ],
}

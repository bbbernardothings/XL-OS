#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Puts XL OS onto a trimmed SLOOP:  add_xlos.py TRIMMED_DIR SLICE9_DIR OUT_DIR
TRIMMED_DIR: what ../bank/trim_sloop.py made, after ../bank/level.sh. SLICE9_DIR: ../slice9 (memes.h, raw_samples.h). OUT_DIR
must not exist. Every change to a SLOOP file is below, one line each; the rest is new files (xl_*)."""
import re
import shutil
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
import xl_pack  # noqa: E402

src, s9, out = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve()
if out.exists():
    sys.exit(f"{out} exists: give a new folder")
shutil.copytree(src, out)
fw, gen = out / "firmware/src", out / "build/gen"
for f in here.iterdir():
    if f.suffix in (".c", ".h") and f.name != "xl_web.c":
        shutil.copy(f, fw / f.name)


def sub(name, old, new, count=1):
    p = fw / name
    s = p.read_text()
    if s.count(old) != count:
        sys.exit(f"{name}: {s.count(old)} of {old!r}, expected {count}")
    p.write_text(s.replace(old, new))


# ---- SLOOP's files
sub("fx.c", "#define DLY_LEN 65536u", '#include "xl_state.h"\n#define DLY_LEN 65536u')
sub("fx.c", "        x = dly_buf[(fx.dly_w - dl) & (DLY_LEN - 1u)];",                        # the echo rests while the big space
    "        x = xl_own ? 0 : dly_buf[(fx.dly_w - dl) & (DLY_LEN - 1u)];")               # has its memory
sub("fx.c", "        dly_buf[fx.dly_w & (DLY_LEN - 1u)] =\n", "        if (!xl_own) dly_buf[fx.dly_w & (DLY_LEN - 1u)] =\n")
sub("punch.c", "static void punch_process(int32_t *l, int32_t *r, uint32_t n)\n{\n",         # and so do the punch-ins
    "static void punch_process(int32_t *l, int32_t *r, uint32_t n)\n{\n    if (xl_own) { punch.req = punch.cur = -1; return; }\n")
sub("fx.c", "static void mix_block(int32_t *out, uint32_t n)\n", '#include "xl_audio.c"\nstatic void mix_block(int32_t *out, uint32_t n)\n')
sub("fx.c", "    events_block(n);\n", "    events_block(n);\n    xl_events(n);\n")
sub("fx.c", "    dust_process(mix_l, mix_r, n);\n", "    xl_mix(mix_l, mix_r, n);\n    dust_process(mix_l, mix_r, n);\n")
sub("fx.c", "    djf_process(mix_l, mix_r, n);\n    m1 =", "    djf_process(mix_l, mix_r, n);\n    xl_out(mix_l, mix_r, n);\n    m1 =")
sub("fx.c", "    djf_t *f = &tflt[TRK_DRUM];\n    int flt;\n", "    djf_t *f = &tflt[TRK_DRUM];\n    int flt;\n"           # the drums, apart from the big space
    "    int32_t *ml = xl_own == 1u ? xl_dl : mx->l, *mr = xl_own == 1u ? xl_dr : mx->r;\n"
    "    for (i = 0; xl_own == 1u && i < CTL; i++)\n        xl_dl[i] = xl_dr[i] = 0;\n")
sub("fx.c", "            mx->l[i] += dl[i];\n            mx->r[i] += dr[i];\n            mx->sr[i] += dv[i];", "            ml[i] += dl[i];\n            mr[i] += dr[i];\n            mx->sr[i] += dv[i];")
sub("fx.c", "slicer_drums(mx->l, mx->r, mx->sr, mx->sd, n);", "slicer_drums(ml, mr, mx->sr, mx->sd, n);")
sub("fx.c", "    click_render(mx->l, mx->r, n); ", "    click_render(ml, mr, n); ")
sub("seq.c", "static uint32_t layer_buttons(void) { return ", "static uint32_t layer_buttons(void) { return xl_on ? 0u : ")
sub("seq.c", "    uint32_t cur = fm1_in.notes, ch = cur ^ kb_prev, k, r;", "    uint32_t cur = xl_keys_now(fm1_in.notes), ch = cur ^ kb_prev, k, r;")
sub("seq.c", "    last_note = (uint8_t)note;\n    {   /* (2.6)", "    last_note = (uint8_t)note;\n    xl_loop_in(trk_index(t), note, vel);\n    {   /* (2.6)")
sub("seq.c", "static void input_off_now(track_t *t, uint32_t note)\n{\n", "static void input_off_now(track_t *t, uint32_t note)\n{\n    xl_loop_in(trk_index(t), note, 0);\n")
sub("seq.c", "        } else {\n            kb_nt[k][0] = (uint8_t)n;\n            kb_n[k] = 1;\n        }\n        mc = trk_midi_ch(sel);",   # chords from one key
    "        } else if (xl_on && !sel) {\n            kb_n[k] = (uint8_t)xl_keys_of(n, (uint32_t)((int32_t)n + t->p[P_TRANS]), kb_nt[k]);\n"
    "        } else {\n            kb_nt[k][0] = (uint8_t)n;\n            kb_n[k] = 1;\n        }\n        mc = trk_midi_ch(sel);")
sub("seq.c", "static void key_up(uint32_t k)\n{\n", "static int xl_shared(uint32_t k, uint32_t n)                /* a note of two chords sounds until both let go */\n{\n"
    "    uint32_t o, q;\n    for (o = 0; (xl_chord || xl_phills) && o < 27u; o++)\n        for (q = 0; o != k && kb_kind[o] == KS_NOTE && kb_trk[o] == kb_trk[k] && q < kb_n[o]; q++)\n"
    "            if (kb_nt[o][q] == n)\n                return 1;\n    return 0;\n}\nstatic void key_up(uint32_t k)\n{\n")
sub("seq.c", "            uint32_t n = kb_nt[k][i];\n            input_off(t, n);", "            uint32_t n = kb_nt[k][i];\n            if (xl_shared(k, n))\n                continue;\n            input_off(t, n);")
sub("voice.c", "            m.amp0 = v->env_out;\n            v->env_out = m.amp1;", "            m.amp1 = xl_on ? xl_amp((uint32_t)(t - trk), i, v->note, m.amp1) : m.amp1;\n            m.amp0 = v->env_out;\n            v->env_out = m.amp1;")
sub("fx.c", "    drums.a0 = TDRUM->att; ", "    drums.a0 = xl_att(TDRUM->att); ")
sub("fx.c", "    drums.a1 = 32767 - gain_next(TDRUM);", "    drums.a1 = xl_att(32767 - gain_next(TDRUM));")
sub("ui_draw.c", "    if (vis_shown()) {  ", "    if (0) {   /* (XL OS is behind HOME on HOME, not the visualiser: 8 KB of flash back) */\n    }\n    if (0 && vis_shown()) {")
sub("project.c", "    uint32_t p, i;\n    for (p = 0; p < NPART; p++)\n        for (i = 0; i < NVOICE; i++)\n            if (trk[p].v[i].active)",
    "    uint32_t p, i;\n    if (xl_sounding())\n        return 0;\n    for (p = 0; p < NPART; p++)\n        for (i = 0; i < NVOICE; i++)\n            if (trk[p].v[i].active)")
sub("main.c", "    sloop_splash(); ", "    xl_splash(); ")
s = (fw / "main.c").read_text()
a = s.index("        felucca_dbg.stage = 1;\n        ui_input();")
s = s[:a] + s[a:].replace("ui_input();", "xl_input();").replace("ui_leds();", "xl_leds();").replace("ui_draw();", "xl_draw();")
(fw / "main.c").write_text(s)
sub("felucca.c", '#include "ui_input.c"\n', '#include "ui_input.c"\n#include "xl_ui.c"\n')
# the five recorded drum kits lost their recordings to the space: SLOOP's synthesised ones only
sub("drums.c", "clamp(TDRUM->p[P_E0], 0, DRUM_KITS - 1)", "clamp(TDRUM->p[P_E0], DRUM_REC, DRUM_KITS - 1)")
sub("drums.c", "#define DRUM_KITS (DRUM_SYN + DSU_N)", "#define DRUM_REC 5\n#define DRUM_KITS (DRUM_SYN + DSU_N)")
# the beats made on the drums screen: the one sector of the 1 MB nobody uses (0xFB000), theirs to write
p = out / "firmware/hal/fm1_flash.h"
s = p.read_text()
old = "FL_IN(off, n, FL_USR4_LO, FL_USR4_HI))"
assert s.count(old) == 1 and "#define FL_USR4_HI      0x000FB000u" in s
p.write_text(s.replace(old, old[:-1] + " || FL_IN(off, n, 0x000FB000u, 0x000FC000u))"))
for f, k in (("ui_input.c", 1), ("ui_studio.c", 2)):
    sub(f, "clamp(TDRUM->p[P_E0] + s, 0, DRUM_KITS - 1)", "clamp((int32_t)drum_kit() + s, DRUM_REC, DRUM_KITS - 1)", k)

sub("voice.c", "clamp(song.g[G_BEND], 1, 12)) >> 1;", "clamp(song.g[G_BEND], 1, 12)) >> 1) + (!xl_on ? 0 : t == &trk[0] ? xl_wow : t == &trk[1] ? xl_doom_wow : 0);")   # KNOB 1 and the memes
sub("voice.c", "bendq = ((int32_t)", "bendq = (((int32_t)")
sub("fx.c", "int32_t c = t->p[P_CHOR] * 258, d = send_thr(t->p[P_DLY] * 258, thr_dly), r = send_thr(t->p[P_REV] * 258, thr_rev);",   # DOOMSCROLL's
    "int32_t more = t == &trk[1] && xl_on ? xl_doom_send : 0;\n        int32_t c = t->p[P_CHOR] * 258, d = send_thr(clamp(t->p[P_DLY] + more, 0, 127) * 258, thr_dly), r = send_thr(clamp(t->p[P_REV] + more, 0, 127) * 258, thr_rev);")
s = (fw / "voice.c").read_text()
(fw / "voice.c").write_text('#include "xl_state.h"\n' + s)

# ---- the pictures: slice 9's, packed
h = (s9 / "memes.h").read_text()


def rows(name):
    b = re.search(rf"{name}\[[^=]*= \{{(.*?)\n\}};", h, re.S)[1]
    return [bytes(int(v) for v in r.split(",") if v.strip()) for r in re.findall(r"\{([\d, \n]+)\}", b)]


memes, splash = rows("MEMES"), rows("SPLASH")
owner = re.search(r"MEME_OWNER\[MEME_N\] = \{([\d, ]+)\}", h)[1]
assert all(len(b) == 7200 for b in memes + splash) and len(owner.split(",")) == len(memes) and len(splash) == 2
c, total, t = ["/* GENERATED by add_xlos.py from slice 9's memes.h: 240 x 240, 1 bit a pixel, packed by xl_pack.py */\n#pragma once\n"], 0, {}
for k, b in [(f"XL_M{i}", b) for i, b in enumerate(memes)] + [(f"XL_SP{i}", b) for i, b in enumerate(splash)]:
    z = xl_pack.code(b, 240, 240)
    total += len(z)
    c.append(f"static const uint8_t {k}[{len(z)}] = {{{','.join(map(str, z))}}};\n")
c.append(f"#define XL_NMEME {len(memes)}u\nstatic const uint8_t XL_MEME_OWNER[XL_NMEME] = {{{owner}}};   /* 0 Phill, 1 Maty, 2 James, 3 everyone */\n")
# what each does to the sound, locked (xl_meme_fx.h); a new one without a line here gets the next in turn
MEME_FX = {"SWEET PHILL": "SHHH", "DARK ARTS": "ARTS", "CANT MISTAKEY": "SLEEP", "CALM NERVOUS SYSTEM": "BREATHE", "ADULT CHILD": "GROW",
           "SLOWING DOWN": "SLOW", "SHUT UP BRAIN": "SHUTUP", "MY NEUROSES": "LOOPS", "RULES IN MY HEAD": "HEAD", "WOUND AND KNIFE": "KNIFE",
           "ROCK UP YOUR HILL": "HILL", "NEW IDEA": "IDEAS", "THE FILE": "FILE", "CAT GUY": "PURR", "WHERE TO EAT": "BOUNCE", "MODEST COIN": "TOIL",
           "SPIACE": "DROP", "THE LAYERS": "LAYERS", "MHA HART": "HEART", "A LITTLE NOISE": "NOISE", "SCREAMING SOLDIER": "SCREAM",
           "THE SMOKE": "HAZE", "THE GRIN": "BACK", "FLOATING IN SPACE": "SPACE", "SHREK": "SWAMP", "STRAPPED IN": "PANIC"}
names = re.findall(r'"([^"]*)"', re.search(r"MEME_NAME\[MEME_N\] = \{(.*?)\};", h, re.S)[1])
assert len(names) == len(memes)
c.append("static const uint8_t XL_MEME_FX[XL_NMEME] = {" + ", ".join("MX_" + MEME_FX[n] if n in MEME_FX else f"{i}u % XL_NMFX" for i, n in enumerate(names)) + "};\n")
c.append("static const xl_art_t XL_MEME[XL_NMEME] = {" + ", ".join(f"{{XL_M{i}, 240, 240}}" for i in range(len(memes))) + "};\n")
c.append("static const xl_art_t XL_SPLASH[2] = {{XL_SP0, 240, 240}, {XL_SP1, 240, 240}};   /* GOT THE NOD, GOOD RUINS */\n")
(fw / "xl_memes.h").write_text("".join(c))

# ---- the recordings are in SLOOP's sample store already (BOW, PIPES): where a player may land, and the decoder there
g = (gen / "felucca_samples.h").read_text()
data = bytes(int(v) for v in re.search(r"SMP_DATA\[\d+\] = \{(.*?)\};", g, re.S)[1].split(",") if v.strip())
zones = [[int(v) for v in z.split(",")] for z in
         re.findall(r"^\s*\{([-\d, ]+)\}", re.search(r"SMP_ZONES\[\] = \{(.*?)\n\};", g, re.S)[1], re.M)]
z0 = [int(re.search(rf'"{n}", (\d+), 2', g)[1]) for n in ("BOW", "PIPES")]
raw = (s9 / "raw_samples.h").read_text()
info = [(int(a), [int(v) for v in b.split(",")]) for a, b in re.findall(r"\{RAW_\d, (\d+)u, \{([\d, ]+)\}\}", raw)]
jump = int(re.search(r"RAW_JUMP (\d+)u", raw)[1])
eng = (fw / "eng_sample.c").read_text()
step = [int(v) for v in re.search(r"IMA_STEP\[89\] = \{(.*?)\}", eng, re.S)[1].split(",") if v.strip()]
adj = [-1, -1, -1, -1, 2, 4, 6, 8]
c = [f"/* GENERATED by add_xlos.py: the takes for the two-player drones, in SLOOP's sample data. cycle: samples a period, Q8 */\n#pragma once\n"
     f"#define XL_TAKE_JUMP {jump}u\n#define XL_TAKE_LEN {min(zones[z + i][1] for z in z0 for i in (0, 1))}u\n#define XL_NTAKE 2u\n"
     "typedef struct { uint32_t off, cycle; uint16_t land[8]; int16_t pred[8]; uint8_t idx[8]; } xl_take_t;\n"
     "static const xl_take_t XL_TAKE[XL_NTAKE][2] = {\n"]
for k, (cycle, land) in enumerate(info):
    off, n = zones[z0[k // 2] + k % 2][:2]
    pred = idx = 0
    st = {}
    for i in range(n):
        if i in land:
            st[i] = pred, idx
        code = data[off + (i >> 1)] >> (4 if i & 1 else 0) & 15
        vd = (step[idx] >> 3) + sum(step[idx] >> s for b, s in ((4, 0), (2, 1), (1, 2)) if code & b)
        pred = max(-32768, min(32767, pred - vd if code & 8 else pred + vd))
        idx = max(0, min(88, idx + adj[code & 7]))
    j = lambda f: "{" + ", ".join(str(f(v)) for v in land) + "}"   # noqa: E731
    c.append(f"    {'{' if k % 2 == 0 else ' '}{{{off}, {cycle}, {j(lambda v: v)}, {j(lambda v: st[v][0])}, {j(lambda v: st[v][1])}}}{'}' if k % 2 else ''},\n")
c.append("};\n")
(fw / "xl_takes.h").write_text("".join(c))
print(f"XL OS added to {out}: pictures {172800} -> {total} bytes, recordings shared with the sampler")

# the buttons stay lit when idle, as on the FM-1's own firmware (REC's is red, PLAY's green: below), what is on brighter.
# SLOOP's backlight is a pulse the key scan waits for, too faint to see a colour by and too dear to make longer; here a button is
# lit for whole columns in 1 frame of 8, 4 or 2 (LOW, MID, HIGH; ~910 frames a second, the columns in turn), which costs nothing.
# fm1_led_bg_ns 0xFF00 + n: 1 frame of n. MENU > LIGHTS starts at MID, kept in flash as level ^ 2: the 0 saved so far is MID
sub("panel.c", "static uint8_t lights_lvl, lights_keys;", "static uint8_t lights_lvl = LIGHTS_MID, lights_keys;")
sub("panel.c", "return (uint32_t)lights_lvl | ", "return (uint32_t)((lights_lvl % LIGHTS_N) ^ LIGHTS_MID) | ")
sub("panel.c", "((w & 15u) < LIGHTS_N ? (w & 15u) : LIGHTS_OFF)", "((w & 15u) < LIGHTS_N ? (w & 15u) ^ LIGHTS_MID : LIGHTS_MID)")
sub("panel.c", "LIGHTS_NS[LIGHTS_N] = {0u, 500u, 1000u, 2000u};", "LIGHTS_NS[LIGHTS_N] = {0u, 0xFF08u, 0xFF04u, 0xFF02u};")
p = out / "firmware/hal/fm1_input.h"
s = p.read_text()
for old, new in (("tb = b ? FM1__NS_T(fm1_led_bg_ns) : 0u;", "tb = b && fm1_led_bg_ns < 0xFF00u ? FM1__NS_T(fm1_led_bg_ns) : 0u;"),
                 ("    fm1__led_lines(fm1_led[n]);\n", "    fm1__led_lines(fm1_led[n] | (fm1_led_bg_ns > 0xFF00u && ((fm1_in.frames + n) & (fm1_led_bg_ns - 0xFF01u)) == 0u ? fm1_led_bg[n] : 0u));\n")):
    assert s.count(old) == 1, old
    s = s.replace(old, new)
p.write_text(s)
# PLAY (matrix id 12) has two LEDs: the one at its key is red, the green one sits where no key is, at column 8, row PA9 (found on the
# hardware by Felucca, ui_input.c LED_PLAY_GREEN). SLOOP only knows the red one; the FM-1's own firmware shows green. Green here, always
sub("ui_input.c", "                if (FM1_KEYMAP[r][p] == (int8_t)id)\n                    led_pos[id] = (uint8_t)((p << 3) | r);\n    }\n",
    "                if (FM1_KEYMAP[r][p] == (int8_t)id)\n                    led_pos[id] = (uint8_t)((p << 3) | r);\n    }\n    led_pos[12] = (8u << 3) | 1u;                  /* PLAY: its green LED */\n")
s = p.read_text()
old = "static void fm1_led_key(uint32_t id, int on)\n{\n    uint32_t p, r;\n"
assert s.count(old) == 1
p.write_text(s.replace(old, old + "    if (id == 12u) {                               /* PLAY: its green LED */\n        fm1_led[8] = (uint8_t)(on ? fm1_led[8] | 2u : fm1_led[8] & ~2u);\n        return;\n    }\n"))

# macOS 13 to 15 show no audio input while MIDI is USB interface 1, between audio control and audio streaming (SLOOP 2.7.2's order in
# the AC collection does not help there): the audio streaming interface goes first and MIDI last, as Felucca 1.8.3 does (78ad72c,
# its issue #67). bcdDevice +0.80, as there, so a computer that has seen the old layout reads the new one. The update loader (no audio) keeps its bytes
p = fw / "usb.c"
s = p.read_text()
a = s.index("    9, 4, 1, 0, 2, 1, 3, 0, 0,\n")
b = s.index("#if FELUCCA_UAC\n    9, 4, UAC_AS_IF, 0, 0, 1, 2, 0, 0,")
c = s.index("#if FELUCCA_CDC\n    8, 0x0B, CDC_IF, 2, 2, 2, 1, 0,")
s = s[:a] + s[b:c] + s[a:b].replace("9, 4, 1, 0, 2, 1, 3, 0, 0,", "9, 4, 1 + FELUCCA_UAC, 0, 2, 1, 3, 0, 0,   /* MIDI streaming: the last of the audio function */") + s[c:]
p.write_text(s)
sub("usb.c", "#define UAC_AS_IF 2u", "#define UAC_AS_IF 1u")
sub("usb.c", "31, 0, 2, UAC_AS_IF, 1,", "31, 0, 2, UAC_AS_IF, 2,")
sub("usb.c", "#define UAC_BCD_AS (0x08 * FELUCCA_UAC)", "#define UAC_BCD_AS (0x88 * FELUCCA_UAC)")
sub("usb.c", "/* IF2 audio streaming, alt 0: no bandwidth */", "/* IF1 audio streaming, alt 0: no bandwidth */")
sub("usb.c", "/* interfaces: 0 audio control, 1 MIDI streaming, 2 audio streaming (FELUCCA_UAC), then CDC's two.", "/* interfaces: 0 audio control, 1 audio streaming (FELUCCA_UAC), 2 MIDI streaming (1 without audio), then CDC's two.")
p = out / "tests/uac_test.c"                           # SLOOP's test of it: the new order and version, and that order checked
s = p.read_text()
for old, new in (("(dv[12] & 0xF0u) == (RATES", "(dv[12] & 0x70u) == (RATES"),
                 ("(dv[12] & 0x0Eu) == 0x08u);", "(dv[12] & 0x8Eu) == 0x88u);"),
                 ("    check(\"AC collection: the MIDI", "    check(\"interfaces: audio control 0, audio streaming 1, MIDI 2 (macOS 13 to 15)\", if_sub[0] == 1 && if_sub[1] == 2 && if_sub[2] == 3 &&\n"
                  "          coll[0] == 1 && coll[1] == 2 && UAC_AS_IF == 1u);\n    check(\"AC collection: the MIDI")):
    assert s.count(old) == 1, old
    s = s.replace(old, new)
p.write_text(s)

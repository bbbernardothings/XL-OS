/* SPDX-License-Identifier: GPL-3.0-only */
/* The whole XL OS firmware (SLOOP's sound, its real screens and buttons, and XL OS on top) as WebAssembly for a page: the
 * panel, the screen and the flash are stood in for, as in SLOOP's tests/ui_pages_test.c, which this follows. The page
 * calls step() for 32 frames of sound; every 22nd (~16 ms) the main loop's pass runs. Saving does nothing here. */
#include <stdint.h>
#include <string.h>
#define X(n) __attribute__((export_name(n)))
#define FELUCCA_ARRANGER 1
#define FELUCCA_ICONS 1
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "XL OS"
#endif
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "felucca_tables.h"
static uint8_t user_flash[4][0x14000];
#define SMP_USER_XIP(k) (user_flash[(k) & 3u])
static struct { volatile uint32_t notes, buttons; } fm1_in;
static volatile uint32_t fm1_remote_btn;
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
#include "core.h"
#include "engines.c"
#include "drums.c"
#include "params.c"
#include "voice.c"
#include "slicer.c"
#include "cpu1.h"
static int cpu1_run(cpu1_job_t fn, uint32_t arg) { (void)fn; (void)arg; return 0; }
static int cpu1_wait(void) { return 0; }
static int cpu1_on(void) { return 0; }
static uint32_t cpu1_ticks(void) { return 0; }
static uint32_t cpu1_state(void) { return 0; }
#include "fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "usb.c"
#include "midi_uart.c"
#include "arranger.c"
#include "seq.c"

static uint16_t screen[240 * 240];
static uint32_t screen_n;
static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t i, j;
    for (j = 0; j < h && y + j < 240u; j++)
        for (i = 0; i < w && x + i < 240u; i++)
            screen[(y + j) * 240u + x + i] = p[j * w + i];
    screen_n++;
}
#include "gfx.c"
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            screen[j * 240u + i] = swap16(c);
    screen_n++;
}
static int32_t encs[7];
static uint32_t fm1_ticks(void) { return fm1_ms * 1000u * 24u; }
#define FM1_TICKS_PER_US 24u
static int32_t fm1_enc_take(uint32_t e) { int32_t s = encs[e]; encs[e] = 0; return s; }
static uint8_t fm1_led[16], fm1_led_dim[16], fm1_led_bg[16];
static volatile uint16_t fm1_led_bg_ns;
#define FM1_NCOL 16u
static const int8_t FM1_KEYMAP[5][16];
static uint32_t led_on[2];
static void fm1_led_key(uint32_t id, int on) { if (on) led_on[id >> 5 & 1u] |= 1u << (id & 31u); else led_on[id >> 5 & 1u] &= ~(1u << (id & 31u)); }
static uint32_t edges_btn, edges_key;
static uint32_t fm1_input_edges(int x) { uint32_t e = edges_btn; (void)x; edges_btn = 0; return e; }
static uint32_t fm1_input_note_edges(void) { uint32_t e = edges_key; edges_key = 0; return e; }
static void fm1_wdt_feed(void) { fm1_ms++; }              /* (SLOOP's PANEL setup waits in a loop: its clock must run) */
static int32_t fm1_adc_read(int c) { (void)c; return -1; }
static struct { uint32_t magic, stage, page, home, ui_frames; } felucca_dbg;
#define SCOPE_N 512u
static int16_t scope_buf[SCOPE_N], scope_bufr[SCOPE_N];
static uint32_t scope_w;
#include "panel.c"
#include "ui.c"
static int project_used(uint32_t i) { (void)i; return 0; }
static void project_save(uint32_t i) { (void)i; ui_message("NOT ON THE PAGE"); }
static void project_load(uint32_t i) { (void)i; }
static void project_erase(uint32_t i) { (void)i; }
static void arrangement_save(void) {}
static uint32_t arrangement_ready(void) { return 0; }
static void arrangement_apply(uint32_t s) { (void)s; }
static uint32_t section_bars(uint32_t s) { (void)s; return 1u; }
static void song_backup(void) {}
static void song_restore(void) {}
static void section_store(uint32_t s) { (void)s; }
static void section_load(uint32_t s) { (void)s; }
static int up_used(uint32_t k) { (void)k; return 0; }
static int up_load(uint32_t k) { (void)k; return 1; }
static int up_load_to(track_t *t, uint32_t k) { (void)t; (void)k; return 1; }
static int up_arp_of(uint32_t k, int16_t *a) { (void)k; (void)a; return 0; }
static uint32_t up_count(void) { return 0; }
static uint32_t up_nth(uint32_t n) { return n; }
static uint32_t up_rank(uint32_t s) { return s; }
static void up_name(uint32_t k, char *b) { (void)k; b[0] = 0; }
static void up_slot_label(char *b, uint32_t k) { fmt_int(b, (int32_t)k + 1); }
static void up_ui(uint32_t op, uint32_t k) { (void)op; (void)k; }
static void settings_save(void) {}
static int audio_quiet(void);
#include "ui_song.c"
#include "ui_studio.c"
#include "icons.c"
#include "ui_draw.c"
#include "ui_vis.c"
#include "ui_layers.c"
#include "ui_menu.c"
#include "ui_input.c"
#include "xl_ui.c"
static int st_read(uint32_t off, void *dst, uint32_t n) { (void)off, (void)dst, (void)n; return -1; }
static int st_erase(uint32_t off) { (void)off; return -1; }
static int st_prog(uint32_t off, const void *src, uint32_t n) { (void)off, (void)src, (void)n; return -1; }
#include "storage.c"
static int audio_quiet(void)                         /* (as project.c's, which is not here) */
{
    uint32_t p, i;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++)
            if (trk[p].v[i].active)
                return 0;
    return !xl_sounding();
}

static int32_t blk[CTL * 2];
static float out[CTL * 2];
static uint32_t nblk, samples;

X("boot") void w_boot(uint32_t ed)                   /* as main.c: felucca_init and the splash */
{
    uint32_t i, k;
    memset(user_flash, 0xFF, sizeof user_flash);
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.g[G_SYNC] = 0;
    song.master_q12 = 4096;
    dsu_defaults();
    fm6_init();
    knob_accel_off = 1;                               /* (a drag is exact: no speeding up) */
    palette_set(0);
    panel_init();
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_COUNT; i++)
            trk[k].p[i] = TP[i].def;
        steps_clear(&trk[k]);
        if (k < NPART) {
            set_engine_of(&trk[k], TRK_DEF[k][0]);
            apply_preset_to(&trk[k], TRK_DEF[k][1]);
        }
    }
    TDRUM->p[P_E0] = DRUM_REC;
    xl_ed = (uint8_t)(ed % 3u);
    fm1_ms = 1;
    xl_splash();
}
X("step") float *w_step(void)                         /* 32 frames; the UI passes between */
{
    uint32_t i;
    mix_block(blk, CTL);
    for (i = 0; i < CTL * 2; i++)
        out[i] = (float)clamp(blk[i], -32768, 32767) / 32768.0f;
    for (i = 1; i < CTL; i += 2u) {
        scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];
        scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
    }
    samples += CTL;
    fm1_ms += samples / 441u * 10u;
    samples %= 441u;
    if (fm1_ms > 1000u && !(nblk++ % 11u)) {          /* (the splash stays a moment; main.c reads the panel at ~125 Hz here) */
        xl_input();
        if (!(nblk % 22u < 11u))
            return out;
        xl_leds();
        xl_draw();
    }
    return out;
}
X("key") void w_key(uint32_t k, uint32_t on)
{
    if (on) fm1_in.notes |= 1u << k, edges_key |= 1u << k;
    else fm1_in.notes &= ~(1u << k);
}
X("btn") void w_btn(uint32_t b, uint32_t on)          /* b: panel.c's B_* (FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+) */
{
    uint32_t m = 1u << panel.btn[b % NB];
    if (on) fm1_in.buttons |= m, edges_btn |= m;
    else fm1_in.buttons &= ~m;
}
X("enc") void w_enc(uint32_t e, int32_t n) { encs[panel.enc[e % NE]] += n * panel.dir[e % NE]; }   /* SELECT ALGORITHM PRESETS K1..K4 */
X("screen") uint16_t *w_screen(void) { return screen; }
X("screen_n") uint32_t w_screen_n(void) { return screen_n; }
X("snd_n") uint32_t w_snd_n(void) { return XL_NSND; }
X("snd_name") const char *w_snd_name(uint32_t i) { return xl_name(i % XL_NSND); }
X("snd_kind") uint32_t w_snd_kind(uint32_t i) { i %= XL_NSND; return xl_ok(i) ? xl_kind(i) : 8u; }   /* 8: an empty sample slot */
X("pick") void w_pick(uint32_t i)                     /* the page's list: as if ALGORITHM had stopped there */
{
    if (!xl_on) xl_enter();
    xl_choose(i % XL_NSND);
    xl.pick_t = fm1_ms - 200u;
    xl.zine = 0;
    xl.touch_t = fm1_ms;
}
X("name") const char *w_name(uint32_t k) { return k < 4u ? ED->knob[k] : k == 4u ? "SPACE" : k == 5u ? ED->title : k == 6u ? ED->grass : ED->who; }
X("text") const char *w_text(uint32_t k) { static char b[12]; if (k == 4u) xl_space_text(b); else fmt_int(b, xl.kv[k & 3u]); return b; }
X("get") int32_t w_get(uint32_t i)
{
    switch (i) {
    case 0: case 1: case 2: case 3: return xl.kv[i];
    case 4: return xl.space;
    case 5: return (int32_t)xl.latch;
    case 6: return xl_doom;
    case 7: return xl.frozen;
    case 8: return xl.zine != 0u;
    case 9: return xl.grass;
    case 10: return xl_on;
    case 11: return xl_front ? xl_roll : xl.hold;
    case 12: return (int32_t)xl_cur();
    case 13: return xl_ed;
    case 14: return (int32_t)led_on[0];
    case 15: return (int32_t)xl_note(0);
    case 16: return xl_own;
    case 17: return (int32_t)xl.pick;
    case 18: return lim_dac.g;
    case 19: return xl_phills;
    case 20: return xl_beat;
    case 21: return xl_front;
    case 22: return xl_bpm;
    case 23: return (int32_t)(led_on[0] >> 14 | led_on[1] << 18);   /* the keys' lights */
    case 24: return xl.ped;
    case 25: return xl_mon;
    case 26: return xl_arp;
    case 27: return xl_lp;
    case 28: return xl_steps ? 1 + xl.page : 0;
    case 29: return xl.lock;
    case 30: return xl_mood;
    case 31: return xl_chord;
    default: return (int32_t)fm1_ms;
    }
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS on SLOOP: what its parts share, ahead of fx.c and seq.c. */
#pragma once
static volatile uint8_t xl_on = 1;                   /* 1: XL OS has the panel; 0: SLOOP's studio */
static volatile uint8_t xl_own;                      /* who has the echo's and the punch-ins' memory: 0 SLOOP, 1 the big space,
                                                      * 2 nobody, for a moment (xl_out, xl_tick) */
static volatile uint8_t xl_key_mode;                 /* the keys reach SLOOP's keyboard: 0 not, 1 as played, 2 xl_latch, 3 both */
static volatile uint32_t xl_latch;
static volatile uint8_t xl_doom, xl_feed[14], xl_feed_n;   /* DOOMSCROLL: on; the notes it picks from */
static int32_t xl_dl[CTL], xl_dr[CTL];               /* the drums, apart, while the big space is on: xl_mix sends it only a part */
static volatile uint8_t xl_trem, xl_mon;             /* over everything (xl_out): the TREMOLO pedal, the BABY MONITOR */
static volatile int32_t xl_wow;                      /* 1/4096 semitone, on track 1's notes and the drones' (xl_tape, xl_meme.c) */
static volatile int32_t xl_doom_wow;                 /* the same for track 2's: the phone dies (xl_doomer) */
static volatile uint8_t xl_doom_send;                /* added to track 2's echo and reverb: DOOMSCROLL spirals. No parameter is touched */
static uint8_t xl_redraw = 1;
/* CHORDS: one key plays one (ARP held + ALGORITHM), for the keys, the recordings, the arp and DOOMSCROLL alike. Low down they
 * are spread: a third between two low notes is mud */
#define XL_NCHORD 7u
static volatile uint8_t xl_chord;                    /* 0: off */
static volatile uint8_t xl_phills;                   /* ALL THE PHILLS: the sound that is on, as a choir of itself */
static uint32_t xl_chord_of(uint32_t n, uint32_t low, uint8_t *c)   /* its notes (<= 4), low to high; low: how it sounds */
{
    static const uint8_t IV[2][XL_NCHORD][4] = {
        {{0}, {0, 4, 7}, {0, 3, 7}, {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 4, 7, 14}, {0, 3, 10, 14}},
        {{0}, {0, 7, 16}, {0, 7, 15}, {0, 7, 11, 16}, {0, 7, 10, 15}, {0, 7, 14, 16}, {0, 10, 15, 26}}};
    static const uint8_t N[XL_NCHORD] = {1, 3, 3, 4, 4, 4, 4};
    uint32_t i, k = 0, t = xl_chord % XL_NCHORD;
    for (i = 0; i < N[t]; i++)
        if (n + IV[low < 50u][t][i] < 120u || !i)
            c[k++] = (uint8_t)(n + IV[low < 50u][t][i]);
    return k;
}
static uint32_t xl_keys_of(uint32_t n, uint32_t low, uint8_t *c)    /* seq.c key_down: and with ALL THE PHILLS octaves over it */
{
    uint32_t k = xl_chord_of(n, low, c);
    if (xl_phills && k < 4u && n < 96u) {
        c[k++] = (uint8_t)(n + 12u);
        if (k == 2u && !xl_own)                      /* (over a recording its own players have it) */
            c[k++] = (uint8_t)(n + 19u);
    }
    return k;
}
/* TOUCH GRASS: what was going when it began (the bed) goes down with the sun; what is played over it does not */
static volatile uint8_t xl_sun, xl_played;           /* it is on; a note came (the main loop clears it) */
static volatile int32_t xl_bed = 32767;              /* the bed's level, Q15 */
static uint32_t xl_bed_n[4];                         /* the notes of track 1 that are the bed's */
static int32_t xl_swell[8] = {32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767};   /* THE PHILLS: each in his own time */
static int32_t xl_amp(uint32_t part, uint32_t voice, uint32_t note, int32_t a)   /* voice.c: a voice's level this block */
{
    if (xl_bed < 32767 && (part || xl_bed_n[note >> 5 & 3u] >> (note & 31u) & 1u))
        a = (a * xl_bed) >> 15;
    return xl_phills && !part ? (a * xl_swell[voice & 7u]) >> 15 : a;
}
static int32_t xl_att(int32_t att) { return xl_bed < 32767 ? 32767 - (((32767 - att) * xl_bed) >> 15) : att; }   /* the drums' */
static uint32_t xl_keys_now(uint32_t panel_keys)     /* seq.c keyboard_block */
{
    static uint32_t was, gone;                       /* 3: the bed's and the keys; one of the bed's pressed: it starts again */
    uint32_t again = panel_keys & ~was & xl_latch & ~gone;
    was = panel_keys;
    if (xl_on && xl_key_mode == 3u) {
        gone |= again;
        return (panel_keys | (xl_latch & ~gone)) & ~again;
    }
    gone = 0;
    return !xl_on || xl_key_mode == 1u ? panel_keys : xl_key_mode == 2u ? xl_latch : 0u;
}
static void xl_loop_in(uint32_t src, uint32_t note, uint32_t vel);   /* xl_loop.c, called by input_on and input_off_now */
static void xl_events(uint32_t n);                   /* xl_ui.c, called by events_block */

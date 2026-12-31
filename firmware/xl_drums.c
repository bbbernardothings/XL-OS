/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS: DRUMS. SLOOP's synthesised kits, tuned, each with a beat (xl_drums.py). They play on the drum track, over whatever
 * else is on: a drone goes on under them, and the beat goes on under the next sound. SLOOP's own patterns are not touched.
 * The keys are read here, in the audio ISR, so a hit does not wait for the screen. Included by xl_ui.c. */
#include "xl_drums.h"
static volatile uint8_t xl_front;                    /* the drums have the keys and the knobs */
static volatile uint8_t xl_kit, xl_beat, xl_roll;    /* the one chosen; its beat runs; ROLL: a key held repeats */
static volatile uint8_t xl_bpm = 100, xl_wild;       /* VIBES: how far the beat strays from what is written, 0..99 */
static volatile uint8_t xl_step;                     /* for the screen and the lights: where the beat is, */
static volatile uint32_t xl_pad_ms[DRUM_LANES];      /* and when each sound was last hit */

static volatile uint32_t xl_grid[XL_NKIT][DRUM_LANES][2];   /* every kit's beat, his own changes in it: a bit a step, low and high */
static uint32_t xl_his[XL_NKIT][DRUM_LANES][2];      /* the beats he made, whatever plays now: only his own next one replaces one */
static uint16_t xl_mine;                             /* a bit a kit: there is one of his */
static uint32_t xl_plays = ~0u;                      /* two bits a kit: 1 nothing, 2 what it came with, 3 his (if there is one) */
static volatile uint8_t xl_steps, xl_lane, xl_try;   /* the white keys are steps, of this sound; a sound + 1 to be heard once */

static void xl_own_beat(uint32_t k)                  /* the beat kit k came with */
{
    uint32_t i;
    for (i = 0; i < DRUM_LANES; i++)
        xl_grid[k][i][0] = xl_grid[k][i][1] = 0;
    for (i = XL_KIT[k].row; i < (uint32_t)XL_KIT[k].row + XL_KIT[k].nrow; i++) {
        xl_grid[k][XL_ROW[i].lane][0] = XL_ROW[i].b0;
        xl_grid[k][XL_ROW[i].lane][1] = XL_ROW[i].b1;
    }
}
static void xl_hit(uint32_t lane, uint32_t vel)
{
    drum_on(LANE_NOTE[lane], vel);
    xl_pad_ms[lane] = fm1_ms;
}
/* a block of n samples; returns 0, or on a sixteenth of the beat its step + 1 (DOOMSCROLL keeps time with it) */
static uint32_t xl_drummer(uint32_t n)
{
    static const uint8_t VEL[4] = {0, 44, 92, 122};
    static uint32_t prev, t, dur, fresh, rat_t, rat_dur;
    static uint8_t run, at, rep_at, rep_len, rep_i, rep_n, rat_lane, rat_n;
    const xl_kit_t *d = &XL_KIT[xl_kit % XL_NKIT];
    uint32_t now = fm1_in.notes, down = now & ~prev, held = 0, k, i, step, read, wild = xl_wild;
    prev = now;
    if (xl_try) {
        xl_hit(xl_try - 1u, 104u);
        xl_try = 0;
    }
    if (xl_on && xl_front && !xl_steps)
        for (k = 0; k < 27u; k++) {
            uint32_t lane = lane_of_key(k);
            if (down >> k & 1u) {
                xl_lane = (uint8_t)lane;
                xl_hit(lane, 104u);
                xl_loop_in(TRK_DRUM, lane, 104u);
                fresh |= 1u << lane;
            }
            if (now >> k & 1u)
                held |= 1u << lane;
        }
    if (!xl_beat && !(xl_roll && held)) {
        run = rat_n = rep_n = 0;
        fresh = 0;
        return 0;
    }
    if (!run) {
        run = 1;
        t = dur = at = 0;
    } else {
        t += n;
    }
    if (rat_n && (rat_t += n) >= rat_dur) {          /* a stutter inside a step, falling away */
        rat_t = 0;
        xl_hit(rat_lane, 40u + 14u * rat_n--);
    }
    if (t < dur)
        return 0;
    t -= dur;
    step = at % d->len;
    at = (uint8_t)(step + 1u);
    dur = (uint32_t)FS * 30u / xl_bpm;               /* two sixteenths, shared out by the swing */
    dur = step & 1u ? dur * (100u - d->swing) / 100u : dur * d->swing / 100u;
    xl_step = (uint8_t)step;
    if (xl_roll)
        for (k = 0; k < DRUM_LANES; k++)
            if ((held & ~fresh) >> k & 1u)
                xl_hit(k, step & 1u ? 64u : 88u), xl_loop_in(TRK_DRUM, k, step & 1u ? 64u : 88u);
    fresh = 0;
    if (!xl_beat)
        return 0;
    read = step;
    if (rep_n) {                                     /* the needle is stuck: the last few steps again */
        read = (rep_at + rep_i++ % rep_len) % d->len;
        rep_n--;
    } else if (step && !(step & 3u) && (xl_rnd() >> 24) < wild) {
        rep_at = (uint8_t)(step - 2u);
        rep_len = (uint8_t)(1u + (xl_rnd() >> 8) % 3u);
        rep_n = (uint8_t)(xl_rnd() >> 31 ? 4u : 8u);
        rep_i = 0;
    }
    for (i = 0; i < DRUM_LANES; i++) {
        uint32_t b0 = xl_grid[xl_kit % XL_NKIT][i][0], b1 = xl_grid[xl_kit % XL_NKIT][i][1], lv, dice;
        if (!(b0 | b1))
            continue;
        lv = (b0 >> read & 1u) | (b1 >> read & 1u) << 1;
        dice = xl_rnd() >> 22;                       /* 0..1023 */
        if (!lv)
            lv = i > 2u && i != 11u && dice < wild;                /* a ghost that was not written */
        else if (dice < wild * 2u && (step || i))
            lv = 0;                                  /* one dropped (never the first kick) */
        if (!lv)
            continue;
        xl_hit(i, VEL[lv] + (xl_rnd() >> 29));
        if (lv > 1u && i > 1u && !rat_n && (xl_rnd() >> 22) < wild * 2u) {
            rat_lane = (uint8_t)i;
            rat_n = (uint8_t)(1u + (xl_rnd() >> 9) % 3u);
            rat_dur = dur / (rat_n + 1u);
            rat_t = 0;
        }
    }
    return step + 1u;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS on SLOOP, the sound: the two-player drones (a bowed double bass, a pipe organ: real recordings), the big space
 * they sit in, DOOMSCROLL, and TOUCH GRASS's fade. Included by fx.c just before mix_block, which calls xl_mix and
 * xl_out; events_block's neighbour xl_events is in seq.c's reach through xl_doom_step (xl_ui.c).
 * One writer each: the main loop writes xl_k, xl_latch, xl_want ..; the audio ISR the rest. Integers only. */
#include "xl_takes.h"

#define XL_NV 6u
static volatile uint32_t xl_k[4] = {0, 0, 0, 20};    /* AGE 0..40, DREAD, SALT, VIBES 0..99, for the drones */
static volatile uint8_t xl_take = 0;                 /* 0 the double bass, 1 the pipe organ */
static volatile uint8_t xl_want;                     /* 1: a drone is on: it borrows the echo's memory (xl_own, fx.c) */
static volatile int32_t xl_fade = 32767;             /* TOUCH GRASS: the level of everything, Q15 */
static volatile uint32_t xl_level;                   /* for the screens: the last peaks, 0..32767, falling */
static int32_t xl_xf = 32767;                        /* down and up again while the memory changes hands */

typedef struct { uint32_t pos, frac, step; int32_t pred, idx, prev; } xl_head_t;   /* a place in a 4-bit recording */
typedef struct { xl_head_t now, old; int32_t fade, down; } xl_player_t;            /* fade Q15: 0 = all now; down: a frame */
static struct {
    volatile uint32_t inc;                           /* the note, a phase step a frame */
    volatile uint8_t gate, note;
    uint8_t key, slide, bed;                         /* the key it plays, + 32 * which of its notes; it slides there; TOUCH GRASS takes it */
    uint8_t live, hi;                                /* hi: the higher of the two takes, for as long as it sounds */
    uint32_t at;                                     /* the phase step now: the crowd slides to inc */
    int32_t amp, drift, drift_to;                    /* Q24; cents * 16 */
    xl_player_t p[3];                                /* left, right, an octave down (DREAD) */
} xl_v[XL_NV];

static uint32_t xl_rng = 0x40404040u;
static uint32_t xl_rnd(void) { xl_rng = xl_rng * 1664525u + 1013904223u; return xl_rng; }

static int32_t xl_sine(uint32_t ph)                  /* a refined parabola, -32767..32767 */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}
static uint32_t xl_cents(int32_t c16) { return (uint32_t)(65536 + ((c16 * 38) >> 4)); }   /* cents * 16 -> Q16, near 1 */

static uint32_t xl_ratio(int32_t w)                  /* 1/4096 semitone -> Q16, 11 octaves down to 9 up */
{
    int32_t o = w >= 0 ? w / 49152 : -((49151 - w) / 49152);
    uint32_t f = (uint32_t)(w - o * 49152) * 4u / 3u, m;           /* Q16 of an octave */
    m = 45609u + ((14712u + ((5206u * f) >> 16)) * f >> 16);
    m = 65536u + (uint32_t)(((uint64_t)m * f) >> 16);
    return o >= 0 ? m << (o > 9 ? 9 : o) : m >> (o < -11 ? 11 : -o);
}

/* AGE / UNC, KNOB 1: an old tape. Each block, before the voices: the pitch sways and flutters, and past the middle now and
 * then his knee goes. (The dark that comes with it: xl_drone, and track 1's filter, xl_knob_out) */
static volatile uint8_t xl_age;                      /* 0..40, of the sound under the drums too */
static int32_t xl_tape(void)
{
    static uint32_t a, b, blk, down;
    static int32_t walk, walk_to, sag;
    int32_t age = xl_age, w;
    a += 1714078u;                                   /* 0.55 Hz */
    b += 16517483u;                                  /* 5.3 Hz */
    if (!(++blk & 511u) && age) {
        walk_to = (int32_t)(xl_rnd() >> 16) - 32768;
        if (age > 16 && xl_rnd() >> 29 == 0u)
            down = 300u;
    }
    walk += (walk_to - walk) >> 7;
    down -= down != 0u;
    sag += ((down ? (age - 16) * -360 : 0) - sag) / 64;            /* two semitones, at the most */
    if (!age) {
        sag = 0;
        return 0;
    }
    w = (xl_sine(a) * 2250 >> 15) + (xl_sine(b) * 420 >> 15) + (walk * 1400 >> 15);   /* cents * 41, at 40 */
    return w * age / 40 + sag;
}
#include "xl_space.h"

static inline void xl_dec(xl_head_t *h, const uint8_t *d)          /* the next sample of SLOOP's 4-bit format */
{
    uint32_t b = d[h->pos >> 1], c = h->pos & 1u ? b >> 4 : b & 15u;
    int32_t st = IMA_STEP[h->idx], v = st >> 3;
    if (c & 4u) v += st;
    if (c & 2u) v += st >> 1;
    if (c & 1u) v += st >> 2;
    h->prev = h->pred;
    h->pred = clamp(h->pred + (c & 8u ? -v : v), -32768, 32767);
    h->idx = clamp(h->idx + IMA_IDX[c & 7u], 0, 88);
    h->pos++;
}
static inline int32_t xl_read(xl_head_t *h, const uint8_t *d)      /* one output frame, at slice 9's level */
{
    int32_t x = h->prev + (((h->pred - h->prev) * (int32_t)(h->frac >> 4)) >> 12);
    h->frac += h->step;
    while (h->frac >= 65536u) {
        h->frac -= 65536u;
        xl_dec(h, d);
    }
    return (x * 87381) >> 16;                        /* (stored at 12 / 16 of it: tools, trim_sloop.py) */
}
static void xl_land(xl_head_t *h, const xl_take_t *z, uint32_t i)  /* to one of the eight places that match the end */
{
    h->pos = z->land[i];
    h->pred = h->prev = z->pred[i];
    h->idx = z->idx[i];
}
static int32_t xl_play(xl_player_t *p, const uint8_t *d)
{
    int32_t x = xl_read(&p->now, d);
    if (p->fade) {                                   /* ~0.19 s from the old place to the new */
        x += ((xl_read(&p->old, d) - x) * p->fade) >> 15;
        if ((p->fade -= p->down) < 0)
            p->fade = 0;
    }
    return x;
}
static void xl_player_block(xl_player_t *p, const xl_take_t *z, uint32_t step, int live)
{
    if (!live) {
        xl_land(&p->now, z, xl_rnd() >> 29);
        p->now.frac = 0;
        p->fade = 0;
    }
    p->now.step = p->old.step = step;
    p->down = step < 80000u ? 4 : (int32_t)(step / 20000u + 1u);   /* (a take far above its own pitch, a voice taken over
                                                      * or a crowd sliding up: the old place must be gone by XL_TAKE_LEN) */
    if (p->old.pos >= XL_TAKE_LEN - 128u)
        p->fade = 0;
    if (!p->fade && p->now.pos >= XL_TAKE_JUMP) {
        p->old = p->now;
        xl_land(&p->now, z, xl_rnd() >> 29);
        p->fade = 32767;
    }
}
static int32_t xl_softclip(int32_t x)                /* Q15, gently into +-32767 */
{
    int32_t u, u3;
    if (x > 49152) return 32767;
    if (x < -49152) return -32767;
    u = x * 2 / 3;
    u3 = (int32_t)(((int64_t)u * u * u) >> 30);
    return (3 * u - u3) >> 1;
}

/* ALL THE PHILLS: each of the choir is a hair out of tune (cents * 16) and comes in at his own speed, 1 to 2.5 s */
static const int16_t XL_OUT[XL_NV] = {-48, 64, 32, -72, 56, -40};
static const uint16_t XL_COME[XL_NV] = {380, 250, 200, 160, 220, 150};

/* the drone, added to io (L R L R): each note two players, one to each side, and the same take an octave down */
static void xl_drone(int32_t *io, uint32_t n)
{
    static int32_t low[2], band[2], hold[2], lvl = 32767;
    static uint32_t wob_ph, hold_n, blk;
    static uint8_t take;
    uint32_t v, i, s, live = 0, age = xl_k[0], dread = xl_k[1], salt = xl_k[2], vibes = xl_k[3];
    uint32_t crush = salt > 40u ? (salt - 40u) / 12u : 0u, every = 1u + (salt > 70u ? (salt - 70u) / 6u : 0u);
    uint32_t air = salt > 15u ? salt - 15u : 0u;     /* (a recording brings its own) */
    int32_t cut, fq, open = 40 - (int32_t)age;
    uint32_t wow = xl_ratio(xl_wow);
    const xl_take_t *z[XL_NV];
    wob_ph += 406250u;                               /* AGE: a slow wobble, 0.13 Hz, and the dark: 6 kHz .. 300 Hz */
    cut = 300 + open * open * open * 57 / 640 + ((xl_sine(wob_ph) * (int32_t)(age * 6u + 40u)) >> 15);
    fq = clamp((cut < 120 ? 120 : cut) * 299 >> 6, 0, 24000);
    if (!(blk++ & 7u))
        for (v = 0; v < XL_NV; v++) {                /* and each note drifts on its own, up to 40 cents */
            if (!(xl_rnd() & 63u))
            {
                uint32_t far = age * 13u + (xl_phills ? 30u : 8u);
                xl_v[v].drift_to = (int32_t)(xl_rnd() % (far * 2u)) - (int32_t)far;
            }
            xl_v[v].drift += (xl_v[v].drift_to - xl_v[v].drift) >> 4;
        }
    if (take != xl_take && !lvl) {
        take = xl_take;
        for (v = 0; v < XL_NV; v++)
            xl_v[v].live = 0;
    }
    for (v = 0; v < XL_NV; v++) {
        uint32_t st;
        if (!xl_v[v].live)
            xl_v[v].hi = xl_v[v].note > 49u;
        z[v] = &XL_TAKE[take % XL_NTAKE][xl_v[v].hi];
        if (!xl_v[v].amp && !xl_v[v].gate) {
            xl_v[v].live = 0;
            continue;
        }
        if (xl_v[v].slide && xl_v[v].live)
            xl_v[v].at += (uint32_t)((int32_t)(xl_v[v].inc - xl_v[v].at) >> 7);
        else
            xl_v[v].at = xl_v[v].inc;
        st = (uint32_t)(((uint64_t)xl_v[v].at * xl_cents(xl_v[v].drift + (xl_phills ? XL_OUT[v] : 0))) >> 16);
        st = (uint32_t)(((uint64_t)st * wow) >> 16);
        st = (uint32_t)(((uint64_t)st * z[v]->cycle) >> 24);
        for (s = 0; s < 3u; s++) {                   /* VIBES: how far apart the two players tune */
            uint32_t p = (uint32_t)(((uint64_t)st * xl_cents(s == 1u ? (int32_t)vibes * 2 : s ? 0 : -(int32_t)vibes * 2)) >> 16);
            xl_player_block(&xl_v[v].p[s], z[v], s == 2u ? p >> 1 : p, xl_v[v].live);
        }
        xl_v[v].live = 1;
        live = 1;
    }
    for (i = 0; i < n; i++) {
        int32_t o[2] = {0, 0}, hiss = 0, c;
        if (take == xl_take) { if (lvl < 32767 && (lvl += 8) > 32767) lvl = 32767; }
        else if ((lvl -= 8) < 0) lvl = 0;            /* the other recording: down, swap, up */
        for (v = 0; live && v < XL_NV; v++) {
            int32_t g = xl_v[v].gate ? 1 << 24 : 0, a = xl_v[v].amp, l, r, w;
            if (!xl_v[v].live || (!a && !g))
                continue;
            if (a < g) { a += xl_sun && !xl_v[v].bed ? 1200 : xl_phills ? XL_COME[v] : 254; if (a > g) a = g; }          /* in ~1.5 s */
            else if (a > g) { a -= xl_sun && !xl_v[v].bed ? 250 : 95; if (a < 0) a = 0; }      /* out ~4 s */
            xl_v[v].amp = a;
            a = ((a >> 9) * lvl) >> 15;
            if (xl_v[v].bed)
                a = (a * xl_bed) >> 15;
            if (xl_phills)
                a = (a * xl_swell[v]) >> 15;
            l = xl_play(&xl_v[v].p[0], SMP_DATA + z[v]->off);
            r = xl_play(&xl_v[v].p[1], SMP_DATA + z[v]->off);
            w = dread ? xl_play(&xl_v[v].p[2], SMP_DATA + z[v]->off) * (int32_t)dread / 110 : 0;
            o[0] += (((l + (r >> 2) + w) * (a >> 1)) >> 14) >> 1;
            o[1] += (((r + (l >> 2) + w) * (a >> 1)) >> 14) >> 1;
        }
        if (air) {                                   /* SALT: hiss, the odd crackle */
            hiss = ((int32_t)(xl_rnd() >> 17) - 16384) * (int32_t)air / 2200;
            if ((xl_rnd() & 0xFFFFu) < air * 3u)
                hiss += (int32_t)(xl_rnd() >> 18) - 8192;
        }
        if (++hold_n >= every)
            hold_n = 0;
        for (c = 0; c < 2; c++) {
            int32_t hi = o[c] - low[c] - (int32_t)(((int64_t)29000 * band[c]) >> 15), x;
            band[c] += (int32_t)(((int64_t)fq * hi) >> 15);
            low[c] += (int32_t)(((int64_t)fq * band[c]) >> 15);
            if (!hold_n)
                hold[c] = low[c] + hiss;
            x = hold[c];
            if (crush)
                x = x >> (crush + 6u) << (crush + 6u);
            io[2u * i + (uint32_t)c] += xl_softclip(x + x * (int32_t)age / 50);
        }
    }
}

/* mix_block, after the buses: the drone joins the mix, and all of it goes into the big space */
static void xl_mix(int32_t *l, int32_t *r, uint32_t n)
{
    static int32_t io[2u * CTL];
    uint32_t i;
    int32_t part = song.g[G_DRREV] * 180;            /* the drums: as much of them as their own SPACE says, Q15 */
    if (xl_own != 1u)
        return;
    for (i = 0; i < n; i++) {
        io[2u * i] = l[i] + mulq15(xl_dl[i], part);
        io[2u * i + 1u] = r[i] + mulq15(xl_dr[i], part);
    }
    xl_drone(io, n);
    xsp_process(io, n);
    for (i = 0; i < n; i++) {
        l[i] = io[2u * i] + xl_dl[i];                /* (dry: they stay in time, and in front) */
        r[i] = io[2u * i + 1u] + xl_dr[i];
    }
}

#include "xl_meme.c"

static volatile uint8_t xl_mon_drop;                 /* the BABY MONITOR has no signal (its screen) */
/* UNC OS's TREMOLO, in eighths of the tempo, and DAD OS's BABY MONITOR over all of it, in mono. Both come and go without a click */
static void xl_last(int32_t *l, int32_t *r, uint32_t n)
{
    static uint32_t ph;
    static int32_t depth, gain = 32767, wet, dc, dc2, lp1, lp2, hold;
    static struct { int32_t env, gain, tail, out; uint32_t open, gone, beep, on; } bm = {0, 256, 0, 0, 0, 0, 0, 0};
    uint32_t i;
    xl_meme_out(l, r, n);
    depth += ((xl_trem ? 24000 : 0) - depth) / 32;
    if (depth && !xl_trem && depth < 32)
        depth = 0;
    if (depth || gain < 32767) {
        int32_t to = 32767 - ((depth * ((32767 + xl_sine(ph)) >> 1)) >> 15), was = gain;
        ph += (uint32_t)song.g[G_BPM] * 3247u * n;
        for (i = 0; i < n; i++) {
            gain = was + (((to - was) * (int32_t)(i + 1u)) >> CTL_LOG2);
            l[i] = (int32_t)(((int64_t)l[i] * gain) >> 15);
            r[i] = (int32_t)(((int64_t)r[i] * gain) >> 15);
        }
        gain = to;
    }
    if (!xl_mon && !wet)
        return;
    /* the BABY MONITOR: one tiny speaker that honks at
     * 1.4 kHz, a level that is always turned up too far, 5.5 kHz and 6 bits of radio. It opens with a crackle when there is
     * something to hear and shuts half a second after, with a hiss and two beeps; now and then the signal is gone for a moment */
    for (i = 0; i < n; i++) {
        int32_t m = clamp((l[i] + r[i]) >> 1, -65535, 65535), hi, x;
        if (xl_mon ? wet < 32767 : wet > 0)
            wet = clamp(wet + (xl_mon ? 16 : -16), 0, 32767);
        bm.env += ((m < 0 ? -m : m) > bm.env ? 64 : -1) * ((bm.env >> 11) + 1);
        bm.env = clamp(bm.env, 0, 65535);
        if (bm.env > 420) {                          /* open: for as long as there is something, and half a second */
            if (!bm.open)
                bm.tail = 900;                       /* (it opens with a scratch) */
            bm.open = FS / 2u;
            bm.on = 1;
        } else if (bm.open && !--bm.open) {
            bm.tail = 5200;                          /* kssht */
            bm.beep = bm.on ? FS / 3u : 0u;
            bm.on = 0;
        }
        if (bm.tail)
            bm.tail--;
        if (!(i & 7u) && !bm.gone && bm.open && (xl_rnd() >> 8) % 38000u == 0u)   /* a dropout about every 7 s, 50 to 230 ms */
            bm.gone = 2200u + (xl_rnd() >> 19);
        if (bm.gone)
            bm.gone--;
        dc += ((m - dc) * 2600) >> 15;               /* nothing low */
        m -= dc;
        dc2 += ((m - dc2) * 2600) >> 15;
        m -= dc2;
        hi = m - lp1 - (int32_t)(((int64_t)lp2 * 12000) >> 15);   /* the honk: a band-pass, Q 2.7 */
        lp2 += (int32_t)(((int64_t)hi * 6500) >> 15);
        lp1 += (int32_t)(((int64_t)lp2 * 6500) >> 15);
        lp1 = clamp(lp1, -200000, 200000);
        lp2 = clamp(lp2, -200000, 200000);
        if (!(i & 7u)) {
            int32_t noise = ((int32_t)(xl_rnd() >> 17) - 16384);
            x = (m >> 2) + lp2;
            x = (int32_t)(((int64_t)x * bm.gain) >> 8);   /* turned up until it breaks */
            bm.gain += (clamp(9000 * 256 / (bm.env + 500), 200, 1900) - bm.gain) / 64;
            if (bm.gone || !bm.open)
                x = 0;
            x += (noise * (bm.gone ? 13 : bm.tail > 0 ? 11 : bm.open ? 2 : 0)) >> 5;
            if (bm.open && (xl_rnd() >> 8) % 700u == 0u)
                x += noise;                          /* a crackle */
            hold = xl_softclip(clamp(x, -60000, 60000)) >> 10 << 10;
        }
        x = hold;
        if (bm.beep) {                               /* over: two of them */
            bm.beep--;
            if (bm.beep < FS / 5u && (bm.beep / 2400u) % 2u == 0u && bm.beep >= 2400u && bm.beep < 9600u - 1u)
                x += (bm.beep / 11u & 1u) ? 2600 : -2600;
        }
        bm.out += ((x - bm.out) * 13000) >> 15;      /* the paper cone */
        x = bm.out * 3 >> 2;
        l[i] += (int32_t)(((int64_t)(x - l[i]) * wet) >> 15);
        r[i] += (int32_t)(((int64_t)(x - r[i]) * wet) >> 15);
    }
    xl_mon_drop = bm.gone != 0u;
}

/* mix_block, before MASTER: TOUCH GRASS, and the dip while the echo's memory changes hands (xl_own 2: nobody's, the main
 * loop zeroes it and hands it on: xl_tick, xl_ui.c) */
static void xl_out(int32_t *l, int32_t *r, uint32_t n)
{
    static int32_t cur = 32767;
    int32_t to, peak = 0;
    uint32_t i;
    xl_last(l, r, n);
    if (xl_own != xl_want) {
        if (xl_own != 2u && (xl_xf -= 256) <= 0) {   /* ~0.1 s */
            xl_xf = 0;
            xl_own = 2;
        }
    } else if (xl_xf < 32767 && (xl_xf += 256) > 32767) {
        xl_xf = 32767;
    }
    to = (int32_t)(((int64_t)xl_fade * xl_xf) >> 15);
    for (i = 0; i < n; i++) {
        int32_t g = cur + (((to - cur) * (int32_t)i) >> CTL_LOG2);
        if (g < 32767) {
            l[i] = (int32_t)(((int64_t)l[i] * g) >> 15);
            r[i] = (int32_t)(((int64_t)r[i] * g) >> 15);
        }
        if (l[i] > peak)
            peak = l[i];
    }
    cur = to;
    xl_level = (uint32_t)(peak > (int32_t)xl_level ? (peak > 32767 ? 32767 : peak) : (int32_t)xl_level - (int32_t)((xl_level + 255u) >> 8));
}

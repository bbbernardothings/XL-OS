/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS: a meme LOCKED on the screen changes the sound (HOME twice, xl_ui.c). Each in its own way, the
 * change in time with the beat, and unlocked the sound is as it was: so all of it sits at the very end of the mix (xl_last),
 * but BEND, which moves the pitch of the notes themselves (xl_wow) and leaves the drums alone. No knob is touched.
 * One chain for all, XL_MFX says how much of what: the line (an echo, a stutter, a grain backwards, a voice up or down, a
 * comb, half speed) -> drive -> fewer samples and bits -> a filter that moves -> a gate or a pump -> hiss. Included by xl_audio.c.
 * BRAINROT is the same chain with settings of its own, at once and for as long as
 * SAVE is down, over a locked meme too; the line has always been listening, so there is something to rot from the first moment. */

enum { ML_NONE, ML_ECHO, ML_STUT, ML_BACK, ML_PITCH, ML_COMB, ML_HALF };       /* what the line does */
enum { MS_SINE, MS_UP, MS_DICE };                                     /* how the filter moves over EVERY steps */
enum { MB_NONE, MB_STOP, MB_HILL, MB_DROOP };                         /* how the notes' pitch does */
typedef struct {
    const char *name;                                /* for the strip */
    uint8_t line, len, fb, wet, dry;                 /* len: sixteenths (COMB: samples at 14.7 kHz); the rest in % */
    int8_t semi;                                     /* PITCH: semitones */
    uint8_t drive, hold, bits;                       /* 0..100; each sample held so often; bits gone */
    int8_t f0, f1;                                   /* the filter from .. to, 40 Hz * 2^(f / 14); < 0: a high-pass; 0: none */
    uint8_t every, shape, damp;                      /* damp: 100 no resonance .. 12 a lot */
    uint16_t gate;                                   /* the steps of a bar (bit 0 the first) that are shut, or pump */
    uint8_t deep, pump;                              /* %; 1: each of them ducks and comes back */
    uint8_t purr, hiss, bend, semis;                 /* Hz; how loud a hiss follows the sound; BEND's kind and how far */
    uint8_t lvl;                                     /* what it comes out at, 64 = 1: level-matched (tests: memes) */
} xl_mfx_t;
#include "xl_meme_fx.h"

#define ML_N 8192u                                   /* 0.56 s at 14.7 kHz, mono */
static int16_t ml_buf[ML_N];
static volatile uint8_t xl_mfx_to, xl_mfx_now;       /* the effect wanted, the one heard: + 1, 0 none */
static volatile uint8_t xl_rot;                      /* BRAINROT, the same way: XL_NMFX + 1 .., over the one above */
static struct {
    uint32_t w, cap, ph, div, n, step, len;          /* the line: writing at; a grain's start, its phase and length; 1 of 3 */
    int32_t in, o0, o1, live, lp;                    /* LIVE: STUT lets the sound itself through, Q15 */
    int32_t low[2], band[2], hold[2];
    uint32_t hn, purr, wob;
    int32_t gain, env, hiss, mix, fq, bend, go;
    uint32_t cnt, pos, slen;                         /* the clock: the step of the bar, frames into it, its frames */
} mf;

/* the clock, each block before the voices. step: xl_drummer's (its step + 1, or 0). Returns BEND, 1/4096 semitone */
static int32_t xl_meme_clock(uint32_t n, uint32_t step, uint32_t beat, uint32_t bpm)
{
    const xl_mfx_t *f = &XL_MFX[(xl_mfx_now ? xl_mfx_now - 1u : 0u) % (XL_NMFX + XL_NROT)];
    int32_t to = 0, trig = 0;
    uint8_t want = xl_rot ? xl_rot : xl_mfx_to;
    uint32_t s, per;
    mf.slen = (uint32_t)FS * 15u / (bpm < 40u ? 40u : bpm);
    if ((mf.pos += n) >= mf.slen) {
        if (beat) {
            mf.pos = mf.slen - 1u;                   /* (the swing's long step) */
        } else {
            mf.pos -= mf.slen;
            if (mf.pos >= mf.slen)
                mf.pos = 0;
            mf.cnt = (mf.cnt + 1u) & 31u;
            trig = 1;
        }
    }
    if (beat && step) {
        mf.cnt = step - 1u;
        mf.pos = 0;
        trig = 1;
    }
    mf.step = (uint32_t)trig;
    if (xl_mfx_now == want)
        mf.go = 0;
    if (xl_mfx_now != want) {                   /* another: on the next beat, a few ms down and up again */
        if (mf.go || want > XL_NMFX || xl_mfx_now > XL_NMFX || !beat || (trig && !(mf.cnt & 3u))) {
            mf.go = 1;
            if ((mf.mix -= 4096) <= 0) {
                mf.mix = 0;
                if (xl_mfx_now || want <= XL_NMFX)
                    memset(ml_buf, 0, sizeof ml_buf);
                xl_mfx_now = want;
                mf.ph = mf.n = 0;
                mf.live = mf.gain = mf.env = 32767;
                mf.low[0] = mf.low[1] = mf.band[0] = mf.band[1] = mf.lp = mf.o0 = mf.o1 = 0;
                mf.fq = 0;
                mf.cap = mf.w;
                mf.len = 0;
            }
        }
    } else if (xl_mfx_now && (mf.mix += 4096) > 32767) {
        mf.mix = 32767;
    }
    if (xl_mfx_now && f->bend) {
        per = f->bend == MB_STOP ? 16u : 32u;
        s = (mf.cnt % per) * 256u + mf.pos * 256u / mf.slen;         /* 1/256 of a step */
        if (f->bend == MB_STOP)                      /* the last quarter of the bar: the tape stops */
            to = s > 3072u ? -(int32_t)((s - 3072u) * (s - 3072u) >> 10) : 0;
        else if (f->bend == MB_HILL)                 /* up the hill, and the rock rolls down */
            to = s < 7168u ? (int32_t)(s / 7u) : (int32_t)(8192u - s);
        else                                         /* asleep, a start, asleep again */
            to = -(int32_t)(s >> 3);
        to = to * f->semis * 4;                      /* (1024: SEMIS) */
    }
    mf.bend += (to - mf.bend) >> 3;
    if (!to && mf.bend < 8 && mf.bend > -8)
        mf.bend = 0;
    return mf.bend;
}

static inline int32_t ml_at(uint32_t i) { return ml_buf[i & (ML_N - 1u)]; }
static inline int32_t ml_edge(uint32_t p, uint32_t len)              /* a grain's ends, Q15: 2 ms, no click */
{
    uint32_t e = p < len - p ? p : len - p;
    return e < 32u ? (int32_t)(e << 10) : 32767;
}
/* one sample of the line at 14.7 kHz: x in, what it plays out */
static int32_t xl_meme_line(const xl_mfx_t *f, int32_t x)
{
    int32_t y = 0;
    uint32_t p;
    switch (f->line) {
    case ML_ECHO:
        mf.wob += 146000u;                           /* 0.5 Hz: a worn tape */
        p = (mf.len << 8) + (uint32_t)((xl_sine(mf.wob) + 32768) >> 4);
        y = ml_at(mf.w - (p >> 8));
        y += ((ml_at(mf.w - (p >> 8) - 1u) - y) * (int32_t)(p & 255u)) >> 8;
        mf.lp += ((y - mf.lp) * 22000) >> 15;        /* darker each time round */
        ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(x + mf.lp * f->fb / 100, -32767, 32767);
        return y;
    case ML_COMB:
        y = ml_at(mf.w - f->len);
        mf.lp += ((y - mf.lp) * 26000) >> 15;
        ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(x / 2 + mf.lp * f->fb / 100, -32767, 32767);
        return y;
    case ML_STUT:                                    /* a slice as it is played, then again and again */
        p = mf.ph++;
        if (p < mf.len) {
            ml_buf[(mf.cap + p) & (ML_N - 1u)] = (int16_t)clamp(x, -32767, 32767);
            mf.live = 1;
            return 0;
        }
        mf.live = 0;
        p %= mf.n ? mf.n : 1u;
        return (ml_at(mf.cap + p) * ml_edge(p, mf.n)) >> 15;
    case ML_BACK:
        ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(x, -32767, 32767);
        if (mf.ph >= mf.len) {
            mf.ph = 0;
            mf.cap = mf.w;
        }
        p = mf.ph++;
        return (ml_at(mf.cap - 1u - p) * ml_edge(p, mf.len)) >> 15;
    case ML_HALF:                                    /* the start of each beat, half as fast, until the next */
        ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(x, -32767, 32767);
        if (mf.ph >= mf.len) {
            mf.ph = 0;
            mf.cap = mf.w - 1u;
        }
        p = mf.ph++;
        y = ml_at(mf.cap + p / 2u);
        if (p & 1u)
            y = (y + ml_at(mf.cap + p / 2u + 1u)) >> 1;
        return (y * ml_edge(p, mf.len)) >> 15;
    case ML_PITCH:                                   /* two heads run away from the writing one, or after it */
        ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(x, -32767, 32767);
        mf.ph += (uint32_t)(65536 - (int32_t)mf.n);
        for (p = 0; p < 2u; p++) {
            uint32_t d = (mf.ph + p * (512u << 16)) & ((1024u << 16) - 1u), k = d >> 16;
            int32_t a = ml_at(mf.w - 2u - k), g = (int32_t)(k < 512u ? k : 1023u - k);
            a += ((ml_at(mf.w - 3u - k) - a) * (int32_t)(d >> 8 & 255u)) >> 8;
            y += (a * g) >> 9;
        }
        return y;
    default:
        return 0;
    }
}
static int32_t xl_meme_fq(int32_t i)                 /* the filter's index to its step, Q15 */
{
    uint32_t q = 187u * (xl_ratio(i * 3511) >> 8) >> 8;
    return q > 36000u ? 36000 : (int32_t)q;
}
static void xl_meme_out(int32_t *l, int32_t *r, uint32_t n)
{
    const xl_mfx_t *f;
    uint32_t i, s = mf.cnt & 15u, shut;
    int32_t *io[2] = {l, r}, c, fq = 0, to, peak = 0, g0 = mf.gain, purr = 0;
    if (!xl_mfx_now) {                               /* (listening) */
        for (i = 0; i < n; i++) {
            mf.in += clamp((l[i] + r[i]) >> 1, -65535, 65535);
            if (++mf.div >= 3u) {
                mf.div = 0;
                ml_buf[mf.w++ & (ML_N - 1u)] = (int16_t)clamp(mf.in / 3, -32767, 32767);
                mf.in = 0;
            }
        }
        return;
    }
    f = &XL_MFX[(xl_mfx_now - 1u) % (XL_NMFX + XL_NROT)];
    /* this block's settings */
    if (f->line == ML_ECHO) {
        uint32_t len = mf.slen * f->len / 3u;
        while (len > ML_N - 40u)                     /* (a slow tempo: half as long) */
            len /= 2u;
        mf.len = len;
    } else if (f->line == ML_BACK || f->line == ML_HALF) {
        mf.len = mf.slen * f->len / 3u;
        while (mf.len > (f->line == ML_HALF ? ML_N : ML_N / 2u) - 40u)
            mf.len /= 2u;
        if (mf.step && !(mf.cnt % f->len) && mf.ph > 64u)
            mf.ph = mf.len;                          /* (in time) */
    } else if (f->line == ML_STUT) {
        uint32_t len = mf.slen * f->len / 3u;
        while (len > ML_N)
            len /= 2u;
        if ((mf.step && !(mf.cnt & 7u)) || !mf.len)
            mf.ph = 0, mf.len = mf.n = len;
        else if (f->shape == MS_DICE && mf.step)     /* PANIC: the slice gets shorter and shorter */
            mf.n = (mf.cnt & 7u) >= 6u ? len / 4u : (mf.cnt & 7u) >= 4u ? len / 2u : len;
    } else if (f->line == ML_PITCH) {
        mf.n = xl_ratio(f->semi * 4096);
    }
    if (f->f0) {
        uint32_t per = f->every ? f->every : 16u, at = ((mf.cnt % per) * 256u + mf.pos * 256u / mf.slen) * 256u / per;   /* Q16 */
        if (f->shape == MS_UP)
            to = (int32_t)(at >> 1);
        else if (f->shape == MS_DICE && f->line != ML_STUT)
            to = (int32_t)((mf.cnt * 2654435761u) >> 17);
        else
            to = (32767 - xl_sine((at << 16) + 0x40000000u)) >> 1;   /* (from F0, there and back) */
        c = f->f0 < 0 ? -f->f0 : f->f0;
        c += (((f->f1 < 0 ? -f->f1 : f->f1) - c) * to) >> 15;
        c = xl_meme_fq(c);
        mf.fq += mf.fq ? (c - mf.fq) >> 2 : c;
        fq = mf.fq;
    }
    shut = f->gate >> s & 1u;
    if (f->pump) {
        if (mf.step && shut)
            mf.env = 0;
        else if ((mf.env += (int32_t)(32767u * 32u / (mf.slen * f->pump))) > 32767)
            mf.env = 32767;
        to = mf.env;
    } else {
        to = shut ? 0 : 32767;
    }
    to = 32767 - ((32767 - to) * f->deep) / 100;
    if (f->purr) {
        mf.purr += f->purr * 97391u * n;
        purr = (32767 + xl_sine(mf.purr)) >> 1;
        to = to - ((to >> 7) * (purr >> 8));
    }
    mf.gain += (to - mf.gain) >> 1;
    for (i = 0; i < n; i++) {
        int32_t w = 0, dry = f->dry, g = g0 + (((mf.gain - g0) * (int32_t)i) >> CTL_LOG2), hiss = 0;
        if (f->line) {
            mf.in += clamp((l[i] + r[i]) >> 1, -65535, 65535);
            if (++mf.div >= 3u) {
                mf.div = 0;
                mf.o0 = mf.o1;
                mf.o1 = xl_meme_line(f, clamp(mf.in / 3, -32767, 32767));
                mf.in = 0;
            }
            w = mf.o0 + (mf.o1 - mf.o0) * (int32_t)mf.div / 3;
            if (f->line == ML_STUT) {
                mf.env += ((mf.live ? 32767 : 0) - mf.env) >> 5;
                dry = mf.env * 100 >> 15;
            }
        }
        if (f->hiss)
            hiss = (((int32_t)(xl_rnd() >> 17) - 16384) * (mf.hiss >> 7) >> 8) * f->hiss / 500;
        if (++mf.hn >= f->hold)
            mf.hn = 0;
        for (c = 0; c < 2; c++) {
            int32_t in = io[c][i], x = clamp(in, -98303, 98303), a;
            x = f->line ? x * dry / 100 + w * f->wet / 100 : x;
            if (f->drive)
                x = xl_softclip(clamp(x, -65535, 65535) * (int32_t)(8u + f->drive) / 8);
            if (f->hold > 1u) {
                if (!mf.hn)
                    mf.hold[c] = x;
                x = mf.hold[c];
            }
            if (f->bits)
                x = x / (1 << f->bits) * (1 << f->bits);
            if (fq) {
                int32_t hi;
                x = clamp(x, -65535, 65535);
                hi = x - mf.low[c] - (int32_t)(((int64_t)mf.band[c] * f->damp * 655) >> 15);
                mf.band[c] = clamp(mf.band[c] + (int32_t)(((int64_t)fq * hi) >> 15), -131071, 131071);
                mf.low[c] = clamp(mf.low[c] + (int32_t)(((int64_t)fq * mf.band[c]) >> 15), -131071, 131071);
                x = f->f0 < 0 ? x - mf.low[c] - (int32_t)(((int64_t)mf.band[c] * f->damp * 655) >> 15) : mf.low[c];
            }
            x = (int32_t)(((int64_t)(x + hiss) * g) >> 15);
            x = clamp(x * (int32_t)f->lvl >> 6, -98303, 98303);
            a = in < 0 ? -in : in;
            if (a > peak)
                peak = a;
            io[c][i] = in + (int32_t)(((int64_t)(x - in) * mf.mix) >> 15);
        }
    }
    peak = peak > 32767 ? 32767 : peak;
    mf.hiss += peak > mf.hiss ? (peak - mf.hiss) >> 3 : (peak - mf.hiss) >> 7;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS: REC, a looper as a pedal is one: what was played, when it was played, nothing moved onto a grid. It keeps notes and
 * drum hits, not sound, so it costs 3 KB. What the keys, the arp or MIDI played on track 1 comes back on track 3, which has
 * a copy of the sound (its own is put back after), so another sound can go on top. Plucks over a drone (track 2) and drums
 * come back where they were. Recorded while the beat runs, a loop is a whole number of the beat's bars and follows its tempo.
 * All but the four functions for the buttons runs in the audio ISR. Included by xl_ui.c. */
#define XL_LP_N 256u
#define XL_LP_MAX (60u * FS)
#define XL_LP_TRK 2u
typedef struct { uint32_t t, dur; uint8_t src, note, vel; } xl_ev_t;   /* src: the track; 3: a drum, note its lane. dur 0: a hit */
#define XL_LP_OPEN 0xFFFFFFFFu
static xl_ev_t xl_ev[XL_LP_N];
static volatile uint8_t xl_lp;                       /* 0 none, 1 waiting for the first note, 2 recording, 3 playing */
static struct {
    volatile uint32_t n, pos, cnt, len, lag, edge_pos, edge_cnt;   /* events; samples and beat steps into it; its length; ... */
    uint32_t since, steps, q;                        /* since the beat's last step; its length in steps; a tempo's remainder */
    volatile uint8_t sync, out;                      /* it goes with the beat; its own notes are being played */
    uint8_t btn, beat;
    int32_t bpm;                                     /* the tempo it was played at */
    struct { uint8_t trk, note; uint32_t left; } on[8];
} lp;

static uint8_t xl_arp_in;                            /* the arp is playing this one (xl_arper) */
static void xl_loop_in(uint32_t src, uint32_t note, uint32_t vel)   /* seq.c input_on, input_off_now; the drum keys. vel 0: let go */
{
    uint32_t i;
    if (vel && xl_sun && !src) {                     /* TOUCH GRASS: whose note it is */
        if (xl_arp_in) {
            xl_bed_n[note >> 5 & 3u] |= 1u << (note & 31u);
        } else {
            xl_bed_n[note >> 5 & 3u] &= ~(1u << (note & 31u));
            xl_played = 1;
        }
    }
    if (!xl_lp || xl_lp > 2u || lp.out || !xl_on || src == XL_LP_TRK || xl_lull)
        return;
    if (xl_lp == 1u) {
        if (!vel)
            return;
        lp.n = lp.cnt = 0;                           /* it starts here, or with the beat's step just past */
        lp.sync = xl_beat;
        lp.pos = xl_beat ? lp.since : 0u;
        lp.bpm = song.g[G_BPM];
        xl_lp = 2;
    }
    if (vel) {
        if (lp.n < XL_LP_N) {
            xl_ev_t *e = &xl_ev[lp.n];
            e->t = lp.pos;
            e->dur = src == TRK_DRUM ? 0u : XL_LP_OPEN;
            e->src = (uint8_t)src, e->note = (uint8_t)note, e->vel = (uint8_t)vel;
            lp.n++;
        }
        return;
    }
    for (i = lp.n; i--;)
        if (xl_ev[i].src == src && xl_ev[i].note == note && xl_ev[i].dur == XL_LP_OPEN) {
            xl_ev[i].dur = lp.pos - xl_ev[i].t + CTL;
            return;
        }
}
static void xl_loop_end(uint32_t i)                  /* a note of its own ends */
{
    if (lp.on[i].left)
        input_off(&trk[lp.on[i].trk], lp.on[i].note);
    lp.on[i].left = 0;
}
static void xl_loop_play(uint32_t a, uint32_t b)     /* everything from a up to b */
{
    uint32_t i, k, s;
    for (i = 0; i < lp.n; i++) {
        const xl_ev_t *e = &xl_ev[i];
        if (e->t < a || e->t >= b)
            continue;
        if (e->src == TRK_DRUM) {
            xl_hit(e->note, e->vel);
            continue;
        }
        s = e->src ? e->src : XL_LP_TRK;
        for (k = 0; k < 8u && !(lp.on[k].left && lp.on[k].trk == s && lp.on[k].note == e->note); k++)
            ;
        for (k = k < 8u ? k : 0u; k < 7u && lp.on[k].left && !(lp.on[k].trk == s && lp.on[k].note == e->note); k++)
            ;
        xl_loop_end(k);
        lp.on[k].trk = (uint8_t)s;
        lp.on[k].note = e->note;
        lp.on[k].left = e->dur;
        input_on(&trk[s], e->note, e->vel);
    }
}
static void xl_looper(uint32_t n, uint32_t step)     /* once a block; step: xl_drummer's */
{
    uint32_t i, a = n, down = fm1_in.buttons >> panel.btn[B_REC] & 1u, start = xl_beat && !lp.beat;
    lp.beat = xl_beat;
    if (down && !lp.btn)                             /* (a press counts from here, not from when the main loop sees it) */
        lp.edge_pos = lp.pos, lp.edge_cnt = lp.cnt;
    lp.btn = (uint8_t)down;
    lp.since = step ? 0u : lp.since + n;
    if (xl_lp == 2u) {
        if (!xl_beat)
            lp.sync = 0;
        if (step)
            lp.cnt++;
        if (lp.pos < XL_LP_MAX)
            lp.pos += n;
    }
    if (xl_lp != 3u) {
        for (i = 0; i < 8u; i++)
            xl_loop_end(i);
        return;
    }
    if (lp.sync) {
        lp.q += n * (uint32_t)song.g[G_BPM];
        a = lp.q / (uint32_t)lp.bpm;
        lp.q %= (uint32_t)lp.bpm;
    }
    a += lp.lag;
    lp.lag = 0;
    for (i = 0; i < 8u; i++)
        if (lp.on[i].left && lp.on[i].left <= a)
            xl_loop_end(i);
        else if (lp.on[i].left)
            lp.on[i].left -= a;
    lp.out = 1;
    if (lp.sync && xl_beat) {                        /* the beat's own steps say when it comes round */
        if (step && (start || ++lp.cnt >= lp.steps)) {
            if (!start)
                xl_loop_play(lp.pos, lp.len);
            lp.pos = lp.cnt = 0;
        }
        xl_loop_play(lp.pos, lp.pos + a);
        lp.pos += a;
    } else {
        xl_loop_play(lp.pos, lp.pos + a);
        if ((lp.pos += a) >= lp.len) {
            lp.pos = (lp.pos - lp.len) % lp.len;
            lp.cnt = 0;
            xl_loop_play(0, lp.pos);
        }
    }
    lp.out = 0;
}

/* ---- for the buttons, in the main loop */
static struct { int16_t p[P_COUNT]; uint8_t engine, preset, user, fm6[sizeof fm6_patch[0]], kept; } xl_t3;   /* track 3's own sound */
static int xl_loop_param(uint32_t i) { return !(i >= P_SLEN && i <= P_SGATE); }   /* (its pattern's stay) */
UI_SMALL static void xl_t3_set(const int16_t *p, uint32_t engine, uint32_t preset, uint32_t user, const uint8_t *fm6)
{
    track_t *t = &trk[XL_LP_TRK];
    uint32_t i;
    fm1_irq_off();
    locks_restore(t);
    sound_change(t);
    t->eng_req = (uint8_t)engine;
    t->preset = (uint8_t)preset;
    t->user = (uint8_t)user;
    for (i = 0; i < P_COUNT; i++)
        if (xl_loop_param(i))
            t->p[i] = p[i];
    panic_req |= 1u << XL_LP_TRK;
    fm1_irq_on();
    fm6_set_patch(XL_LP_TRK, fm6);
}
UI_SMALL static void xl_loop_off(void)
{
    xl_lp = 0;
    if (xl_t3.kept)
        xl_t3_set(xl_t3.p, xl_t3.engine, xl_t3.preset, xl_t3.user, xl_t3.fm6);
    xl_t3.kept = 0;
}
/* REC again: it goes round. Returns which tracks it has (a bit each), 0: nothing to loop */
UI_SMALL static uint32_t xl_loop_close(void)
{
    const track_t *t = &trk[XL_LP_TRK];
    uint32_t i, end = lp.edge_pos, has = 0, len, steps = 0, d = XL_KIT[xl_kit % XL_NKIT].len;
    if (end > lp.pos || lp.pos - end > FS / 4u)      /* (a minute is up: no press) */
        end = lp.pos, lp.edge_cnt = lp.cnt;
    if (xl_lp != 2u || !lp.n || end < FS / 4u) {
        xl_loop_off();
        return 0;
    }
    memcpy(xl_t3.p, t->p, sizeof xl_t3.p);
    xl_t3.engine = t->eng_req, xl_t3.preset = t->preset, xl_t3.user = t->user;
    memcpy(xl_t3.fm6, fm6_patch[XL_LP_TRK], sizeof xl_t3.fm6);
    xl_t3.kept = 1;
    xl_t3_set(trk[0].p, trk[0].eng_req, trk[0].preset, trk[0].user, fm6_patch[0]);
    fm1_irq_off();
    len = end;
    if (lp.sync) {
        steps = (lp.edge_cnt + d / 2u) / d * d;
        if (!steps)
            steps = d;
        len = steps * ((uint32_t)FS * 15u / (uint32_t)lp.bpm);
    }
    for (i = 0; i < lp.n; i++) {
        xl_ev_t *e = &xl_ev[i];
        if (e->dur == XL_LP_OPEN)
            e->dur = end > e->t ? end - e->t : CTL;
        if (e->dur >= len)
            e->dur = len - 1u;
        e->t %= len;
        has |= 1u << e->src;
    }
    lp.len = len;
    lp.steps = steps;
    lp.q = 0;
    if (steps ? lp.cnt >= steps : 1) {               /* it is round already, by as much as we are late */
        lp.lag = lp.pos > len ? lp.pos - len : 0u;
        lp.pos = 0;
        lp.cnt = steps ? lp.cnt - steps : 0u;
    }
    xl_lp = 3;
    fm1_irq_on();
    return has;
}

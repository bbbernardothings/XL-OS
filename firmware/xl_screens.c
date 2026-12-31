/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS: the looks. Every screen is a card from one deck, drawn from printed plates that are out of copyright: Pamela
 * Colman Smith's tarot (1909) and Ernst Haeckel's Kunstformen der Natur (1904), cut by tools/cuts.py into xl_art.h.
 * The plates carry the detail; the code only moves them, by what is played. Interface: xl_screen.h. */
#include "xl_art.h"

#define XL_BONE RGB(236, 230, 214)                   /* (xl_ui.c prints the memes on it) */

/* ---- tools ---- */
static uint32_t xl_hash(uint32_t a) { a ^= a >> 15; a *= 0x2C1B3C6Du; a ^= a >> 12; a *= 0x297A2D39u; return a ^ a >> 15; }
static int32_t xl_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t xl_max(int32_t a, int32_t b) { return a > b ? a : b; }
static int32_t xl_abs(int32_t a) { return a < 0 ? -a : a; }
static int32_t xl_row0(int32_t y) { return xl_max(y, -cv_oy); }                       /* the band's part of y .. */
static int32_t xl_row1(int32_t y) { return xl_min(y, (int32_t)cv_h - cv_oy); }
#define BIT(b, i) ((b)[(uint32_t)(i) >> 3] >> ((uint32_t)(i) & 7u) & 1u)

static struct {                                     /* what the moving parts remember, changed at band 0 only */
    uint32_t ms;
    int32_t lv, hit, was;                           /* the level, smoothed; a jump in it, dying away: 0..255 */
    int32_t rise[8];                                /* the stones, out of the ground: 0..256 */
    int32_t scroll;                                 /* the feed, px * 16 */
    struct { uint32_t ms; uint8_t x; } fly[8];      /* TOUCH GRASS: a light for each note, on its way up */
    uint8_t flies, had[4], nhad;
    uint32_t steps;
} xs;
static void xl_follow(const xl_view_t *v)
{
    int32_t l = v->level, dt;
    if (v->band) return;
    dt = v->ms - xs.ms > 200u ? 200 : (int32_t)(v->ms - xs.ms);
    xs.ms = v->ms;
    if (l > xs.was + 24) xs.hit = xl_min(255, xs.hit + 2 * (l - xs.was));
    else xs.hit -= xs.hit * dt / 260 + (xs.hit > 0);
    xs.was = l;
    xs.lv += (l - xs.lv) * dt / (l > xs.lv ? 300 : 900);
}

/* a cut (sx, sy, w, h) of a picture at x, y */
static void xl_cut(const xl_art_t *a, int32_t sx, int32_t sy, int32_t w, int32_t h, int32_t x, int32_t y, uint16_t c)
{
    const uint8_t *b = xl_art(a);
    int32_t r, i, r1 = xl_row1(y + h);
    for (r = xl_row0(y); r < r1; r++) {
        int32_t o = (sy + r - y) * a->w + sx;
        for (i = 0; i < w; i++) if (BIT(b, o + i)) cv_pset(x + i, r, c);
    }
}
/* a whole picture that NODS: the part around cx, from the top down to y1, sinks by n px and squashes the neck */
static void xl_nod(const xl_art_t *a, int32_t x, int32_t cx, int32_t half, int32_t y1, int32_t n, const int16_t *sway,
                   uint16_t c)
{
    const uint8_t *b = xl_art(a);
    int32_t r, i, e = xl_row1(a->h);
    for (r = xl_row0(0); r < e; r++) {
        int32_t k = r < y1 ? n * 256 * (y1 - r) / y1 : 0, s = sway ? sway[r] >> 12 : 0;
        for (i = 0; i < a->w; i++) {
            int32_t d = xl_abs(i - cx) - half, sy = r;
            if (k && d < 32) sy = r - ((d > 0 ? k * (32 - d) / 32 : k) >> 8);
            if (sy >= 0 && BIT(b, sy * a->w + i)) cv_pset(x + i + s, r, c);
        }
    }
}
/* the card's foot: its number and its name, as on the printed ones */
static void xl_foot(const xl_view_t *v, const char *num, const char *s)
{
    int32_t w = text_w(&FONT_S, num) + 14 + text_w(&FONT_S, s), x = (240 - w) / 2;
    cv_rect(0, 212, 240, 28, 0);
    cv_rect(0, 213, 240, 1, v->acc);
    x = cv_text(x, 219, &FONT_S, num, v->dim) + 5;
    cv_rect(x, 226, 3, 3, v->acc);
    cv_text(x + 9, 219, &FONT_S, s, v->acc);
}
static char *xl_num(char *p, uint32_t n)             /* writes n, returns the end */
{
    char t[10];
    uint32_t k = 0;
    do t[k++] = (char)('0' + n % 10u); while ((n /= 10u) && k < 10u);
    while (k) *p++ = t[--k];
    *p = 0;
    return p;
}
static void xl_centre(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text((240 - text_w(f, s)) / 2, y, f, s, c); }

/* ---- AMBIENT: The Moon. She bobs, very slowly; the drops fall, more for every note held; the sea is the sound */
static void xl_moon(const xl_view_t *v)
{
    int32_t i, n = 6 + 5 * v->nnote, bob = (isin(v->ms / 9u) * 3) >> 15;
    xl_follow(v);
    for (i = 0; i < 40; i++) {                       /* stars, each with its own slow blink */
        uint32_t h = xl_hash(i * 77 + 5);
        int32_t x = h % 240u, y = (h >> 8) % 130u;
        if ((x < 48 || x > 212) && ((v->ms >> 9) + h) % 7u) cv_pset(x, y, (h >> 20) & 1u ? v->dim : v->acc);
    }
    xl_cut(&A_MOON, 0, 100, 212, 100, 14, 100, mix565(v->dim, v->acc, 90));
    cv_rect(48, 100, 140, 42, 0);
    xl_cut(&A_MOON, 28, 0, 168, 142, 42, 2 + bob + xs.lv / 40, mix565(v->acc, v->ink, xs.lv));
    for (i = 0; i < n; i++) {
        uint32_t h = xl_hash(i), p = v->ms / (14u + (h >> 9) % 12u) + (h >> 4);
        int32_t x = 50 + h % 134u + (isin(p * 6u) >> 14), y = 128 + p % 62u;
        cv_rect(x, y, 2, 4, v->ink), cv_pset(x + 1, y - 1, v->ink), cv_pset(x + 2, y + 1, v->ink);
    }
    for (i = 0; i < 239; i++) {
        int32_t y = 205 + (v->wave[i] >> 12), z = 205 + (v->wave[i + 1] >> 12);
        cv_rect(i, xl_min(y, z), 1, xl_abs(y - z) + 1, v->acc);
    }
    xl_foot(v, "XVIII", v->sound);
}

/* ---- DRONE: Judgement. The angel sounds the drone; every held note is a gravestone that comes up out of the ground */
static const char *const XL_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
UI_SMALL static void xl_judgement(const xl_view_t *v)
{
    int32_t i, n = v->nnote > 8u ? 8 : v->nnote, w = n > 6 ? 28 : n > 4 ? 32 : 40, r;
    char t[24] = "RIP ", *p = t + 4;
    xl_follow(v);
    if (!v->band) for (i = 0; i < 8; i++) xs.rise[i] += i < n ? xl_max(1, (256 - xs.rise[i]) / 4) * (xs.rise[i] < 256) : -xs.rise[i];
    xl_nod(&A_ANGEL, 0, 118, 34, 84, 2 + ((isin(v->ms / 5u) * (n ? 3 : 1)) >> 15) + xs.lv / 50, 0, mix565(v->acc, v->ink, xs.lv / 2));
    for (i = 0; n && i < 3; i++) {                   /* what comes out of the trumpet */
        r = 14 + (int32_t)((v->ms / 24u + i * 26u) % 78u);
        vis_circle(122, 154, r, 0), vis_circle(122, 154, r + 1, r < 50 ? v->ink : v->dim);
    }
    cv_rect(0, 151, 240, 61, 0);
    for (i = 0; i < n; i++) {
        int32_t x = 120 + (2 * i - n) * (w + (n > 7 ? 1 : 5)) / 2 + 2, h = 52 * xs.rise[i] / 256, y = 206 - h, m = w / 2;
        int32_t s = v->wave[i * 31] >> 13;           /* they tremble with the sound */
        const char *nm = XL_NOTE[v->note[i] % 12u];
        x += s;
        for (r = 0; r < h; r++) {                    /* an arched stone, its edge lit from the left */
            int32_t in = r < m ? m : 0, q = 0;
            if (in) { int32_t d = m - r; while (q < m && (m - q) * (m - q) + d * d > m * m) q++; }
            cv_rect(x + q, y + r, w - 2 * q, 1, 0);
            cv_rect(x + q, y + r, r < 2 ? w - 2 * q : 2, 1, v->ink);
            cv_rect(x + w - q - 3, y + r, 3, 1, v->dim);
            if (r > 24 && xl_hash(r * 7 + i) % 5u == 0) cv_pset(x + 4 + xl_hash(r + i) % (w - 9u), y + r, v->dim);
        }
        if (h > 14) cv_rect(x + m - 1, y + 7, 2, xl_min(11, h - 10), v->acc), cv_rect(x + m - 4, y + 10, 8, 2, v->acc);
        if (h > 40) cv_text(x + (w - text_w(&FONT_S, nm)) / 2, y + 23, &FONT_S, nm, v->acc);
    }
    for (i = 0; i < 240; i += 3) {                   /* the turf in front */
        r = 2 + xl_hash(i) % 6u;
        cv_line(i, 211, i + (int32_t)(xl_hash(i + 9) % 5u) - 2, 210 - r, v->dim);
    }
    if (!n) xl_centre(176, &FONT_S, v->ed->idle, v->dim);
    if (v->chord && n) {                             /* RIP F MAJ 7 */
        const char *q = XL_NOTE[v->note[0] % 12u];
        while (*q) *p++ = *q++;
        *p++ = ' ';
        for (q = v->chord; (*p++ = *q++);) {}
    } else {
        const char *q = n == 1 ? " NOTE" : " NOTES";
        p = xl_num(p, n);
        while ((*p++ = *q++)) {}
    }
    xl_foot(v, "XX", n ? t : v->sound);
}

/* ---- POST ROCK: The Tower. Quiet is dark; it lights up as the sound builds, and a hit brings the lightning */
static void xl_tower(const xl_view_t *v)
{
    int32_t i, k, x, y, fl, sh;
    uint32_t q = v->ms / 70u;
    uint16_t c;
    xl_follow(v);
    fl = xs.hit > 150;
    sh = xs.hit > 20 ? (int32_t)(xl_hash(q) % 5u) - 2 : 0;
    c = fl ? 0 : xs.lv < 110 ? mix565(v->dim, v->acc, xs.lv * 256 / 110) : mix565(v->acc, v->ink, (xs.lv - 110) * 256 / 146);
    if (fl) cv_rect(0, 0, 240, 212, v->ink);
    for (i = 0; i < 2; i++) {                        /* the clouds go on past the card, drifting */
        x = (int32_t)(v->ms / 160u) % 50;
        xl_cut(&A_TOWER, i ? 130 : 0, i ? 100 : 60, i ? 58 : 60, 50, i ? 196 - x / 2 : x / 2 - 30, i ? 20 : 130, fl ? 0 : v->dim);
    }
    xl_cut(&A_TOWER, 0, 62, 188, 150, 26, 62, c);
    k = xs.lv / 24;                                  /* the crown lifts off */
    xl_cut(&A_TOWER, 0, 0, 188, 62, 26 + sh, -k, c);
    if (xs.hit > 60) for (i = 0; i < 2; i++) {
        x = 30 + xl_hash(q / 2u + i) % 180u, y = 0;
        while (y < 150) {
            int32_t nx = x + (int32_t)(xl_hash(q / 2u * 31u + y + i) % 41u) - 20, ny = y + 14 + xl_hash(y + q / 2u) % 14u;
            vis_thick(x, y, nx, ny, fl ? 0 : v->ink), cv_line(x + 2, y, nx + 2, ny, fl ? 0 : v->ink);
            x = nx, y = ny;
        }
    }
    for (i = 0; i < 6 + xs.lv / 6; i++) {            /* sparks */
        uint32_t h = xl_hash(i * 13 + 1), p = v->ms / (6u + h % 9u) + (h >> 7);
        cv_rect(h % 240u, p % 212u, 2, 3, fl ? 0 : (h >> 11) & 1u ? v->acc : v->ink);
    }
    xl_foot(v, "XVI", v->sound);
}

/* ---- PSYCH: Haeckel's radiolarian, folded into a kaleidoscope, breathing, turning, its rings of colour moving out */
static void xl_radio(const xl_view_t *v)
{
    const uint8_t *b = xl_art(&A_RADIO);
    int32_t x, y, y1 = xl_row1(212), co, si, amp;
    uint32_t t = v->ms;
    uint16_t col[4];
    xl_follow(v);
    co = icos(t / 40u) >> 5, si = isin(t / 40u) >> 5;
    amp = 14 + xs.lv / 3 + v->knob[3] / 3;
    col[0] = v->dim, col[1] = v->acc, col[2] = v->ink, col[3] = v->acc;
    for (y = xl_row0(0); y < y1; y++)
        for (x = 0; x < 240; x++) {
            int32_t dx = x - 120, dy = y - 106, ax = xl_abs(dx), ay = xl_abs(dy), r, z, u, w;
            r = ax > ay ? ax + (ay * 3 >> 3) : ay + (ax * 3 >> 3);
            z = 200 + (isin((uint32_t)(r * 9) - t / 3u) * amp >> 15);    /* the ripple: near or far, 256 = as printed */
            u = ((ax * co - ay * si) >> 10) * z >> 8, w = ((ax * si + ay * co) >> 10) * z >> 8;
            u = 97 + u, w = 121 - w;
            if (u < 0) u = -u;                       /* past the edge: back again */
            if (w < 0) w = -w;
            if (u > 211) u = 422 - u;
            if (w > 211) w = 422 - w;
            if ((uint32_t)u < 212u && (uint32_t)w < 212u && BIT(b, w * 212 + u)) cv_pset(x, y, col[((uint32_t)r * 2u - t / 24u) >> 5 & 3u]);
        }
    xl_foot(v, "0", v->sound);
}

/* ---- IDM: the Wheel of Fortune as a sequencer. Its rings click round against each other, 5 in 8 and 3 in 8 */
static void xl_wheel(const xl_view_t *v)
{
    const uint8_t *b = xl_art(&A_WHEEL);
    int32_t x, y, y1 = xl_row1(212), s[2], c[2], i;
    uint32_t per = 300u - 2u * v->knob[3], st = v->ms / per, in = v->ms % per, a, e, o;
    xl_follow(v);
    e = in < 90u ? in * 128u / 90u : 128u;           /* a click: an eighth of a turn, quickly, then still */
    a = st * 5u / 8u, o = (st + 1u) * 5u / 8u;
    a = a * 128u + (o - a) * e;
    c[0] = icos(a) >> 5, s[0] = isin(a) >> 5;
    a = st * 3u / 8u, o = (st + 1u) * 3u / 8u;
    a = 0u - (a * 128u + (o - a) * e);
    c[1] = icos(a) >> 5, s[1] = isin(a) >> 5;
    for (y = xl_row0(0); y < y1; y++)
        for (x = 0; x < 240; x++) {
            int32_t dx = x - 120, dy = y - 106, d = dx * dx + dy * dy, k, u, w;
            if (d > 96 * 96) {
                if (x >= 18 && x < 222 && BIT(b, xl_min(211, xl_max(0, y + 4)) * 212 + x - 18)) cv_pset(x, y, v->dim);
                continue;
            }
            k = d < 66 * 66;
            u = 102 + ((dx * c[k] + dy * s[k]) >> 10), w = 110 + ((dy * c[k] - dx * s[k]) >> 10);
            if (BIT(b, w * 212 + u)) cv_pset(x, y, k ? mix565(v->acc, v->ink, xs.lv) : v->acc);
        }
    for (i = 0; i < 8; i++) {                        /* the steps, and where it is */
        int32_t px = 120 + (isin(i * 128u) * 103 >> 15), py = 106 - (icos(i * 128u) * 103 >> 15), on = (st & 7u) == (uint32_t)i;
        cv_rect(px - 4, py - 4, 9, 9, 0), cv_rect(px - 2 - on, py - 2 - on, 5 + 2 * on, 5 + 2 * on, on ? v->ink : v->dim);
    }
    xl_foot(v, "X", v->sound);
}

/* ---- GLITCH: The Hanged Man, in slices that will not stay put; now and then he is the right way up */
static void xl_hanged(const xl_view_t *v)
{
    const uint8_t *b = xl_art(&A_HANGED);
    uint32_t q = v->ms / 90u, up = xl_hash(v->ms / 1400u) % 4u == 0;
    int32_t y, x, y1 = xl_row1(212), amp;
    xl_follow(v);
    amp = 2 + xs.lv / 8 + xs.hit / 4;
    for (y = 0; y < y1; ) {
        uint32_t h = xl_hash(q * 64u + y);
        int32_t e = xl_min(y1, y + 5 + (h & 31u)), go = (h >> 6 & 7u) * 32u < (uint32_t)(40 + xs.lv), dx, neg, src;
        dx = go ? (int32_t)((h >> 10) % (2u * amp + 1u)) - amp : 0;
        neg = go && (h >> 20 & 15u) == 0;
        src = go && (h >> 24 & 7u) == 0 ? 30 : 0;    /* a slice from somewhere else */
        for (; y < e; y++) {
            int32_t sy = up ? 211 - y : y;
            if (y + cv_oy < 0) continue;
            sy = (sy + src) % 212;
            for (x = 0; x < 240; x++) {
                int32_t sx = x - dx;
                if ((uint32_t)sx < 240u && BIT(b, sy * 240 + sx) != (uint32_t)neg) cv_pset(x, y, neg ? v->dim : v->acc);
                else if (go && dx && (uint32_t)(sx - dx) < 240u && !((x + y) & 1) && BIT(b, sy * 240 + sx - dx)) cv_pset(x, y, v->ink);
            }
        }
    }
    xl_foot(v, "XII", v->sound);
}

/* ---- BASS: The Devil. He nods. The note itself shakes him */
static void xl_devil(const xl_view_t *v)
{
    int32_t i;
    xl_follow(v);
    xl_nod(&A_DEVIL, 0, 119, 62, 120, xs.hit / 16 + (v->nnote ? (isin(v->ms * 1024u / 700u) + 32768) * 13 >> 16 : 0), v->wave,
           mix565(v->acc, v->ink, xs.hit / 2));
    for (i = 0; i < 84; i++)                         /* the string, across his belly */
        cv_rect(80 + i, 178 + (v->wave[i * 2] * (i < 42 ? i : 84 - i) / 42 >> 11), 1, 3, 0);
    xl_foot(v, "XV", v->sound);
}

/* ---- DRUMS: Death, from the Tarot de Marseille, bent over his kit. He nods to the kick; the sixteen skulls are the white
 * keys' sounds, left to right, and jump when they are hit; the line under them is the bar going by */
static void xl_reaper(const xl_view_t *v)
{
    int32_t i, x, y, h, kick = xl_max(v->pad[0], v->pad[1]), w = v->nstep ? v->nstep : 16;
    uint16_t c;
    xl_follow(v);
    xl_nod(&A_REAPER, 0, 160, 36, 92, kick / 22, 0, mix565(v->acc, v->ink, kick / 2));
    cv_rect(0, 171, 240, 41, 0);
    for (i = 0; i < 16; i++) {
        h = v->pad[i];
        x = 1 + i * 15, y = 185 - h / 18;
        c = mix565(v->dim, h > 120 ? v->ink : v->acc, xl_min(256, h * 2));
        cv_rect(x + 2, y, 9, 1, c), cv_rect(x + 1, y + 1, 11, 7, c), cv_rect(x + 2, y + 8, 9, 1, c);
        cv_rect(x + 3, y + 9, 7, 4 + h / 60, c);     /* the jaw drops */
        cv_rect(x + 3, y + 4, 3, 3, 0), cv_rect(x + 7, y + 4, 3, 3, 0), cv_rect(x + 6, y + 8, 1, 1, 0);
        cv_rect(x + 5, y + 10, 1, 9, 0), cv_rect(x + 7, y + 10, 1, 9, 0);
    }
    for (i = 0; i < w; i++) {
        int32_t on = v->beat && i == v->step;
        cv_rect(2 + i * 236 / w, on ? 205 : 206, xl_max(1, 236 / w - 2), on ? 5 : 2, on ? v->ink : i & 3 ? v->dim : v->acc);
    }
    xl_foot(v, "XIII", v->sound);
}

/* ---- DOOMSCROLL: the Nine of Swords. 3 am, up in bed, and the feed comes down as swords: one for each note it plays */
static const char *const XL_POST[3][16] = {          /* by edition: eight for the evening, eight for when it gets worse */
    {"NEW PEDAL DROP", "AI WROTE THIS DRONE", "YOUR EX GOT A MODULAR", "ONLY 600 QUID",
     "SLEEP IS A SKILL ISSUE", "C MINOR SZN IS BACK", "WE NEED TO TALK (1/94)", "YOU ARE 40",
     "IS THIS A LUMP", "EVERYONE IS IN JAPAN", "10 SIGNS ITS OVER", "NOBODY LIKED YOUR DRONE",
     "THE SEA IS TOO WARM", "VINYL IS OUT AGAIN", "STILL UP? SAME", "THE BASS WAS NEVER IN TUNE"},
    {"3 AM FEED HITS", "LIL BRO WONT NAP", "NAPPY GAVE ME THE ICK", "ONESIE DRIP CHECK",
     "SLEEP IS A SKILL ISSUE", "HE SAID DADA. ATE", "MOGGED BY A BABY", "DADMAXXING DAY 1",
     "IS IT TEETH OR IS IT ME", "OTHER BABIES SLEEP. FR", "RASH: 40 PICTURES", "MY LAST GIG WAS IN MARCH",
     "HE LEARNED NO", "SOFT PLAY. CRASHING OUT", "UP AGAIN. NO CAP", "HE WILL BE 18 IN A SEC"},
    {"NEW PEDAL DROP", "AI WROTE THIS DRONE", "YOUR EX GOT A MODULAR", "ONLY 600 QUID",
     "SLEEP IS A SKILL ISSUE", "C MINOR SZN IS BACK", "WE NEED TO TALK (1/94)", "TOUCH GRASS LOL",
     "KNEE STRETCHES (EASY)", "KNEE STRETCHES (REAL)", "SOLD. YOU HESITATED", "ITS YOUR POSTURE",
     "THAT PEDAL IS 900 NOW", "BACK PAIN: A THREAD", "KIDS CALL YOU UNC", "GRIMACE HAS UNFOLLOWED"}};
static const char *const XL_DIED[3][2] = {{"THE PHONE IS DEAD", "LISTEN TO THE ROOM"}, {"PHONE DIED. RIP", "GO TO SLEEP, KING"},
                                          {"0%. LIKE THE KNEE", "PLAY THE GUITAR"}};
UI_SMALL static void xl_nine(const xl_view_t *v)
{
    static const int32_t BX[2][8] = {{82, 86, 98, 108, 143, 168, 183, 150}, {0, 28, 50, 82, 150, 240, 240, 0}};
    static const int32_t BY[2][8] = {{155, 120, 82, 59, 33, 28, 70, 140}, {138, 138, 152, 155, 134, 140, 212, 212}};
    int32_t i, k, px[8], py[8], off, top;
    char t[32] = "DOOMSCROLL ";
    static uint8_t mood[16];                         /* what each post was when it came: a row keeps its words */
    static uint32_t seen;
    const char *const *post = XL_POST[v->edition % 3u];
    uint32_t fl = v->mood < 5u ? xl_hash(v->ms / (110u - v->mood * 18u)) % 5u : v->mood == 5u ? v->ms / 90u & 1u : 0u;
    xl_follow(v);
    if (!v->band) {
        k = (int32_t)(v->posts & 0xFFFFu) * 26 * 16;
        if (xl_abs(k - xs.scroll) > 26 * 16 * 6) xs.scroll = k;
        xs.scroll += (k - xs.scroll + 3) / 4;
    }
    top = xs.scroll >> 4;
    off = top % 26;
    k = top / 26 + 9;
    if ((uint32_t)k < seen || (uint32_t)k - seen > 16u) seen = (uint32_t)k > 16u ? (uint32_t)k - 16u : 0u;
    for (; seen < (uint32_t)k; seen++) mood[seen & 15u] = v->mood;
    for (i = -1; i < 7 && v->mood < 6u; i++) {
        uint32_t n = (uint32_t)(top / 26 + i + 1);
        int32_t y = i * 26 + 26 - off;
        if (n & 1u) xl_cut(&A_DOOM, 0, 0, 240, 25, 0, y, v->acc);
        else {
            uint32_t bad = mood[n & 15u], j = n >> 1 & 7u;
            cv_text(8, y + 5, &FONT_S, post[bad > 2u || (bad == 2u && (j & 1u)) ? j + 8u : j], v->ink);
        }
    }
    if (v->mood == 6u)
        for (i = 0; i < 2; i++) cv_text(8, 5 + i * 18, &FONT_S, XL_DIED[v->edition % 3u][i], i ? v->dim : v->ink);
    for (k = 0; k < 2; k++) {
        for (i = 0; i < 8; i++) px[i] = BX[k][i] * 16, py[i] = BY[k][i] * 16;
        vis_poly(px, py, 8, 0);
    }
    xl_cut(&A_DOOM, 0, 28, 240, 184, 0, 28, v->acc);
    cv_rect(187, 46, 16, 27, 0), cv_rect(188, 47, 13, 24, v->ink), cv_rect(190, 50, 9, 17, v->mood == 6u ? 0 : fl ? v->acc : v->dim);   /* the phone */
    for (i = 0; i < 4 && v->mood < 6u; i++) cv_rect(191, 51 + (i * 5 + 20 - off / 2) % 15, 7, 2, 0);
    for (i = 0; i < 3 && fl; i++) cv_line(185, 52 + i * 8, 178, 50 + i * 9, v->ink);                                 /* its light */
    xl_num(t + 11, v->batt);
    for (i = 11; t[i]; i++) ;
    t[i] = '%', t[i + 1] = 0;
    xl_foot(v, "IX", t);
}

/* ---- BRAINROT: an exquisite corpse. Head, body and legs from different cards, spun like a fruit machine; then the word */
UI_SMALL static void xl_corpse(const xl_view_t *v)
{
    int32_t r, k;
    xl_follow(v);
    for (r = 0; r < 3; r++) {
        uint32_t stop = 60u + 90u * r, n = v->t < stop ? v->t / 60u + r : xl_hash(v->seed + r);
        const uint8_t *b = xl_art(&A_CORPSE);
        int32_t y, x, y0 = r * 71, y1 = xl_row1(y0 + 70), jolt = v->t < stop ? (int32_t)(v->t * 3u % 70u) : 0;
        int32_t col = (n & 1u) * 120, mir = n >> 1 & 1u;
        for (y = xl_row0(y0); y < y1; y++)
            for (x = 0; x < 240; x++) {
                int32_t cell = (x + 60) / 120, u = (x + 60) % 120, m = mir ^ (cell & 1 ? 0 : 1);
                int32_t sy = r * 80 + 5 + (y - y0 + jolt) % 70;
                if (BIT(b, sy * 240 + col + (m ? 119 - u : u))) cv_pset(x, y, cell == 1 ? (v->t < stop ? v->acc : v->ink) : v->dim);
            }
    }
    if (v->t > 200u && v->word) {                    /* stamped over it */
        const felucca_font_t *f = text_w(&FONT_L, v->word) < 220 ? &FONT_L : &FONT_S;
        int32_t w = text_w(f, v->word) + 20, h = f == &FONT_L ? 40 : 26, x = (240 - w) / 2, y = 154 + (v->t < 280u ? 4 : 0);
        k = xl_hash(v->t / 60u) % 3u;
        cv_rect(x - 4, y - 4, w + 8, h + 8, 0), cv_rect(x, y, w, h, v->t < 280u ? v->ink : v->acc);
        cv_text(x + 10 + k, y + (h - (f == &FONT_L ? 32 : 16)) / 2, f, v->word, 0);
    }
    xl_foot(v, "?", v->rot ? v->rot : "BRAINROT");
}

/* ---- TOUCH GRASS: the Sun goes down behind the knight of the Four of Swords, and the grass takes them. The only green */
UI_SMALL static void xl_rest(const xl_view_t *v)
{
    const uint16_t G1 = RGB(92, 158, 62), G2 = RGB(46, 92, 40), G3 = RGB(24, 52, 26);
    int32_t p = 256 - (int32_t)(xl_min((int32_t)v->left, 60000) / 235), i, sun = 6 + p * 150 / 256;   /* 0 .. 256 */
    char t[8], *e;
    xl_follow(v);
    for (i = 0; i < 50; i++) {                       /* the stars come out */
        uint32_t h = xl_hash(i * 31 + 7);
        if ((int32_t)(h >> 24) < p * 2 - 200) cv_pset(h % 240u, (h >> 8) % 140u, ((v->ms >> 8) + h) % 9u ? v->ink : v->dim);
    }
    for (i = 0; i < 32 && sun < 158; i++) {          /* its rays, long and short, stirring */
        uint32_t a = (uint32_t)i * 32u + v->ms / 90u;
        int32_t r = (i & 1 ? 74 : 86) + (isin(v->ms / 4u + (uint32_t)i * 300u) >> 13), y = sun + 64 - (icos(a) * r >> 15);
        if (y < 160) vis_thick(120 + (isin(a) * 62 >> 15), sun + 64 - (icos(a) * 62 >> 15), 120 + (isin(a) * r >> 15), y, mix565(v->acc, v->dim, p));
    }
    if (sun < 158) xl_cut(&A_REST, 0, 0, 141, xl_min(130, 160 - sun), 50, sun, mix565(v->acc, v->dim, p * p >> 8));
    cv_rect(0, 160, 240, 52, 0);
    cv_rect(0, 160, 240, 1, G3);
    xl_cut(&A_REST, 0, 132, 240, 79, 0, 128, mix565(v->ink, v->dim, xl_max(0, p - 90)));
    cv_rect(0, 203, 240, 9, G3);
    for (i = 0; i < 150; i++) {                      /* the grass, back to front */
        uint32_t h = xl_hash(i * 5 + 3);
        int32_t x = (int32_t)(h % 250u) - 5, base = 196 + i / 10, full = 26 + (h >> 9) % 62u, g, hh, mx, my, tx;
        g = p * 2 - (int32_t)((h >> 16) % 200u) + 40; /* each blade starts in its own time */
        if (g < 12) g = 12;
        hh = full * xl_min(g, 256) >> 8;
        tx = ((int32_t)((h >> 5) % 21u) - 10) * hh / 60 + (isin(v->ms / 6u + (uint32_t)x * 3u) * hh >> 20);
        mx = x + tx / 3, my = base - hh * 5 / 8;
        vis_thick(x, base, mx, my, i < 60 ? G2 : G1), cv_line(x + 1, base, mx + 1, my, i < 60 ? G2 : G1);
        cv_line(mx, my, x + tx, base - hh, i < 60 ? G2 : G1);
        if ((h >> 28) == 3u && hh > 40) cv_rect(x + tx - 1, base - hh - 2, 4, 4, v->acc);                 /* a flower */
    }
    if (!v->band) {                                  /* every note played over it lets a light out of the grass */
        for (i = 0; i < (int32_t)v->nnote && i < 4; i++) {
            int32_t j = 0;
            while (j < xs.nhad && xs.had[j] != v->note[i]) j++;
            if (j == xs.nhad) {
                xs.fly[xs.flies & 7u].ms = v->ms;
                xs.fly[xs.flies++ & 7u].x = (uint8_t)(20u + v->note[i] * 53u % 200u);
            }
        }
        xs.nhad = (uint8_t)xl_min(4, v->nnote);
        for (i = 0; i < xs.nhad; i++) xs.had[i] = v->note[i];
    }
    for (i = 0; i < 8; i++) {
        uint32_t a = v->ms - xs.fly[i].ms;
        int32_t x, y;
        if (!xs.fly[i].ms || a > 5000u) continue;
        x = xs.fly[i].x + (isin(a / 3u + (uint32_t)i * 200u) >> 12), y = 176 - (int32_t)(a / 30u);
        if (a > 3600u && (a >> 7 & 1u)) continue;    /* (it goes out) */
        cv_rect(x - 1, y, 5, 3, v->ink), cv_rect(x, y - 1, 3, 5, v->ink);
        vis_circle(x + 1, y + 1, 6 + (isin(a) >> 14), v->acc);
    }
    e = xl_num(t, (v->left + 999u) / 60000u);
    *e++ = ':';
    if ((v->left + 999u) / 1000u % 60u < 10u) *e++ = '0';
    xl_num(e, (v->left + 999u) / 1000u % 60u);
    xl_foot(v, t, v->ed->grass);
}

/* ---- HAPPY 40TH PHILL: The World, which is the last card; XL where the dancer was */
UI_SMALL static void xl_world(const xl_view_t *v)
{
    int32_t i, z = v->t < 500u ? (int32_t)v->t : 500;
    xl_follow(v);
    for (i = 0; i < 24; i++) {                       /* rays */
        uint32_t a = i * 1024u / 24u + v->ms / 40u;
        cv_line(120 + (isin(a) * 60 >> 15), 104 - (icos(a) * 90 >> 15), 120 + (isin(a) * 190 >> 15), 104 - (icos(a) * 190 >> 15), v->dim);
    }
    xl_cut(&A_WREATH, 0, 0, 102, 212, 69, (500 - z) / 3, v->acc);
    xl_centre(74, &FONT_L, "XL", (v->ms >> 8) & 1u ? v->ink : v->acc);
    xl_centre(56, &FONT_S, "THE BIG", v->dim);
    for (i = 0; i < 70; i++) {                       /* confetti */
        uint32_t h = xl_hash(i + 400), y = (v->t / (5u + h % 7u) + (h >> 6)) % 230u;
        cv_rect(h % 240u, (int32_t)y - 8, 2 + ((v->ms >> 7) + i & 3), 3, h >> 13 & 1u ? v->ink : h >> 14 & 1u ? v->acc : v->dim);
    }
    cv_rect(24, 128, 192, 74, 0), cv_rect(24, 128, 192, 2, v->acc), cv_rect(24, 200, 192, 2, v->acc);
    xl_centre(132, &FONT_L, "HAPPY 40TH", v->ink);
    xl_centre(166, &FONT_L, "PHILL", v->acc);
    xl_foot(v, "XL", "THE WORLD");
}

/* ---- the BABY MONITOR: The Sun's child, who is up. Night vision: green, grainy, lines running down it, eyes that shine */
UI_SMALL static void xl_baby(const xl_view_t *v)
{
    const uint16_t G = RGB(150, 255, 170), M = RGB(56, 150, 74), D = RGB(18, 54, 26);
    int32_t i, y, k, nod, up, lost = v->drop, t = (int32_t)(v->ms / 40u % 240u);
    xl_follow(v);
    nod = xs.lv / 20 + ((isin(v->ms / 5u) * (1 + xs.lv / 60)) >> 15);
    up = xl_max(0, 7 - xs.lv / 8);                   /* quiet: it sinks behind the rail */
    for (y = xl_row0(0), k = xl_row1(212); y < k; y++) if (!(y & 3)) cv_rect(0, y, 240, 1, RGB(6, 26, 10));   /* the lines */
    for (i = 0; i < (lost ? 900 : 260); i++) {       /* the grain */
        uint32_t h = xl_hash((uint32_t)i * 7u + v->ms * 13u);
        cv_rect((int32_t)(h % 240u), (int32_t)((h >> 9) % 212u), lost ? 1 + (int32_t)(h >> 28) : 1, 1, h >> 31 ? M : D);
    }
    if (!lost || v->ms / 60u & 1u) {
        const uint8_t *b = xl_art(&A_BABY);
        int32_t top = 26 + up * 3 - nod, r1 = xl_row1(xl_min(top + 137, 160));
        for (y = xl_row0(top); y < r1; y++) {
            int32_t r = y - top, s = lost ? (int32_t)(xl_hash((uint32_t)(y / 5) + v->ms) % 41u) - 20 : (xl_abs(y - t) < 4 ? 5 : 0);
            uint16_t c = y & 3 ? G : M;
            for (i = 0; i < 234; i++) if (BIT(b, r * 234 + i)) cv_pset(3 + i + s, y, c);
        }
        if (!lost && v->ms % 4100u > 160u)           /* the eyes; they blink */
            for (i = 0; i < 2; i++) {
                int32_t x = i ? 121 : 105, q = top + (i ? 40 : 49);
                cv_rect(x - 2, q - 1, 6, 5, 0), cv_rect(x - 1, q, 4, 3, v->ink);
            }
    }
    cv_rect(0, 148, 240, 9, 0), cv_rect(0, 149, 240, 6, G), cv_rect(0, 152, 240, 1, M);   /* the cot */
    for (i = 6; i < 240; i += 25) cv_rect(i - 2, 157, 11, 55, 0), cv_rect(i, 157, 7, 55, M), cv_rect(i + 1, 157, 2, 55, G);
    cv_rect(4, 4, 232, 18, 0);
    if (v->ms >> 9 & 1u) cv_rect(9, 9, 8, 8, G);
    cv_text(22, 5, &FONT_S, "REC", G);
    cv_text(231 - text_w(&FONT_S, "03:47"), 5, &FONT_S, "03:47", G);   /* it is always 03:47 */
    for (i = 0; i < 5; i++) cv_rect(104 + i * 7, 17 - i * 3, 5, 2 + i * 3, !lost && i < 4 - (int32_t)(xl_hash(v->ms >> 11) % 3u) ? G : D);
    cv_rect(20, 164, 200, 20, 0);
    for (i = 0; i < 16; i++) cv_rect(24 + i * 12, 167, 9, 14, i * 9 < xs.lv + (int32_t)(xl_hash(v->ms + (uint32_t)i) % 9u) - 4 ? (i > 11 ? v->ink : G) : D);
    { const char *s = lost ? "NO SIGNAL" : xs.lv > 60 ? "BABY IS UP" : xs.lv > 12 ? "STIRRING" : "ASLEEP, FOR NOW";
      int32_t w = text_w(&FONT_S, s);
      cv_rect((240 - w) / 2 - 5, 188, w + 10, 20, 0), xl_centre(190, &FONT_S, s, G); }
    xl_foot(v, "XIX", v->sound);
}

/* ---- ALL THE PHILLS: the bass card six times over, one for each of the crowd. They light up as they come in, and nod,
 * none of them quite together */
UI_SMALL static void xl_crowd(const xl_view_t *v)
{
    const uint8_t *b = xl_art(&A_DEVIL);
    int32_t i, x, y;
    xl_follow(v);
    for (i = 0; i < 6; i++) {
        int32_t in = v->crowd[i], x0 = i % 3 * 80, y0 = i / 3 * 106, y1 = xl_row1(y0 + 105);
        int32_t nod = in * (32768 - icos(v->ms * 1024u / (640u + 37u * (uint32_t)i) + (uint32_t)i * 170u)) >> 20;
        uint16_t c = in < 64 ? mix565(v->dim, v->acc, in * 4) : mix565(v->acc, v->ink, (in - 64) * (i & 1 ? 1 : 3));
        for (y = xl_row0(y0); y < y1; y++) {
            int32_t r = y - y0, s = r < 60 ? r - nod * (60 - r) / 60 : r, o = s * 480 + 40;
            if (s >= 0)
                for (x = 0; x < 79; x++, o += 2)
                    if (BIT(b, o) + BIT(b, o + 1) + BIT(b, o + 240) + BIT(b, o + 241) > 1u) cv_pset(x0 + x, y, c);
        }
    }
    xl_foot(v, "XV", "ALL THE PHILLS");
}

/* ---- Maty's surprise: the Emperor, father of the deck. The shades come down, he nods along, and the lullaby has words.
 * Three seconds a line, as xl_lullaby plays it */
UI_SMALL static void xl_father(const xl_view_t *v)
{
    static const char *const LINE[5] = {"HUSH LIL BRO", "DAD IS COOKED", "STOP YAPPING", "BED. NO CAP", "BABY SLEEP: W"};
    uint32_t t = v->t, l = t / 3000u > 4u ? 4u : t / 3000u;
    int32_t n = (32768 - icos(t * 1024u / 1000u)) * 7 >> 16, y = xl_min(71, (int32_t)t / 16 - 20), i, w;
    const felucca_font_t *f = text_w(&FONT_L, LINE[l]) < 224 ? &FONT_L : &FONT_S;
    xl_follow(v);
    xl_nod(&A_EMPEROR, 0, 124, 40, 130, n, 0, v->acc);
    y += n * (130 - y) / 130;                        /* the shades, on his nose */
    cv_rect(97, y - 1, 55, 5, 0), cv_rect(98, y, 53, 3, v->ink);
    for (i = 0; i < 2; i++) {
        int32_t x = 102 + i * 24;
        cv_rect(x - 1, y, 23, 15, 0), cv_rect(x, y + 2, 21, 9, v->ink), cv_rect(x + 2, y + 11, 17, 2, v->ink);
        cv_rect(x + 2, y + 3, 17, 7, 0), cv_line(x + 5, y + 8, x + 9, y + 4, v->ink);
    }
    for (i = 0; i < 6 && l < 4u; i++) {              /* the tune goes up on either side */
        uint32_t h = xl_hash(i + 60), p = (t / 18u + i * 40u) % 200u;
        int32_t x = (i & 1 ? 196 : 14) + h % 26u + (isin(p * 14u) >> 13), q = 150 - (int32_t)p;
        cv_rect(x - 2, q - 14, 13, 20, 0);
        cv_rect(x, q, 5, 4, v->ink), cv_rect(x + 4, q - 11, 2, 13, v->ink), cv_rect(x + 5, q - 11, 4, 3, v->ink);
    }
    cv_rect(0, 160, 240, 52, 0), cv_rect(0, 160, 240, 1, v->acc);
    i = f == &FONT_L ? 170 : 178, w = text_w(f, LINE[l]);
    cv_text((240 - w) / 2, i, f, LINE[l], l == 4u ? v->acc : v->ink);
    if (l < 4u) cv_rect((240 - w) / 2, 206, w * (int32_t)(t % 3000u) / 3000, 2, v->acc);                 /* sing here */
    xl_foot(v, "IV", "FATHER FIGURE");
}

/* ---- James's surprise: the Ten of Wands. One more pedal, eight times, and then his back goes */
UI_SMALL static void xl_unc(const xl_view_t *v)
{
    static const char *const BOX[8] = {"TUNER", "FUZZ", "FUZZ 2", "BLISS", "MORE BLISS", "PURPLE ONE", "600 QUID", "ONE MORE"};
    int32_t t = (int32_t)v->t, n = t < 400 ? 0 : xl_min(8, (t - 400) / 550 + 1), i, f = xl_max(0, t - 5200), dx, dy;
    xl_follow(v);
    dy = f ? xl_min(46, f * f / 1500) : n / 2 + (xl_abs(isin(v->ms * 1024u / 1100u)) * 3 >> 15);          /* he sags, and trudges */
    dx = f && f < 900 ? (int32_t)(xl_hash(v->ms / 50u) % 7u) - 3 : 0;
    xl_cut(&A_WANDS, 0, 0, 126, 212 - dy, 4 + dx, dy, f && f < 250 ? v->ink : v->acc);
    for (i = 0; i < n; i++) {
        int32_t a = t - 400 - i * 550, x = 136 - (f ? xl_min(i * 9, f * i / 40) : 0), y = 186 - i * 23;
        if (a < 160) y -= (160 - a) * (y + 24) / 160;                    /* it drops in, and lights up */
        if (f) x += dx, y += xl_min(xl_max(0, 186 - y) / 2, f * f / 3000);
        cv_rect(x - 1, y - 1, 102, 24, 0), cv_rect(x, y, 100, 22, i == n - 1 || f ? v->ink : v->acc), cv_rect(x + 2, y + 2, 96, 18, 0);
        cv_rect(x + 6, y + 9, 4, 4, a > 160 && ((v->ms >> 7) + i) % 5u ? v->ink : v->dim);
        cv_text(x + 15, y + 3, &FONT_S, BOX[i], v->ink);
    }
    if (f > 500) {
        cv_rect(8, 78, 224, 74, 0), cv_rect(8, 78, 224, 2, v->acc), cv_rect(8, 150, 224, 2, v->acc);
        xl_centre(83, &FONT_L, "BACK'S GONE", v->ink);
        xl_centre(117, &FONT_L, "CHOPPED UNC", v->acc);
    }
    xl_foot(v, "X", f ? "SOLD ON REVERB" : "ONE MORE PEDAL");
}

/* ---- UNC OS, LFO: the same man, with the pedals that are really on */
UI_SMALL static void xl_board(const xl_view_t *v)
{
    int32_t i, n = v->ped, dy = n ? n * 2 : xl_min(46, (int32_t)v->t / 8);
    xl_cut(&A_WANDS, 0, 0, 126, 212 - dy, 4, dy, v->acc);
    for (i = 0; i < n; i++) {
        int32_t y = 178 - i * 34;
        cv_rect(136, y, 100, 26, i == n - 1 ? v->ink : v->acc), cv_rect(138, y + 2, 96, 22, 0);
        cv_rect(142, y + 11, 4, 4, v->ink);
        cv_text(151, y + 5, &FONT_S, XL_PEDAL[i], v->ink);
    }
    if (!n) cv_rect(8, 88, 224, 44, 0), cv_rect(8, 88, 224, 2, v->acc), cv_rect(8, 130, 224, 2, v->acc), xl_centre(94, &FONT_L, "BACK'S GONE", v->ink);
    xl_foot(v, "X", n == 5 ? "TOO MANY PEDALS" : n ? "ONE MORE PEDAL" : "ALL PEDALS OFF");
}

/* ---- DRUMS, SEQ: one sound's steps, a skull for a hit; under them the whole beat, every sound a line */
static void xl_skull(int32_t x, int32_t y, uint16_t c)
{
    cv_rect(x + 2, y, 9, 1, c), cv_rect(x + 1, y + 1, 11, 7, c), cv_rect(x + 2, y + 8, 9, 1, c), cv_rect(x + 3, y + 9, 7, 5, c);
    cv_rect(x + 3, y + 4, 3, 3, 0), cv_rect(x + 7, y + 4, 3, 3, 0), cv_rect(x + 6, y + 8, 1, 1, 0);
    cv_rect(x + 5, y + 10, 1, 4, 0), cv_rect(x + 7, y + 10, 1, 4, 0);
}
static void xl_steps_card(const xl_view_t *v)
{
    int32_t i, k, x, y, n = v->nstep, two = n > 16;
    xl_centre(4, &FONT_L, v->lname, v->ink);
    for (i = 0; i < n; i++) {
        uint32_t on = (v->grid[v->lane][0] | v->grid[v->lane][1]) >> i & 1u;
        int32_t now = v->beat && i == v->step, here = i / 16 == v->page;
        x = 1 + i % 16 * 15, y = (two ? 42 : 54) + i / 16 * 26;
        if (now) cv_rect(x, y - 3, 14, 20, v->dim);
        if (on) xl_skull(x, y, now ? v->ink : here ? v->acc : mix565(v->dim, v->acc, 90));
        else cv_rect(x + 5, y + 6, i & 3 ? 2 : 4, i & 3 ? 2 : 4, here ? v->acc : v->dim);
    }
    if (two) cv_rect(0, 60 + v->page * 26, 240, 1, v->ink);              /* these are the keys */
    for (k = 0; k < 16; k++) {
        y = 104 + k * 6 + k / 4 * 2;
        if (k == v->lane) cv_rect(0, y, 4, 4, v->ink), cv_rect(236, y, 4, 4, v->ink);
        for (i = 0; i < n; i++) {
            uint32_t lv = (v->grid[k][0] >> i & 1u) | (v->grid[k][1] >> i & 1u) << 1;
            x = 8 + i * 224 / n;
            if (lv) cv_rect(x, y, 224 / n - 2, 4, v->beat && i == v->step ? v->ink : k == v->lane || lv > 1u ? v->acc : v->dim);
            else if (!(i & 3)) cv_rect(x, y + 2, 1, 1, v->dim);
        }
    }
    xl_foot(v, "XIII", v->sound);
}

/* ---- the band meeting: the Three of Cups */
UI_SMALL static void xl_cups(const xl_view_t *v)
{
    int32_t i, up = v->t < 400u ? 8 - (int32_t)v->t / 50 : 0;
    xl_follow(v);
    for (i = 0; i < 16 && v->t > 400u; i++) {        /* the clink */
        uint32_t a = i * 64u;
        int32_t r = xl_min(110, (int32_t)(v->t - 400u) / 5);
        cv_line(120 + (isin(a) * r >> 15), 30 - (icos(a) * r >> 15), 120 + (isin(a) * (r + 12) >> 15), 30 - (icos(a) * (r + 12) >> 15), v->dim);
    }
    xl_cut(&A_CUPS, 0, 0, 194, 212, 23, up, v->acc);
    cv_rect(0, 152, 240, 60, 0), cv_rect(0, 152, 240, 1, v->acc);
    xl_centre(156, &FONT_L, v->ed->title, v->ink);
    { int32_t x = (240 - text_w(&FONT_S, v->ed->who) - 12 - text_w(&FONT_S, v->ed->plays)) / 2;
      x = cv_text(x, 190, &FONT_S, v->ed->who, v->acc);
      cv_text(x + 12, 190, &FONT_S, v->ed->plays, v->dim); }
    xl_foot(v, "III", "BAND MEETING");
}

static const xl_screen_t XL_SCREEN[XL_NSCR] = {
    [XL_S_AMBIENT] = {xl_moon, 0, 212, 90}, [XL_S_DRONE] = {xl_judgement, 0, 240, 90}, [XL_S_POST] = {xl_tower, 0, 212, 80},
    [XL_S_PSYCH] = {xl_radio, 0, 212, 80}, [XL_S_IDM] = {xl_wheel, 0, 212, 80}, [XL_S_GLITCH] = {xl_hanged, 0, 212, 80},
    [XL_S_BASS] = {xl_devil, 0, 212, 80}, [XL_S_BEAT] = {xl_reaper, 0, 212, 60}, [XL_S_STEPS] = {xl_steps_card, 0, 212, 60}, [XL_S_DOOM] = {xl_nine, 0, 240, 80}, [XL_S_ROT] = {xl_corpse, 0, 212, 60},
    [XL_S_GRASS] = {xl_rest, 0, 240, 100}, [XL_S_EGG] = {xl_world, 0, 212, 80},
    [XL_S_BABY] = {xl_baby, 0, 212, 70},
    [XL_S_PHILLS] = {xl_crowd, 0, 212, 80},
    [XL_S_LULL] = {xl_father, 0, 212, 80}, [XL_S_UNC] = {xl_unc, 0, 240, 70}, [XL_S_BOARD] = {xl_board, 0, 240, 80}, [XL_S_MEETING] = {xl_cups, 0, 212, 80},
};

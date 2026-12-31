/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS on SLOOP: how a screen plugs in. The looks live in xl_screens.c alone: a table of screens, one a feature.
 * A screen is one function that draws on the full 240 x 240 with SLOOP's canvas calls (gfx.c): cv_pset, cv_rect,
 * cv_line, cv_text (FONT_S 16 px, FONT_L 32 px, capitals only), and ui_vis.c's isin / icos (1024 a turn), mix565,
 * vis_circle, vis_ellipse, vis_poly, vis_thick. The canvas is half a screen, so the function is called once for each
 * band with the same view: draw everything each time (what is off the band is clipped), and keep nothing between calls
 * except what changes when v->band is 0. No floats, no malloc, no 64-bit division, no big arrays on the stack.
 * The panel takes about 80 ms for a full screen (12 MHz), so 10 to 12 pictures a second; a screen that moves in one
 * part only says which rows (y0 .. y1) and they are redrawn alone, faster; all of it is drawn when v->full. */
#pragma once
#include "xl_editions.h"

enum {                                               /* the screens. The first eight: at rest, by the sound's kind */
    XL_S_AMBIENT, XL_S_DRONE, XL_S_POST, XL_S_PSYCH, XL_S_IDM, XL_S_GLITCH, XL_S_BASS,
    XL_S_BEAT,                                       /* .. the drums */
    XL_S_STEPS,                                      /* .. their steps, while the white keys write them */
    XL_S_DOOM,                                       /* DOOMSCROLL is on */
    XL_S_ROT,                                        /* BRAINROT was just pressed (2 s) */
    XL_S_GRASS,                                      /* TOUCH GRASS is running (a minute) */
    XL_S_EGG,                                        /* Phill's surprise: HAPPY 40TH PHILL (5 s) */
    XL_S_LULL,                                       /* Maty's: the lullaby (13.5 s) */
    XL_S_UNC,                                        /* James's: one more pedal (8 s) */
    XL_S_BOARD,                                      /* UNC OS: a pedal was just stomped (1.6 s) */
    XL_S_BABY,                                       /* DAD OS: the BABY MONITOR is on */
    XL_S_PHILLS,                                     /* ALL THE PHILLS is on, in Phill's edition */
    XL_S_MEETING,                                    /* the band meeting, on the way to another edition (2.5 s) */
    XL_NSCR
};
typedef struct {
    uint32_t ms, t;                                  /* since power-on; since this screen came up */
    uint8_t band, full;                              /* 0: the first band of this picture; 1: all rows are drawn */
    const edition_t *ed;                             /* names and lines (xl_editions.h) */
    uint8_t edition;                                 /* 0 Phill, 1 Maty, 2 James (XL_S_MEETING: the one coming) */
    uint16_t acc, dim, ink;                          /* the edition's accent and its dim, and bone white */
    const char *sound, *kind;                        /* "BOWED BASS", "DRONE" */
    uint8_t recording;                               /* 1: one of the real recordings, in the big space */
    uint8_t knob[4], space;                          /* AGE DREAD SALT VIBES, SPACE: 0..99, whatever they do here */
    uint8_t hold, frozen, doom;                      /* keys latch; the space is frozen; DOOMSCROLL runs */
    uint8_t nnote, note[8];                          /* what is held, low to high (MIDI numbers) */
    uint8_t level;                                   /* how loud, 0..255 */
    const int16_t *wave;                             /* the last 256 samples of the mix (22 kHz), +-32767 */
    uint8_t beat, step, nstep, pad[16];              /* the beat runs, where it is, of how many; each drum's last hit, 255 falling */
    const volatile uint32_t (*grid)[2];              /* the kit's beat: a sound's steps, low and high bits (0..3) */
    uint8_t lane, page;                              /* the sound being written, and which sixteen steps the keys are */
    const char *lname;                               /* its name */
    uint8_t crowd[6];                                /* ALL THE PHILLS: how loud each of them is, 0..128 */
    uint8_t ped;                                     /* UNC OS: how many pedals are on, 0..5 (0: they just went off) */
    uint32_t aura, posts;                            /* the counter; DOOMSCROLL's notes so far (a new one: it goes up) */
    uint8_t post;                                    /* its last note */
    uint8_t mood, batt;                              /* its spiral: 0..4, 5 the phone is dying, 6 dead; the battery in % */
    const char *chord;                               /* one key plays a chord, its name: note[] has its notes; or 0 */
    uint8_t drop;                                    /* the BABY MONITOR loses its signal, for a moment */
    uint32_t left;                                   /* TOUCH GRASS: ms left of 60000 */
    const char *word, *rot;                          /* BRAINROT's slang, and what it does to the sound */
    uint32_t seed;                                   /* the same for all of one BRAINROT or one screen's stay */
} xl_view_t;
typedef struct {
    void (*draw)(const xl_view_t *v);
    uint8_t y0, y1;                                  /* the rows that move (0, 240: all) */
    uint8_t ms;                                      /* at least this long between pictures */
} xl_screen_t;

/* pictures: 1 bit a pixel, up to 240 x 240 (7200 bytes), packed by xl_pack.py. xl_art() unpacks one and keeps it until
 * another is asked for (~15 ms, so one a screen); cv_art draws it, or a cut of it, in one colour */
typedef struct { const uint8_t *z; uint16_t w, h; } xl_art_t;
static const uint8_t *xl_art(const xl_art_t *a);
static void cv_art(const xl_art_t *a, int32_t x, int32_t y, uint16_t c);
/* the framework draws by itself, over any screen's rows 212..239: a strip with a knob's name and value for a second after
 * it turns, a sound's name when it is picked, and short notes such as SPACE FROZEN */

/* SPDX-License-Identifier: GPL-3.0-only */
/* GOT THE NOD: one firmware, three editions. The sound and the controls are shared; an edition is its words, colours,
 * memes and its own surprise (the keys F3 + A3, held). Build with -DEDITION=0 (Phill), 1 (Maty), 2 (James) for the one it starts as; hold
 * GLO and turn PRESETS to visit the others (the band meeting). */
#pragma once
#ifndef EDITION
#define EDITION 0
#endif
typedef struct {
    const char *title, *who, *plays;            /* the big title, whose it is, what they play (the band meeting) */
    const char *knob[4];                        /* the four knobs' names (7 letters at most) */
    uint8_t knob1_max, roman;                   /* KNOB 1's range; 1: shown in Roman numerals (0 .. XL) */
    const char *idle, *busy;                    /* the line under the notes: nothing latched / something latched */
    const char *aura;                           /* the counter's name */
    const char *grass;                          /* what TOUCH GRASS is called here */
    uint16_t acc, dim;                          /* the accent and its dim */
} edition_t;
static const edition_t EDITIONS[3] = {
    {"PHILL OS", "PHILL", "BASS", {"AGE", "DREAD", "SALT", "VIBES"}, 40, 1,
     "(tap a key)", "(lowkey cooked)", "AURA", "TOUCH GRASS", RGB(212, 175, 55), RGB(100, 82, 26)},
    {"DAD OS", "MATY", "VOX KEYS", {"COOKED", "YAPPING", "CRUMBS", "RIZZ"}, 40, 0,
     "(baby asleep, bet)", "(dad lowkey cooked)", "DAD AURA", "NAPMAXXING", RGB(130, 190, 235), RGB(45, 70, 95)},
    {"UNC OS", "JAMES", "GUITAR", {"UNC", "INJURY", "FUZZ", "BLISS"}, 40, 0,
     "(one more pedal)", "(chopped, tbh)", "PEDALS", "ICE THE KNEE", RGB(160, 110, 220), RGB(60, 40, 90)},
};
static uint8_t xl_ed = EDITION;
#define ED (&EDITIONS[xl_ed % 3u])

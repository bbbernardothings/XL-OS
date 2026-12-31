/* SPDX-License-Identifier: GPL-3.0-only */
/* XL OS on SLOOP: what the panel does. XL OS is what the FM-1 opens in; SLOOP's whole studio is one button behind it.
 *
 *   keys       a drone, an Ambient or a Drone sound: they latch (tap: on, tap again: off); other sounds: as played
 *   SEL        HOLD: latch or not, for the sound that is on (the recordings always latch)
 *   PLAY       let go of everything, and stop SLOOP's pattern if one runs
 *   ALGORITHM  the sound: five drones made of recordings, the bank, the user's own sample slots that hold something; PRESETS: to the next kind
 *   KNOB 1-4   AGE (darker, drifting), DREAD (the octave below / drive), SALT (dust), VIBES (apart / chorus)
 *   SELECT     SPACE: with a recording 1.5 s .. for ever; else the sound's reverb
 *   FX         freeze the space
 *   SEQ        DOOMSCROLL: a riff from the notes held, with track 2's sound, that spirals until the phone dies, and again.
 *              PRESETS swipes to another riff meanwhile (ALGORITHM still picks the sound)
 *   ARP        the arp: up, up and down, random, off, over two octaves of the notes held. In time with the beat if it runs. Over a
 *              recorded drone it plays track 2's sound. ARP held + PRESETS: its speed; ARP held + SELECT: the tempo
 *              ARP held + ALGORITHM: the CHORD one key plays, arp or not (OFF, MAJOR, MINOR, MAJ 7, MIN 7, ADD 9, MIN 9)
 *   SAVE       BRAINROT, while it is held: the whole jam stutters, runs backwards, half as fast .. in time, another way each press
 *   REC        a tap: the LOOP (xl_loop.c). It waits for the first note; again: it goes round, and one plays on top; again: gone.
 *              Held 0.7 s: TOUCH GRASS, a minute's fade, then the notes let go; a tap stops that
 *   OCT- OCT+  an octave down, up; a drone that is held slides there
 *   ENV        the beat, on and off, under any sound: the drums last picked. DOOMSCROLL then keeps time with it
 *   HOME       the zine (PRESETS turns the page); it also comes up after 45 s untouched. Again, with a meme on the screen: it is
 *              LOCKED there while he plays, and changes the sound (xl_meme.c); PRESETS: the next, on the beat; again: gone
 *   EDIT       SLOOP's studio; HOME on its TRACKS screen comes back here. A drone goes on meanwhile
 *   GLO held + PRESETS   the band meeting: the next edition
 *   LFO        in Phill's edition: ALL THE PHILLS. One key is a crowd of bowed basses, each out of tune in his own way; more
 *              keys share the crowd out, and it slides from note to note. Never more than the six voices, so no more work
 *              in James's: a pedal a press (drive, bliss, tremolo, big verb, fuzz), the sixth press takes them all off. They
 *              stay on for the next sound. In Maty's: the BABY MONITOR, all of it through a small bad radio
 *   F3 + A3    held: the edition's surprise. Phill: HAPPY 40TH; Maty: a lullaby, with words; James: one more pedal, eight
 *              times, and they are really on until his back goes. A button or a knob ends the last two
 *   SEQ        with the drums in front: STEPS. The white keys are sixteen steps of the sound last played; a press puts a hit
 *              in or takes it out. ALGORITHM: another sound; OCT- OCT+: the other sixteen, if the beat has 32; SEQ: the pads
 *              again. SEQ held 0.7 s: an empty beat; again: the kit's own; again: his, which is never lost by that. Kept in flash once all is quiet
 *   DRUMS      the last kind (PRESETS once to the left). What was on goes on under them: a drone, latched notes. The white
 *              keys are the sixteen sounds; PLAY: the beat; SEL: ROLL, a key held repeats; OCT- OCT+: slower, faster;
 *              KNOB 1 darker, 2 lower and longer, 3 dust, 4 how far the beat strays; SELECT their reverb
 * Included after ui_input.c; main.c calls xl_input, xl_leds, xl_draw in place of SLOOP's three. */
#include "xl_screen.h"
#include "xl_unpack.h"
#include "xl_memes.h"
#include "xl_drums.c"

typedef struct { const char *name; uint8_t take, k[4], space, doom; } xl_drone_t;
static const xl_drone_t XL_DRONES[] = {
    {"BOWED BASS", 0, {0, 0, 0, 20}, 3, 0},    {"PIPE ORGAN", 1, {0, 0, 0, 20}, 3, 0},
    {"BASS CATHEDRAL", 0, {6, 55, 0, 35}, 10, 0}, {"ORGAN FOREVER", 1, {3, 30, 0, 40}, 22, 0},
    {"DOOMSCROLL", 0, {3, 20, 0, 30}, 10, 1}};
#define XL_ND (sizeof XL_DRONES / sizeof XL_DRONES[0])
#define XL_USR (XL_ND + NBANK)                       /* SLOOP's four user sample slots, filled from its web editor */
#define XL_NMEL (XL_USR + SMP_USER_SLOTS)                      /* the sounds that are not drums: they come first */
#define XL_NSND (XL_NMEL + XL_NKIT)
#define XL_GRASS_MS 60000u

static struct {
    uint8_t pick, on;                                /* the sound chosen; the one loaded (it follows ~0.1 s behind) */
    uint32_t pick_t, mute_t;                         /* since; a new sound swaps in: the keys wait until */
    uint8_t started, leaving, hold, frozen, space;            /* SPACE: 0 .. FX_NSPACE - 1 */
    int32_t kv[4];                                   /* the knobs as shown (AGE 0..40, the rest 0..99) */
    int32_t under_kv[4];                             /* the drums are in front: the knobs and SPACE of the sound under them */
    uint8_t under_space, kitted;                     /* kitted: the drum track is set up as xl_kit says */
    int16_t bpm_was;                                 /* SLOOP's tempo, while the beat has its own */
    uint32_t latch, prev;                            /* bit k: key k is held by us; the keys last pass */
    uint32_t mom;                                    /* TOUCH GRASS: the keys down, for the recordings' voices */
    uint8_t last, poly_was;                          /* the key pressed last; a one-note sound plays chords: its P_VOICE */
    uint8_t sunk, sun_on, sun_from, sun_now;         /* TOUCH GRASS: the sun is down; the sound, its SPACE, SPACE as we set it */
    uint32_t sun_t, play_t;                          /* the last pass; the last note of the tune over it */
    struct { uint8_t on, space; int16_t p[9]; int32_t kv[4]; } ph;   /* ALL THE PHILLS: the sound as it was */
    uint32_t chord;                                  /* what was last played, for DOOMSCROLL */
    uint32_t grass_t, egg_t, egg_until, meet_until, rot_until;
    uint8_t egg, egg_n, egg_space;                   /* the surprise running: 0, or its edition + 1; pedals on; SPACE before them */
    int32_t egg_kv[4];                               /* and the knobs before them */
    uint8_t grass, slept, egg_done, meet;                   /* meet: the splash, then the meeting */
    uint8_t ped, ped_space, ped_space_to;            /* UNC OS's pedals: how many are on; what they moved, from and to */
    uint8_t ped_kv[4], ped_to[4];
    uint32_t ped_until;
    uint8_t rec_down;                                /* REC is held: 1, 2 (a loop goes round: it ends when REC is let go) */
    int8_t oct_was;                                  /* a kit of chops moved the octave to its keys: what it was, + 100 */
    uint32_t rec_t, loop_t;
    uint8_t seq_down, page, undo_kit;                /* SEQ is held; which sixteen steps; whose beat undo holds, + 1 */
    uint32_t seq_t, undo[DRUM_LANES][2], keep_t;
    uint8_t keep;                                    /* a beat was changed: into flash when it is quiet */
    uint8_t arp_down, arp_turn;                      /* ARP is held; a knob was turned meanwhile, so letting go does nothing */
    const char *word;
    uint32_t rot_t, rots;                            /* BRAINROT: since; the ones there have been */
    uint8_t rot;
    uint32_t aura, aura_t, seed;
    uint8_t zine, meme, lock;                        /* 0 no, 1 asked for, 2 by itself; LOCK: it stays, and changes the sound */
    uint32_t zine_t, touch_t;
    char strip[20], strip_v[12];                     /* the strip: a name, a value, a bar (0..100, 255 none) */
    uint8_t bar;
    uint32_t strip_until;
} xl;
static volatile uint32_t xl_doom_n;                  /* DOOMSCROLL's notes so far (ISR) */
static volatile uint8_t xl_doom_note;
static volatile uint8_t xl_arp, xl_arp_rate = 1;     /* the arp: 0 off, up, up down, random; 1/4, 1/8, 1/16 */
static volatile uint8_t xl_arp_l[12], xl_arp_n, xl_arp_trk;   /* the notes it has, low to high; the track that plays them */
static const char *const XL_CHORDS[XL_NCHORD] = {"OFF", "MAJOR", "MINOR", "MAJ 7", "MIN 7", "ADD 9", "MIN 9"};
static const char *const XL_PEDAL[5] = {"DRIVE", "BLISS", "TREMOLO", "BIG VERB", "FUZZ"};
static volatile uint8_t xl_lull;                     /* the lullaby is on */
static const uint32_t XL_EGG_MS[3] = {5000, 13500, 8000};

static int audio_quiet(void);                        /* project.c */
static uint32_t xl_dice(void) { static uint32_t r = 0x0D0D0D0Du; r = r * 1664525u + 1013904223u + fm1_ms; return r >> 8; }
static int xl_is_drone(void) { return xl.on < XL_ND; }         /* (xl.on: never the drums) */
static uint32_t xl_cur(void) { return xl_front ? XL_NMEL + xl_kit : xl.on; }   /* what has the keys and the knobs */
static int xl_ok(uint32_t i) { return i < XL_USR || i >= XL_NMEL || usr_nz[i - XL_USR]; }   /* (an empty slot is not in the list) */
UI_SMALL static const char *xl_usr_name(uint32_t k)
{
    static char b[SMP_USER_SLOTS][9];
    const char *s = ((const smp_user_hdr_t *)smp_user_xip(k))->name;
    uint32_t i;
    for (i = 0; usr_nz[k] && i < 8u && s[i] > 31 && s[i] < 127; i++)
        b[k][i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    b[k][i] = 0;
    if (!i) {
        str_cpy(b[k], "SAMPLE 1", 9);
        b[k][7] = (char)('1' + k);
    }
    return b[k];
}
static const char *xl_name(uint32_t i) { return i >= XL_NMEL ? XL_KIT[i - XL_NMEL].name : i >= XL_USR ? xl_usr_name(i - XL_USR) : i < XL_ND ? XL_DRONES[i].name : BANK[i - XL_ND].name; }
static uint32_t xl_kind(uint32_t i) { return i >= XL_NMEL ? (uint32_t)XL_S_BEAT : i >= XL_USR ? (uint32_t)XL_S_GLITCH : i < XL_ND ? (uint32_t)XL_S_DRONE : BANK[i - XL_ND].kind; }
static uint32_t xl_group(uint32_t i) { return i < XL_ND ? 99u : i >= XL_USR && i < XL_NMEL ? 98u : xl_kind(i); }   /* (PRESETS: the recordings are one) */
static const char *const XL_KIND[8] = {"AMBIENT", "DRONE", "POST ROCK", "PSYCH", "IDM", "GLITCH", "BASS", "DRUMS"};
static const char *xl_kind_name(uint32_t i) { return i >= XL_USR && i < XL_NMEL ? "MY SAMPLES" : XL_KIND[xl_kind(i)]; }

UI_SMALL static void xl_strip(const char *name, const char *val, uint32_t bar)
{
    str_cpy(xl.strip, name, sizeof xl.strip);
    str_cpy(xl.strip_v, val, sizeof xl.strip_v);
    xl.bar = (uint8_t)bar;
    xl.strip_until = fm1_ms + 1300u;
}

/* ---- notes */
static const uint32_t XL_INC_C9[12] = {815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
                                       1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static int8_t xl_oct;                                /* OCT, for the recordings: -2 .. 1 */
static uint32_t xl_low(uint32_t k) { return (uint32_t)(41 + 12 * xl_oct) + k; }   /* (they live low: F3 plays F2) */
static uint32_t xl_inc(uint32_t note) { return XL_INC_C9[note % 12u] >> (10u - note / 12u); }
UI_SMALL static uint32_t xl_note(uint32_t k)                   /* what key k plays (255: nothing) */
{
    return xl_is_drone() ? xl_low(k) : kb_map(&trk[0], k);
}
UI_SMALL static uint32_t xl_count(uint32_t m) { uint32_t n = 0; for (; m; m &= m - 1u) n++; return n; }
UI_SMALL static uint32_t xl_notes(uint32_t k, uint8_t *c)      /* all that key k plays: its note, or its chord (<= 4) */
{
    uint32_t n = xl_note(k), i, m;
    if (n >= 104u)
        return 0;
    m = xl_chord_of(n, xl_is_drone() ? n : (uint32_t)((int32_t)n + trk[0].p[P_TRANS]), c);
    for (i = 0; i < m && xl_is_drone(); i++)         /* (a take read much faster is as much more work) */
        while (c[i] > 79u)
            c[i] -= 12u;
    return m;
}
UI_SMALL static uint32_t xl_held(void)               /* the keys whose notes are on the screen, and lit */
{
    return xl.hold && !xl.grass ? xl.latch : fm1_in.notes;
}
UI_SMALL static void xl_go(uint32_t v, uint32_t key, uint32_t note, uint32_t slide)
{
    xl_v[v].key = (uint8_t)key;
    xl_v[v].slide = (uint8_t)slide;
    xl_v[v].note = (uint8_t)note;
    xl_v[v].inc = xl_inc(note);
}
UI_SMALL static void xl_rise(uint32_t v)             /* the bed's, for something new: on from as loud as it was */
{
    fm1_irq_off();
    if (xl_v[v].bed)
        xl_v[v].amp = (int32_t)(((int64_t)xl_v[v].amp * xl_bed) >> 15);
    xl_v[v].bed = 0;
    fm1_irq_on();
}
/* the recordings' six voices follow the keys: the ones latched, and in TOUCH GRASS the ones down. A chord takes three or four
 * of them, so there is one chord at a time, and the next one is slid to where that is not far */
UI_SMALL static void xl_voices(void)
{
    struct { uint8_t key, note, bed, done; } w[XL_NV];
    uint32_t v, k, i, j, n = 0, max = xl_phills ? 4u : XL_NV, one;
    uint8_t c[4];
    for (j = 0; j < 2u && xl_is_drone(); j++) {
        uint32_t m = j ? xl.latch & ~xl.mom : xl.mom;
        for (k = 0; k < 27u; k++)
            if (m >> k & 1u)
                for (i = 0, one = xl_notes(k, c); i < one && n < max; i++, n++) {
                    w[n].key = (uint8_t)(k | i << 5);
                    w[n].note = c[i];
                    w[n].bed = xl.grass && j;
                }
    }
    for (one = n; xl_phills && one && n < max; n++) {   /* everybody plays: the notes again, an octave up, as they are, a twelfth up */
        static const uint8_t UP[4] = {0, 12, 0, 19};
        w[n] = w[n % one];
        w[n].key = (uint8_t)((w[n].key & 31u) | n << 5);
        w[n].note += UP[n / one & 3u];
        while (w[n].note > 79u)
            w[n].note -= 12u;
    }
    for (i = 0; i < n; i++)
        w[i].done = 0;
    for (v = 0; v < XL_NV; v++) {                    /* what sounds already */
        if (!xl_v[v].gate)
            continue;
        for (i = 0; i < n && (w[i].done || w[i].key != xl_v[v].key); i++)
            ;
        for (j = 0; i == n && xl_chord && !xl_v[v].bed && j < n; j++) {   /* (slides) */
            for (k = 0; k < XL_NV && !(xl_v[k].gate && xl_v[k].key == w[j].key); k++)
                ;
            if (!w[j].done && !w[j].bed && k == XL_NV && (xl_v[v].hi ? w[j].note >= 41u : w[j].note <= 58u))
                i = j;
        }
        if (i == n) {
            xl_v[v].gate = 0;
            continue;
        }
        w[i].done = 1;
        if (xl_v[v].note != w[i].note)
            xl_go(v, w[i].key, w[i].note, 1);
        xl_v[v].key = w[i].key;
        if (xl_v[v].bed && !w[i].bed)
            xl_rise(v);
    }
    for (i = 0; i < n; i++) {
        if (w[i].done)
            continue;
        for (v = 0; v < XL_NV && (xl_v[v].gate || xl_v[v].amp); v++)
            ;                                        /* a silent voice, */
        if (v == XL_NV)
            for (k = XL_NV; k--;)                    /* else the faintest one going */
                if (!xl_v[k].gate && (v == XL_NV || xl_v[k].amp <= xl_v[v].amp))
                    v = k;
        if (v == XL_NV)
            break;
        xl_rise(v);
        xl_v[v].bed = w[i].bed;
        xl_go(v, w[i].key, w[i].note, 0);
        xl_v[v].gate = 1;
    }
}
UI_SMALL static void xl_octave(int32_t d)            /* the recordings an octave up or down: what is held slides there. Not two up:
                                                      * a take read four times as fast is four times the work */
{
    xl_oct = (int8_t)clamp(xl_oct + d, -2, 1);
    xl_voices();
}
UI_SMALL static void xl_wake(void) { if (!xl.grass) xl_fade = 32767; }   /* (after TOUCH GRASS: playing brings the level back) */
#include "xl_loop.c"
UI_SMALL static void xl_let_go(void)
{
    xl_loop_off();
    xl.latch = xl.chord = 0;
    xl_voices();
    panic_req |= (1u << NPART) - 1u;                 /* (and what came over MIDI, a pedal down, an arp) */
}
/* the keys as seq.c's keyboard sees them: 0 none, 1 as played, 2 the latched ones */
UI_SMALL static void xl_keys(void)
{
    xl_latch = xl.grass && (!xl.hold || (xl_arp && !xl_is_drone())) ? 0u : xl.latch;
    if (xl_is_drone() ? !xl_phills : xl_arp && !xl.grass)
        xl_key_mode = 0;                             /* (over a recording THE PHILLS play track 1 too) */
    else if (fm1_ms < xl.mute_t)
        xl_key_mode = 0;
    else
        xl_key_mode = xl.grass ? (xl_front ? 2u : 3u) : xl.hold ? 2u : xl_front ? 0u : 1u;   /* (the drums' keys are theirs) */
}

/* ---- the knobs */
UI_SMALL static void xl_space_text(char *b)
{
    uint32_t d = FX_T60_DS[xl.space];
    const char *u = "";
    if (xl_front || !xl_is_drone())
        fmt_int(b, xl.space * 100 / (int32_t)(FX_NSPACE - 1u)), u = "%";
    else if (!d)
        str_cpy(b, "OFF", 12);
    else if (d == 65535u)
        str_cpy(b, "FOREVER", 12);
    else if (d >= 1200u)
        fmt_int(b, (int32_t)(d / 600u)), u = " MIN";
    else
        fmt_int(b, (int32_t)(d / 10u)), u = " S";
    while (*b)
        b++;
    str_cpy(b, u, 5);
}
static int32_t xl_dark(int32_t v) { return -(v * (120 - v) * 56 / 3200); }   /* KNOB 1 to track 1's filter: most of it early */
UI_SMALL static void xl_knob_out(uint32_t k)                   /* a knob to where it acts */
{
    int32_t v = xl.kv[k];
    if (xl_front) {
        uint32_t l;
        if (k == 0u)
            TDRUM->p[P_TFLT] = (int16_t)(-v * 48 / 40);
        else if (k == 1u)                            /* lower, and longer */
            for (l = 0; l < DRUM_LANES; l++) {
                uint32_t w = XL_KIT[xl_kit].tw[l];
                drum_tune[l] = (int8_t)clamp((int32_t)(w >> 4) - 8 - (v * 7 + 49) / 99, DRUM_TUNE_MIN, DRUM_TUNE_MAX);
                drum_dec[l] = (int8_t)clamp((int32_t)(w & 15u) - 4 + (v * 2 + 49) / 99, DRUM_DEC_MIN, DRUM_DEC_MAX);
            }
        else if (k == 2u)                            /* (one dust for all: the sound under them keeps its own) */
            song.g[G_DUST] = (int16_t)(((!xl_is_drone() && xl.under_kv[2] > v ? xl.under_kv[2] : v) * 127 + 49) / 99);
        else
            xl_wild = (uint8_t)v;
        return;
    }
    if (!k)
        xl_age = (uint8_t)v;
    if (xl_is_drone()) {
        xl_k[k] = (uint32_t)v;
        return;
    }
    if (k == 0u)
        trk[0].p[P_TFLT] = (int16_t)xl_dark(v);      /* (all the way: dark, not gone) */
    else
        *(k == 1u ? &trk[0].p[P_DIST] : k == 2u ? &song.g[G_DUST] : &trk[0].p[P_CHOR]) = (int16_t)((v * 127 + 49) / 99);
}
UI_SMALL static void xl_space_out(void)
{
    if (xl_front) {
        song.g[G_DRREV] = (int16_t)(xl.space * 127 / (int32_t)(FX_NSPACE - 1u));
        return;
    }
    if (xl_is_drone())
        xsp_set(xl.space, xl.frozen, 7);
    else
        trk[0].p[P_REV] = (int16_t)(xl.space * 127 / (int32_t)(FX_NSPACE - 1u));
}
UI_SMALL static void xl_freeze(uint32_t on)                    /* a recording: the big space's own; else SLOOP's punch-in FREEZE */
{
    xl.frozen = (uint8_t)on;
    if (xl_is_drone()) {
        xsp_set(xl_front ? xl.under_space : xl.space, on, 7);
    } else {
        punch.keybit = 0;
        punch.req = on ? PX_FREEZE : -1;
    }
}
UI_SMALL static void xl_knobs_in(void)                         /* a new sound: the knobs show it as it is */
{
    uint32_t k;
    if (xl_is_drone()) {
        const xl_drone_t *d = &XL_DRONES[xl.on];
        for (k = 0; k < 4u; k++) {
            xl.kv[k] = d->k[k];
            xl_knob_out(k);
        }
        xl.space = d->space;
        return;
    }
    for (xl.kv[0] = 0; xl.kv[0] < 40 && xl_dark(xl.kv[0]) > trk[0].p[P_TFLT];)
        xl.kv[0]++;
    xl_age = (uint8_t)xl.kv[0];
    xl.kv[1] = trk[0].p[P_DIST] * 99 / 127;
    xl.kv[2] = song.g[G_DUST] * 99 / 127;
    xl.kv[3] = trk[0].p[P_CHOR] * 99 / 127;
    xl.space = (uint8_t)(trk[0].p[P_REV] * (int32_t)(FX_NSPACE - 1u) / 127);
}

/* ---- the surprises */
UI_SMALL static void xl_pedals(uint32_t n)                     /* the first n of eight pedals are on (0: as it was) */
{
    static const uint8_t TO[2][4] = {{0, 55, 40, 85}, {0, 80, 45, 85}};   /* a bank sound, a recording */
    uint32_t k;
    int32_t d;
    for (k = 1; k < 4u; k++) {
        d = TO[xl_is_drone()][k] - xl.egg_kv[k];
        xl.kv[k] = xl.egg_kv[k] + (d > 0 ? d * (int32_t)n / 8 : 0);
        xl_knob_out(k);
    }
    d = 15 - xl.egg_space;
    xl.space = (uint8_t)(xl.egg_space + (d > 0 ? d * (int32_t)n / 8 : 0));
    xl_space_out();
    xl.egg_n = (uint8_t)n;
}
UI_SMALL static void xl_egg_stop(void)
{
    if (xl.egg == 3u)
        xl_pedals(0);
    if (xl.egg > 1u)
        xl.egg_until = 0;                            /* (the birthday stays up, whatever is touched) */
    xl.egg = xl_lull = 0;
}
UI_SMALL static void xl_egg_start(void)
{
    static const uint8_t AURA[3] = {40, 67, 8};
    uint32_t k;
    xl.egg = (uint8_t)(xl_ed % 3u + 1u);
    xl.egg_until = fm1_ms + XL_EGG_MS[xl.egg - 1u];
    xl.aura += AURA[xl.egg - 1u];
    xl.zine = 0;
    xl.strip_until = 0;
    for (k = 0; k < 4u; k++)
        xl.egg_kv[k] = xl.kv[k];
    xl.egg_space = xl.space;
    xl.egg_n = 0;
    xl_lull = xl.egg == 2u;
}
UI_SMALL static void xl_egg_tick(void)
{
    uint32_t left = xl.egg_until - fm1_ms, t, n;
    if (!xl.egg)
        return;
    if (left - 1u >= XL_EGG_MS[xl.egg - 1u]) {       /* (over) */
        xl_egg_stop();
        return;
    }
    t = XL_EGG_MS[xl.egg - 1u] - left;
    n = t < 400u ? 0u : (t - 400u) / 550u + 1u;      /* (as xl_unc draws them) */
    if (xl.egg == 3u && (n > 8u ? 8u : n) != xl.egg_n)
        xl_pedals(n > 8u ? 8u : n);
}

/* ---- LFO: James's pedals. Each is a knob moved for him, or the tremolo; off again, a knob goes back unless he has turned it */
UI_SMALL static void xl_pedal(void)
{
    static const uint8_t K[5] = {1, 3, 0, 0, 2}, TO[5] = {60, 85, 0, 16, 60};
    uint32_t i = xl.ped++, k = K[i];
    if (i == 2u) {
        xl_trem = 1;
    } else if (i == 3u) {
        xl.ped_space = xl.space;
        if (xl.space < TO[i])
            xl.space = TO[i];
        xl.ped_space_to = xl.space;
        xl_space_out();
    } else {
        xl.ped_kv[k] = (uint8_t)xl.kv[k];
        if (xl.kv[k] < TO[i])
            xl.kv[k] = TO[i];
        xl.ped_to[k] = (uint8_t)xl.kv[k];
        xl_knob_out(k);
    }
}
UI_SMALL static void xl_pedals_off(void)
{
    static const uint8_t K[5] = {1, 3, 0, 0, 2};
    uint32_t i, k;
    for (i = 0; i < xl.ped; i++) {
        k = K[i];
        if (i == 3u && xl.space == xl.ped_space_to) {
            xl.space = xl.ped_space;
            xl_space_out();
        } else if (k && xl.kv[k] == xl.ped_to[k]) {
            xl.kv[k] = xl.ped_kv[k];
            xl_knob_out(k);
        }
    }
    xl.ped = xl_trem = 0;
}

/* ---- the drums (xl_drums.c): the kit onto the drum track, and in front of the sound that is on */
UI_SMALL static void xl_kit_out(void)
{
    const xl_kit_t *d = &XL_KIT[xl_kit];
    uint32_t k;
    TDRUM->p[P_E0] = (int16_t)(DRUM_SAMPLED + d->kit);
    TDRUM->p[P_MUTE] = 0;
    song.g[G_DRLVL] = d->level;
    song.g[G_DRDLY] = d->echo;
    xl_bpm = d->bpm;
    if (xl_beat)
        song.g[G_BPM] = xl_bpm;
    for (k = 0; k < 4u; k++) {
        xl.kv[k] = d->k[k];
        xl_knob_out(k);
    }
    xl.space = d->space;
    xl_space_out();
    xl.kitted = 1;
}
UI_SMALL static void xl_front_on(void)
{
    if (xl_front)
        return;
    memcpy(xl.under_kv, xl.kv, sizeof xl.kv);
    xl.under_space = xl.space;
    xl_front = 1;
}
UI_SMALL static void xl_front_off(void)
{
    if (!xl_front)
        return;
    xl_front = xl_steps = xl.seq_down = 0;
    memcpy(xl.kv, xl.under_kv, sizeof xl.kv);
    xl.space = xl.under_space;
    xl.pick = xl.on;
    song.g[G_DUST] = 0;
    xl_knob_out(2);
}
UI_SMALL static void xl_beat_set(uint32_t on)
{
    if (on == xl_beat)
        return;
    if (on && !xl.kitted) {                          /* (none picked yet: the first) */
        uint32_t f = xl_front;
        xl_front_on();
        xl_kit_out();
        if (!f)
            xl_front_off();
    }
    if (on) {                                        /* what follows a tempo, follows the beat's */
        xl.bpm_was = song.g[G_BPM];
        song.g[G_BPM] = xl_bpm;
    } else {
        song.g[G_BPM] = xl.bpm_was;
    }
    xl_beat = (uint8_t)on;
}

/* ---- his own beats */
static uint8_t flash_ok;                             /* (felucca.c) */
static int st_read(uint32_t off, void *dst, uint32_t n);
static int st_erase(uint32_t off);
static int st_prog(uint32_t off, const void *src, uint32_t n);
static uint32_t st_crc32(const void *p, uint32_t n);
#define XL_BEATS_AT 0xFB000u                         /* a sector of its own (add_xlos.py). A power cut while it is written loses them */
#define XL_BEATS_ID 0x31424C58u                      /* "XLB1": the sixteen kits in the order they have in xl_drums.py */
typedef struct { uint32_t id, mine, crc, plays, grid[XL_NKIT][DRUM_LANES][2], undo_kit, ucrc, undo[DRUM_LANES][2]; } xl_beats_t;
_Static_assert(sizeof(xl_beats_t) <= sizeof main_scratch.st, "the beats fit the scratch");
UI_SMALL static uint32_t xl_playing(uint32_t k);
UI_SMALL static void xl_play_beat(uint32_t k, uint32_t p);
UI_SMALL static void xl_beats_load(void)
{
    xl_beats_t *b = (xl_beats_t *)main_scratch.st;
    uint32_t k, i;
    int ok = flash_ok && !st_read(XL_BEATS_AT, b, sizeof *b) && b->id == XL_BEATS_ID && b->crc == st_crc32(b->grid, sizeof b->grid);
    xl_mine = ok ? (uint16_t)b->mine : 0u;
    xl_plays = ok ? b->plays : ~0u;                  /* (all ones before there was a choice: his) */
    for (k = 0; k < XL_NKIT; k++) {
        for (i = 0; i < DRUM_LANES * 2u; i++)
            xl_his[k][i / 2u][i & 1u] = xl_mine >> k & 1u ? b->grid[k][i / 2u][i & 1u] : 0u;
        xl_play_beat(k, xl_playing(k));
    }
    if (ok && b->undo_kit <= XL_NKIT && b->ucrc == st_crc32(b->undo, sizeof b->undo)) {
        xl.undo_kit = (uint8_t)b->undo_kit;
        memcpy(xl.undo, b->undo, sizeof xl.undo);
    }
}
UI_SMALL static void xl_beats_keep(void)             /* every pass: once nothing sounds, as an erase stops the sound for ~50 ms */
{
    xl_beats_t *b = (xl_beats_t *)main_scratch.st;
    uint32_t i;
    int bad;
    if (!xl.keep || !flash_ok || song.playing || transport_req || fm1_ms - ui_input_ms < 1500u || fm1_ms - xl.keep_t < 5000u || !audio_quiet())
        return;
    xl.keep_t = fm1_ms;                              /* (if it fails: again in 5 s) */
    b->id = XL_BEATS_ID;
    b->mine = xl_mine;
    b->plays = xl_plays;
    for (i = 0; i < XL_NKIT * DRUM_LANES * 2u; i++)
        b->grid[i / (DRUM_LANES * 2u)][i / 2u % DRUM_LANES][i & 1u] = xl_his[i / (DRUM_LANES * 2u)][i / 2u % DRUM_LANES][i & 1u];
    b->crc = st_crc32(b->grid, sizeof b->grid);
    b->undo_kit = xl.undo_kit;
    memcpy(b->undo, xl.undo, sizeof b->undo);
    b->ucrc = st_crc32(b->undo, sizeof b->undo);
    bad = st_erase(XL_BEATS_AT);
    for (i = sizeof *b; i && !bad;) {                /* the head last: it says the rest is there */
        i = (i - 1u) & ~255u;
        bad = st_prog(XL_BEATS_AT + i, main_scratch.st + i, sizeof *b - i < 256u ? sizeof *b - i : 256u);
    }
    if (bad)
        return;
    xl.keep = 0;
    if (xl_on)
        xl_strip("YOUR BEAT", "SAVED", 255);
}
UI_SMALL static uint32_t xl_playing(uint32_t k) { uint32_t p = xl_plays >> (2u * k) & 3u; return p == 1u ? 1u : p == 2u || !(xl_mine >> k & 1u) ? 2u : 3u; }
UI_SMALL static void xl_play_beat(uint32_t k, uint32_t p)     /* 1 an empty one, 2 the kit's own, 3 his */
{
    uint32_t i;
    xl_plays = (xl_plays & ~(3u << (2u * k))) | p << (2u * k);
    xl_own_beat(k);
    for (i = 0; p != 2u && i < DRUM_LANES * 2u; i++)
        xl_grid[k][i / 2u][i & 1u] = p == 3u ? xl_his[k][i / 2u][i & 1u] : 0u;
}
UI_SMALL static void xl_step_key(uint32_t w)         /* white key w */
{
    uint32_t s = xl.page * 16u + w, bit = 1u << (s & 31u), on, k = xl_kit;
    volatile uint32_t *g = xl_grid[k][xl_lane];
    if (s >= XL_KIT[k].len)
        return;
    if (xl_playing(k) != 3u) {                       /* a new one of his, from what plays: the one he had stays at hand */
        if (xl_mine >> k & 1u) {
            memcpy(xl.undo, xl_his[k], sizeof xl.undo);
            xl.undo_kit = (uint8_t)(k + 1u);
        }
        xl_mine |= (uint16_t)(1u << k);
        xl_plays |= 3u << (2u * k);
    }
    on = (g[0] | g[1]) & bit;
    g[0] &= ~bit;
    g[1] = on ? g[1] & ~bit : g[1] | bit;
    if (!on && !xl_beat)
        xl_try = xl_lane + 1u;
    for (s = 0; s < DRUM_LANES * 2u; s++)
        xl_his[k][s / 2u][s & 1u] = xl_grid[k][s / 2u][s & 1u];
    xl.keep = 1;
}
UI_SMALL static void xl_beat_swap(void)              /* his -> empty -> the kit's own -> (the one he had before that ->) his */
{
    uint32_t k = xl_kit, p = xl_playing(k), i;
    p = p == 3u ? 1u : p == 1u ? 2u : xl_mine >> k & 1u ? 3u : 1u;
    i = p == 3u && xl.undo_kit == k + 1u;
    if (i) {
        uint32_t t[DRUM_LANES][2];
        memcpy(t, xl_his[k], sizeof t);
        memcpy(xl_his[k], xl.undo, sizeof t);
        memcpy(xl.undo, t, sizeof t);
    }
    xl_play_beat(k, p);
    xl_strip(p == 1u ? "BEAT" : p == 2u ? "THE KIT'S" : i ? "YOUR OTHER BEAT" : "YOUR BEAT", p == 1u ? "EMPTY" : p == 2u ? "OWN BEAT" : "BACK", 255);
    xl.keep = 1;
}

/* ---- the sound */
/* a user slot as an instrument. Chops have a key each, wherever the editor put them: the octave goes there */
UI_SMALL static void xl_sample(uint32_t k)
{
    int16_t *p = trk[0].p;
    uint32_t e, i, low = 127, chops = usr_nz[k] > 1u;
    for (e = 0; e < NENGINES && ENGINES[e] != &ENG_SAMPLE; e++)
        ;
    set_engine_of(&trk[0], e);
    p[P_E0] = (int16_t)(SMP_NSETS + k);
    p[P_ATK] = 0;
    p[P_SUS] = 127;
    p[P_REL] = 40;
    p[P_DLY] = 0;
    for (i = 0; i < usr_nz[k]; i++) {
        chops &= usr_zone[k][i].lo == usr_zone[k][i].hi;
        if (usr_zone[k][i].lo < low)
            low = usr_zone[k][i].lo;
    }
    if (chops) {
        if (!xl.oct_was)
            xl.oct_was = (int8_t)(song.octave + 100);
        song.octave = clamp(((int32_t)low - 53 - 11 * (low < 53u)) / 12, -3, 3);
    }
}
UI_SMALL static void xl_poly(void)                   /* a sound that plays one note at a time, asked for a chord: polyphonic meanwhile */
{
    if (xl_chord || xl_phills) {
        if (!xl.poly_was && trk[0].p[P_VOICE] != V_POLY) {
            xl.poly_was = (uint8_t)(trk[0].p[P_VOICE] + 1);
            trk[0].p[P_VOICE] = V_POLY;
        }
    } else if (xl.poly_was) {
        trk[0].p[P_VOICE] = xl.poly_was - 1;
        xl.poly_was = 0;
    }
}
/* ALL THE PHILLS: the sound that is on
 * as a choir of itself. A sound of the bank comes in slowly, rings on, gets its octave and twelfth, chorus and a big reverb.
 * A recording is four of its players, and a pad of the bank with them on track 1, all in the big space */
static const uint8_t XL_PH_P[9] = {P_ATK, P_SUS, P_REL, P_DIST, P_CHOR, P_DLY, P_REV, P_LEVEL, P_TFLT};
UI_SMALL static void xl_ph_in(void)
{
    static const int8_t LO[9] = {62, 96, 98, 0, 80, 30, 104, 0, -64}, HI[9] = {127, 127, 127, 8, 127, 60, 127, 88, -7};
    static const uint8_t K[4] = {8, 22, 0, 34};
    uint32_t k, soft;
    if (xl_is_drone()) {
        const char *pad = xl_take ? "CHOIR AAH" : "WARM PAD";
        for (k = 0; k < NBANK - 1u && !str_eq(BANK[k].name, pad); k++)
            ;
        preset_go_to(&trk[0], k);
        trk[0].p[P_LEVEL] = 70;
        xl.mute_t = fm1_ms + 90u;
    }
    soft = trk[0].p[P_SUS] < 90;                     /* (a pluck that goes on is louder than it was meant to be) */
    for (k = 0; k < 9u; k++) {
        xl.ph.p[k] = trk[0].p[XL_PH_P[k]];
        trk[0].p[XL_PH_P[k]] = (int16_t)clamp(trk[0].p[XL_PH_P[k]], LO[k], k == 7u && soft ? 66 : HI[k]);
    }
    memcpy(xl.ph.kv, xl.kv, sizeof xl.kv);
    xl.ph.space = xl.space;
    xl.ph.on = xl.on;
    if (xl_is_drone()) {
        for (k = 0; k < 4u; k++) {
            xl.kv[k] = K[k];
            xl_knob_out(k);
        }
        xl.space = 13;
        xl_space_out();
    } else {
        xl_knobs_in();
    }
}
UI_SMALL static void xl_ph_out(void)
{
    uint32_t k;
    if (xl.ph.on != xl.on)
        return;
    for (k = 0; k < 9u; k++)
        trk[0].p[XL_PH_P[k]] = xl.ph.p[k];
    if (xl_is_drone()) {
        memcpy(xl.kv, xl.ph.kv, sizeof xl.kv);
        for (k = 0; k < 4u; k++)
            xl_knob_out(k);
        xl.space = xl.ph.space;
        xl_space_out();
    } else {
        xl_knobs_in();
    }
}
UI_SMALL static void xl_load(uint32_t i)
{
    uint32_t was = xl_is_drone() && xl.started, feed = was && XL_DRONES[xl.on].doom, pedals = xl.ped;
    xl_egg_stop();
    if (i >= XL_NMEL) {
        xl_front_on();
        xl.pick = (uint8_t)i;
        xl_kit = (uint8_t)(i - XL_NMEL);
        xl_kit_out();
        return;
    }
    if (xl_front) {
        xl_front_off();
        if (i == xl.on)                              /* (it never went away) */
            return;
    }
    if (xl.grass && i != xl.on)
        xl.latch = 0;                                /* (the bed was the other sound's) */
    xl.poly_was = 0;
    if (xl.oct_was) {
        song.octave = xl.oct_was - 100;
        xl.oct_was = 0;
    }
    if (xl.frozen)
        xl_freeze(0);
    xl.on = xl.pick = (uint8_t)i;
    xl.started = 1;
    song.g[G_DUST] = 0;
    if (xl_is_drone()) {
        xl_take = XL_DRONES[i].take;
        xl_want = 1;
        xl.hold = 1;
        while (xl_count(xl.latch) > XL_NV)
            xl.latch &= xl.latch - 1u;
        xl_knobs_in();
        xsp_set(xl.space, 0, 7);
    } else {
        if (i >= XL_USR)
            xl_sample(i - XL_USR);
        else
            preset_go_to(&trk[0], i - XL_ND);
        xl_want = 0;
        xl.hold = xl_kind(i) <= (uint32_t)XL_S_DRONE;
        if (!xl.hold)
            xl.latch = 0;
        xl_knobs_in();
        xl.mute_t = fm1_ms + (was ? 260u : 90u);     /* (the voices swap; from a drone, the echo's memory too) */
    }
    for (xl.ped = 0; xl.ped < pedals;)               /* (his pedals stay on) */
        xl_pedal();
    if (i < XL_ND && XL_DRONES[i].doom)
        xl_doom = 1;
    else if (feed)
        xl_doom = 0;                                 /* (it came with the sound just left) */
    if (xl_phills)
        xl_ph_in();
    xl_poly();
    xl_voices();
    xl_keys();
}
UI_SMALL static void xl_choose(uint32_t i)                     /* shown at once, loaded when the knob rests */
{
    xl.pick = (uint8_t)i;
    xl.pick_t = fm1_ms;
    xl_strip(xl_name(i), i < XL_ND ? "" : xl_kind_name(i), 255);
}

UI_SMALL static void xl_all_the_phills(void)
{
    uint32_t on = !xl_phills;
    xl_front_off();
    xl_phills = (uint8_t)on;
    if (on)
        xl_ph_in();
    else
        xl_ph_out();
    xl_poly();
    xl.mute_t = fm1_ms + 90u;                        /* (what is held starts again, as many or as one) */
    xl_voices();
    xl_wake();
    xl_strip("THE PHILLS", on ? "ALL OF THEM" : "JUST ONE", 255);
}

/* ---- the lullaby, in the ISR: Brahms, Wiegenlied (1868), in F, on track 2 like DOOMSCROLL. An eighth is a quarter second */
static void xl_lullaby(uint32_t n)
{
    static const uint8_t TUNE[][2] = {{69, 1}, {69, 1}, {72, 3}, {69, 1}, {69, 2}, {72, 4}, {69, 1}, {72, 1}, {77, 2}, {76, 3},
        {74, 1}, {74, 2}, {72, 2}, {67, 1}, {69, 1}, {70, 3}, {67, 1}, {67, 1}, {69, 1}, {70, 4}, {67, 1}, {70, 1}, {76, 1},
        {74, 1}, {72, 2}, {76, 2}, {77, 5}};
    static const uint8_t LOW[8] = {53, 53, 53, 53, 48, 48, 48, 53};   /* a bar each, after the two notes ahead of it */
    static uint32_t t, at, i, next;
    static uint8_t on, hi, lo;
    if (on && (!xl_lull || t >= next)) {
        if (hi) input_off(&trk[1], hi);
        hi = 0;
    }
    if (!xl_lull) {
        if (lo) input_off(&trk[1], lo);
        on = lo = 0;
        return;
    }
    if (!on)
        on = 1, t = next = at = i = 0;
    if (t >= next && i < sizeof TUNE / sizeof TUNE[0]) {
        if (at >= 2u && (at - 2u) % 6u == 0u && (at - 2u) / 6u < 8u) {
            if (lo) input_off(&trk[1], lo);
            lo = LOW[(at - 2u) / 6u];
            input_on(&trk[1], lo, 62u);
        }
        hi = TUNE[i][0];
        input_on(&trk[1], hi, 84u);
        at += TUNE[i][1];
        next += TUNE[i++][1] * 11025u;
    }
    t += n;
}

/* ---- the arp, in the ISR: XL OS's own and not SLOOP's, so that it keeps time with the beat. step: xl_drummer's */
static void xl_arper(uint32_t n, uint32_t step)
{
    static uint32_t t, left, i;
    static uint8_t on, by, was;
    uint32_t cnt = xl_arp_n, every = 4u >> xl_arp_rate, len, m = 2u * cnt, q;
    int run = xl_arp && cnt && !xl_lull;
    if (on && (!run || left <= n)) {
        input_off(&trk[by], on);
        on = 0;
    }
    left -= n;
    if (!run) {
        was = 0;
        return;
    }
    len = (uint32_t)FS * 15u * every / (uint32_t)clamp(song.g[G_BPM], 40, 240);
    t += n;
    if (xl_beat ? !step || (step - 1u) % every : was && t < len)
        return;
    t = was && t >= len && t - len < len ? t - len : 0u;
    if (!was)
        i = 0;
    was = 1;
    if (xl_arp == 3u) {
        q = xl_rnd() % m;
    } else if (xl_arp == 2u) {
        q = i % (2u * m - 2u);
        q = q < m ? q : 2u * m - 2u - q;
    } else {
        q = i % m;
    }
    i++;
    if (on)
        input_off(&trk[by], on);
    by = xl_arp_trk;
    on = (uint8_t)(xl_arp_l[q % cnt] + (q < cnt ? 0u : 12u));
    xl_arp_in = 1;
    input_on(&trk[by], on, (by ? 66u : 92u) + (q ? 0u : 14u));
    xl_arp_in = 0;
    left = len * 5u / 8u;
}
UI_SMALL static void xl_arp_out(void)                          /* what it has: the notes latched, or the keys down */
{
    uint32_t m = xl.hold ? xl.latch : xl_front || xl.grass ? 0u : fm1_in.notes, k, i, j, q, n = 0, up = xl_is_drone() ? 12u : 0u;
    uint8_t c[4], l[sizeof xl_arp_l];
    for (k = 0; k < 27u; k++)
        for (i = 0, j = m >> k & 1u ? xl_notes(k, c) : 0u; i < j && n < sizeof l; i++) {
            for (q = n; q && l[q - 1u] > c[i]; q--)  /* (low to high, a note two chords share once) */
                l[q] = l[q - 1u];
            l[q] = c[i];
            n++;
            if (q && l[q - 1u] == c[i])
                for (n--; q < n; q++)
                    l[q] = l[q + 1u];
        }
    for (i = 0; i < n; i++)
        xl_arp_l[i] = (uint8_t)(l[i] + up);
    xl_arp_trk = up != 0u;
    xl_arp_n = (uint8_t)(!up && fm1_ms < xl.mute_t ? 0u : n);   /* (a new sound swaps in) */
}

/* ---- DOOMSCROLL, in the ISR (riffs, and a spiral). A riff of eight places, made of
 * the notes held (it follows the chord), goes round, and every other bar one of its notes changes. The battery lasts about two
 * minutes: more notes to the beat, then wider, with more echo, until the phone dies: it sinks and stops, is quiet for a
 * while, and begins again with another riff. Always on the clock the beat and the memes keep (mf, xl_meme.c) */
#define XL_DOOM_S 25u                                /* seconds to each of the five moods */
#define XL_DOOM_DYING 5u
#define XL_DOOM_DEAD 6u
#define XL_REST 255u
static volatile uint8_t xl_mood, xl_batt = 100, xl_swipe;      /* 0..4, dying, dead; in %; + 1: the next riff, please */
static struct { uint8_t deg[8], bars; uint32_t t; } dm;

static uint32_t xl_doom_near(uint32_t d)             /* a note next to d or not far */
{
    return (d + (xl_rnd() >> 9) % 5u + 6u) & 7u;     /* (-2 .. 2, of eight; the feed has its own number) */
}
static void xl_doom_riff(void)                       /* four places, then the same four with another end */
{
    uint32_t i, d = xl_rnd() >> 29;
    for (i = 0; i < 4u; i++) {
        dm.deg[i] = (uint8_t)(i && (xl_rnd() >> 9) % 3u == 0u ? XL_REST : d);
        d = xl_doom_near(d);
    }
    for (; i < 8u; i++)
        dm.deg[i] = dm.deg[i - 4u];
    dm.deg[6u + (xl_rnd() >> 31)] = (uint8_t)d;
    dm.bars = 0;
}
static void xl_doomer(uint32_t n)
{
    static const uint8_t UNIT[2][7] = {{2, 2, 1, 1, 1, 2, 0}, {4, 4, 2, 2, 1, 2, 0}};   /* sixteenths a place: to 110 BPM, over */
    static const uint8_t SEND[7] = {0, 10, 22, 36, 52, 60, 60};
    static uint32_t left, rat;
    static uint8_t on, last, was, swiped;
    uint32_t mood, unit, place, d, note, vel, gate, bar;
    int32_t sink = 0;
    if (on && (left <= n || !xl_doom || xl_lull)) {
        input_off(&trk[1], on);
        on = 0;
    }
    left = left > n ? left - n : 0u;
    if (!xl_doom || xl_lull) {
        was = 0;
        rat = 0;
        xl_mood = 0;
        xl_batt = 100;
        xl_doom_wow = 0;
        xl_doom_send = 0;
        return;
    }
    if (!was) {                                      /* the phone comes out: at once, unless the beat says when */
        was = 1;
        swiped = xl_swipe;
        dm.t = 0;
        xl_mood = 0;
        xl_doom_riff();
        if (!xl_beat) {
            mf.cnt = mf.pos = 0;
            mf.step = 1;
        }
    }
    dm.t += n;
    if (swiped != xl_swipe) {
        swiped = xl_swipe;
        xl_doom_riff();
        if (xl_mood >= XL_DOOM_DYING)                /* (it is plugged in) */
            dm.t = 0, xl_mood = 0;
    }
    mood = xl_mood;
    bar = mf.step && !(mf.cnt & 15u);
    if (mood < XL_DOOM_DYING) {
        d = dm.t / (XL_DOOM_S * FS);
        xl_batt = (uint8_t)(d < 5u ? 100u - dm.t / (XL_DOOM_S * 5u * FS / 99u) : 1u);
        if (bar && d > mood)
            mood = d < 5u ? d : XL_DOOM_DYING;
        if (mood == XL_DOOM_DYING)
            dm.t = 0;
    } else if (mood == XL_DOOM_DYING) {              /* two octaves down in two seconds */
        sink = (int32_t)(dm.t / 32u) * -(24 * 4096) / (int32_t)(2u * FS / 32u);
        if (dm.t >= 2u * FS) {
            dm.t = 0;
            mood = XL_DOOM_DEAD;
            if (on)
                input_off(&trk[1], on);
            on = 0;
        }
    } else {                                         /* (its last note rings out down there) */
        xl_batt = 0;
        sink = dm.t < FS ? -(24 * 4096) : 0;
        if (dm.t >= 7u * FS && bar) {
            dm.t = 0;
            mood = 0;
            xl_doom_riff();
        }
    }
    xl_mood = (uint8_t)mood;
    xl_doom_wow = sink;
    xl_doom_send = SEND[mood];
    if (rat && (rat = rat > n ? rat - n : 0u) == 0u && last && mood < XL_DOOM_DEAD) {   /* a stutter, half a step on */
        if (on)
            input_off(&trk[1], on);
        on = last;
        input_on(&trk[1], on, 50u);
        left = mf.slen / 3u;
    }
    unit = UNIT[xl_beat ? xl_bpm > 110u : song.g[G_BPM] > 110][mood];
    if (!mf.step || !unit || mf.cnt % unit || !xl_feed_n)
        return;
    if (bar && ++dm.bars >= (mood > 2u ? 1u : 2u)) { /* it never stays quite the same */
        d = (xl_rnd() >> 9) % 7u + 1u;
        dm.deg[d] = (uint8_t)((xl_rnd() >> 9) % 4u == 0u ? XL_REST : xl_doom_near(dm.deg[d] & 7u));
        dm.bars = 0;
    }
    place = mf.cnt / unit & 7u;
    d = dm.deg[place];
    gate = mf.slen * unit * 3u / 4u;
    if (d == XL_REST) {                              /* later on the gaps fill with what was just heard, fainter */
        if (mood < 2u || !last)
            return;
        note = last;
        vel = 34u + mood * 3u;
        gate /= 2u;
    } else {
        note = xl_feed[d % xl_feed_n];
        if (mood > 2u && (place & 1u) && (mf.cnt & 8u) && note < 92u)
            note += 12u;                             /* wider */
        vel = 58u + mood * 6u + (place ? 0u : 12u) + (xl_rnd() >> 29);
        if (mood == 4u && xl_rnd() >> 30 == 0u)
            rat = mf.slen / 2u;
    }
    if (on)
        input_off(&trk[1], on);
    on = last = (uint8_t)note;
    left = gate;
    input_on(&trk[1], on, vel);
    xl_doom_note = on;
    xl_doom_n++;
}
static void xl_events(uint32_t n)
{
    uint32_t step = xl_drummer(n);
    xl_wow = xl_tape() + xl_meme_clock(n, step, xl_beat, (uint32_t)(xl_beat ? xl_bpm : song.g[G_BPM]));
    xl_lullaby(n);
    xl_arper(n, step);
    xl_looper(n, step);
    xl_doomer(n);
    if (xl_phills) {                                 /* the choir swells, no two together: every 8 to 15 seconds */
        static uint32_t ph[8];
        uint32_t i;
        for (i = 0; i < 8u; i++)
            xl_swell[i] = 21500 + ((xl_sine(ph[i] += 210000u + 29000u * (i * 5u & 7u)) * 9000) >> 15);
    }
}
UI_SMALL static void xl_feed_out(void)                         /* what it has: the notes held low to high, then an octave up */
{
    static const uint8_t PENTA[5] = {0, 3, 5, 7, 10};
    uint32_t m = xl.latch ? xl.latch : xl.chord, k, n = 0, i, j, up = xl_is_drone() ? 12u : 0u;
    uint8_t c[4];
    for (k = 0; k < 27u; k++)
        for (i = 0, j = m >> k & 1u ? xl_notes(k, c) : 0u; i < j && n < 6u; i++)
            if (c[i] < 100u)
                xl_feed[n++] = (uint8_t)(c[i] + up);
    if (n == 1u)                                     /* (one note: its fifth too, or there is no riff) */
        xl_feed[n++] = (uint8_t)(xl_feed[0] + 7u);
    for (i = 0, k = n; i < k; i++)
        xl_feed[n++] = (uint8_t)(xl_feed[i] + 12u);
    if (!n)
        for (; n < 10u; n++)
            xl_feed[n] = (uint8_t)(53u + PENTA[n % 5u] + 12u * (n / 5u));   /* nothing held: F minor pentatonic */
    xl_feed_n = (uint8_t)n;
}

/* anything to be heard: SLOOP's saves in the background wait for it, as an erase stops the sound for ~50 ms (project.c
 * audio_quiet, which knows SLOOP's own voices only) */
UI_SMALL static int xl_sounding(void)
{
    uint32_t v;
    for (v = 0; v < XL_NV; v++)
        if (xl_v[v].gate || xl_v[v].amp)
            return 1;
    return xl_beat || xl_lp > 1u || (xl_arp && xl_arp_n) || xl_level >= 64u;               /* (the beat between two hits, the space's tail) */
}
/* ---- in and out of SLOOP's studio */
UI_SMALL static void xl_track(void)                            /* XL OS plays track 1: it must answer the keys, and stop when told */
{
    song.sel = 0;
    song.solo = 0;
    trk[0].p[P_MUTE] = 0;
    trk[0].p[P_AHOLD] = 0;                           /* (SEL is what holds notes here) */
}
UI_SMALL static void xl_lock(uint32_t on)            /* the meme on the screen stays there, and does its thing to the sound (xl_meme.c) */
{
    xl.lock = (uint8_t)on;
    xl_mfx_to = on ? (uint8_t)(XL_MEME_FX[xl.meme] + 1u) : 0u;
    xl.zine = 0;
    xl_redraw = 1;
}
/* ---- TOUCH GRASS: the bed goes down with the sun
 * in a minute, and the keys play over it at full level, as long as they are down, into more and more SPACE. The sun is down:
 * the bed is gone, and once the tune ends too its tail dies away, and it sleeps */
UI_SMALL static void xl_sun_down(void)
{
    uint32_t v;
    xl_front_off();
    if (xl.frozen)
        xl_freeze(0);
    xl.grass = 1;
    xl.sunk = 0;
    xl.grass_t = xl.sun_t = fm1_ms;
    xl.play_t = fm1_ms - 60000u;
    xl.sun_on = xl.on;
    xl.sun_from = xl.sun_now = xl.space;
    xl.mom = 0;
    for (v = 0; v < 4u; v++)
        xl_bed_n[v] = xl.hold || xl_arp ? 0xFFFFFFFFu : 0u;
    for (v = 0; v < XL_NV; v++)
        xl_v[v].bed = 1;
    xl_played = 0;
    xl_sun = 1;
    xl.seed = xl_dice();
    xl_strip("NOW PLAY", "THE ENDING", 255);
    xl.strip_until = fm1_ms + 4000u;
}
UI_SMALL static void xl_sun_up(void)                 /* over, or called off: everything as it was */
{
    uint32_t v;
    if (xl.grass && xl.on == xl.sun_on && xl.space == xl.sun_now && !xl_front) {
        xl.space = xl.sun_from;
        xl_space_out();
    }
    xl.grass = xl_sun = 0;
    xl.mom = 0;
    for (v = 0; v < XL_NV; v++)
        xl_v[v].bed = 0;
    xl_bed = 32767;
    xl_fade = 32767;
    xl_voices();
}
UI_SMALL static void xl_sun_tick(void)
{
    uint32_t el = fm1_ms - xl.grass_t, dt = fm1_ms - xl.sun_t, to, k;
    xl.sun_t = fm1_ms;
    if ((fm1_in.notes && !xl_front) || xl_played)
        xl.play_t = fm1_ms;
    xl_played = 0;
    if (el < XL_GRASS_MS) {
        xl_bed = (int32_t)(32767u * (XL_GRASS_MS - el) / XL_GRASS_MS);
        to = xl_is_drone() ? 13u : 17u;              /* SPACE goes there, unless it is turned: 40 s; a sound's reverb, most of it */
        k = xl.sun_from < to ? el / 3500u : el / 1200u;
        if (xl.on == xl.sun_on && xl.space == xl.sun_now && !xl_front) {
            to = xl.sun_from < to ? (xl.sun_from + k < to ? xl.sun_from + k : to) : xl_is_drone() && xl.sun_from > to + k ? xl.sun_from - k : xl_is_drone() ? to : xl.space;
            if (to != xl.space) {
                xl.space = xl.sun_now = (uint8_t)to;
                xl_space_out();
            }
        }
        return;
    }
    if (!xl.sunk) {
        xl.sunk = 1;
        xl_bed = 0;
        xl_loop_off();
        xl_beat_set(0);
        xl_doom = xl_arp = 0;
        xl.latch = 0;
        xl_voices();
        if (song.playing)
            transport_req = 2;
    }
    if (fm1_ms - xl.play_t < 2500u) {                /* still playing: it waits */
        if ((xl_fade += (int32_t)(dt * 80u)) > 32767)
            xl_fade = 32767;
    } else if ((xl_fade -= (int32_t)(dt * 32767u / 14000u)) <= 0) {
        xl_let_go();
        xl_sun_up();
        xl_fade = 0;                                 /* (silent until something is played again) */
        xl.slept = 0;
        xl_strip(xl_ed == 1u ? "W NAP, KING" : "PROUD OF U", "", 255);
        xl.strip_until = fm1_ms + 6000u;
    }
}
UI_SMALL static void xl_enter(void)
{
    vis_on = 0;
    xl_on = 1;
    xl_track();
    sync_reload = 1;
    ui.layer = LY_PLAY;
    xl.prev = fm1_in.notes;
    xl.touch_t = fm1_ms;
    xl.zine = 0;
    if (xl_is_drone())
        xl_want = 1;
    else
        xl_knobs_in();
    xl_keys();
    xl_redraw = 1;
}
UI_SMALL static void xl_studio(void)
{
    xl_egg_stop();
    xl_front_off();
    xl_beat_set(0);
    xl.kitted = 0;                                   /* (the studio may give the drum track another) */
    if (xl.frozen && !xl_is_drone())
        xl_freeze(0);
    xl_pedals_off();
    xl_loop_off();
    xl_mon = 0;
    xl_lock(0);
    xl_rot = 0;
    xl.rot_until = 0;
    xl_doom = xl_arp = xl.arp_down = xl.rec_down = 0;
    xl_sun_up();
    if (xl_phills)
        xl_all_the_phills();
    xl_chord = 0;                                    /* (the studio has its own) */
    xl_poly();
    if (!xl_is_drone())
        xl.latch = 0;
    else if (!xl.latch)
        xl_want = 0;                                 /* (nothing droning: SLOOP has its echo back) */
    xl_on = 0;
    xl.leaving = 1;
    enc_hold = 0;
    go_home();                                       /* the TRACKS screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
}
/* every pass, here or in the studio: the echo's memory, once the sound is down, zeroed and handed on */
UI_SMALL static void xl_tick(void)
{
    if (xl_own == 2u) {
        uint32_t v, to = xl_want;
        memset(dly_buf, 0, sizeof dly_buf);
        memset(punch_ring, 0, sizeof punch_ring);
        xsp_reset();
        for (v = 0; v < XL_NV; v++)
            xl_v[v].amp = 0, xl_v[v].live = 0;
        if (to)
            xsp_set(xl_front ? xl.under_space : xl.space, xl.frozen, 7);
        xl_own = (uint8_t)to;
    }
}

UI_SMALL static uint32_t xl_meme_step(uint32_t m, int32_t d)   /* this edition's zine: its own pages and everyone's */
{
    uint32_t i;
    for (; d; d += d > 0 ? -1 : 1)
        for (i = 0; i < XL_NMEME; i++) {
            m = (m + (d > 0 ? 1u : XL_NMEME - 1u)) % XL_NMEME;
            if (XL_MEME_OWNER[m] == 3u || XL_MEME_OWNER[m] == xl_ed % 3u)
                break;
        }
    return m;
}

UI_SMALL static void xl_input(void)
{
    /* BRAINROT's words and what each does to the sound, by its place in XL_MFX after the memes' (XR_PANIC ..). In UNC and PHILL OS: */
    static const char *const ROT[] = {"BRAINROT'D", "NO THOUGHTS", "SKIBIDI REVERB", "GIVING TINNITUS", "ATE. NO CRUMBS",
                                      "DELULU, TUNED", "CHAT?? REAL??", "CLOCK IT"};
    static const char *const ROT_DAD[] = {"SKIBIDI NAPPY", "LIL BRO IS UP", "ATE. MANY CRUMBS", "CRASHOUT, 3 AM", "MILK MOGGED",
                                          "6 7 NAPS", "DELULU, TIRED", "DADMAXXING"};   /* (as many as ROT) */
    static const uint8_t ROT_DAD_FX[XL_NROT] = {0, 5, 4, 3, 7, 1, 2, 6};
    uint32_t press, notes, down, k, touched, now = fm1_ms;
    int32_t s;
    char b[12];
    xl_tick();
    xl_beats_keep();
    if (!xl.started) {                               /* power-on: the double bass, nothing sounding */
        xl_beats_load();
        xl_track();                                  /* (a project left on another track was loaded) */
        xl_load(0);
        xl.meme = (uint8_t)xl_meme_step(XL_NMEME - 1u, 1);
        xl.touch_t = now;
        xl.strip_until = 0;
        xl.seed = xl_dice();
    }
    if (!xl_on) {
        if (xl.leaving) {                            /* (the EDIT that brought us here: until it is let go) */
            if (fm1_in.buttons >> panel.btn[B_EDIT] & 1u)
                return;
            xl.leaving = 0;
            fm1_input_edges(0);
            fm1_input_note_edges();
        }
        ui_input();
        if (vis_on)                                  /* HOME on the TRACKS screen */
            xl_enter();
        return;
    }
    press = fm1_input_edges(0);
    notes = fm1_in.notes;
    down = (notes & ~xl.prev) | fm1_input_note_edges();
    xl.prev = notes;
    touched = (press | down) != 0u;
    if (touched)
        ui_input_ms = now;
    enc_hold = 0;
    pc_poll();                                       /* (SLOOP's own chores: MIDI Program Change, channels, FM patches) */
    midi_chan_fix();
    fm6_poll();
#define XL_BTN(B) (press >> panel.btn[B] & 1u)
    if (press && xl.egg > 1u)
        xl_egg_stop();
    xl_egg_tick();
    if (XL_BTN(B_EDIT)) {
        xl_studio();
        return;
    }
    /* the keys */
    if (down)
        xl_wake();
    if (xl_front) {
        for (k = 0; k < 27u && xl_steps; k++)        /* (the pads: xl_drummer) */
            if (down >> k & 1u && key_of_lane(lane_of_key(k)) == k)
                xl_step_key(lane_of_key(k));
    } else if (xl.grass) {                           /* as played, whatever HOLD says; the bed's: it is the tune's now */
        if (xl_is_drone())
            xl.latch &= ~down;
        if (xl.mom != (notes | down)) {
            xl.mom = notes | down;
            xl_voices();
        }
    } else if (xl.hold && xl_chord) {                /* one chord at a time: its key again lets it go */
        if (down) {
            for (k = 0; !(down >> k & 1u); k++)
                ;
            xl.latch = xl.latch == 1u << k ? 0u : 1u << k;
            xl.last = (uint8_t)k;
            xl_voices();
        }
    } else if (xl.hold) {
        for (k = 0; k < 27u; k++)
            if (down >> k & 1u) {
                if (!(xl.latch >> k & 1u) && xl_is_drone() && xl_count(xl.latch) >= XL_NV)
                    continue;                        /* six notes is a lot of drone */
                xl.latch ^= 1u << k;
                xl.last = (uint8_t)k;
            }
        if (down)
            xl_voices();
    } else if (down) {
        xl.chord = notes | down;
    }
    if (XL_BTN(B_ENV) || (XL_BTN(B_PLAY) && xl_front)) {
        xl_beat_set(!xl_beat);
        xl_wake();
        xl_strip("BEAT", xl_beat ? XL_KIT[xl_kit].name : "OFF", 255);
    } else if (XL_BTN(B_PLAY)) {
        xl_let_go();
        xl_beat_set(0);
        if (song.playing)
            transport_req = 2;
    }
    if (XL_BTN(B_SCL) && xl_front) {
        xl_roll = !xl_roll;
        xl_strip("ROLL", xl_roll ? "ON" : "OFF", 255);
    } else if (XL_BTN(B_SCL) && !xl_is_drone()) {
        xl.hold = !xl.hold;
        if (!xl.hold)
            xl.latch = 0;
        xl_strip("HOLD", xl.hold ? "ON" : "OFF", 255);
    } else if (XL_BTN(B_SCL)) {
        xl_strip("HOLD", "ALWAYS ON", 255);
    }
    if (XL_BTN(B_FX)) {
        xl_freeze(!xl.frozen);
        xl_strip("SPACE", xl.frozen ? "FROZEN" : "THAWED", 255);
    }
    if (XL_BTN(B_LFO)) {
        if (xl_ed == 0u) {
            xl_all_the_phills();
        } else if (xl_ed == 1u) {
            xl_mon = !xl_mon;
            xl_wake();
            xl_strip("BABY MONITOR", xl_mon ? "ON" : "OFF", 255);
        } else {
            xl_front_off();                          /* (they are for the sound, not for the drums) */
            if (xl.ped < 5u)
                xl_pedal();
            else
                xl_pedals_off();
            xl_wake();
            xl.ped_until = now + 1600u;
            xl.strip_until = xl.rot_until = 0;
        }
    }
    if (XL_BTN(B_GLO))
        xl_strip("HOLD IT, TURN", "PRESETS", 255);
    if (XL_BTN(B_SEQ) && xl_front) {
        xl.seq_down = 1;
        xl.seq_t = now;
    } else if (XL_BTN(B_SEQ)) {
        xl_doom = !xl_doom;
        xl_wake();
        xl.seed = xl_dice();
    }
    if (xl.seq_down && !(fm1_in.buttons >> panel.btn[B_SEQ] & 1u)) {
        xl.seq_down = 0;
        xl_steps = !xl_steps;
        xl.page = 0;
        xl_strip(xl_steps ? "STEPS" : "PADS", xl_steps ? LANE_NAME[xl_lane] : "", 255);
    } else if (xl.seq_down && now - xl.seq_t >= 700u) {
        xl.seq_down = 0;
        xl_beat_swap();
    }
    if ((XL_BTN(B_OCTDN) || XL_BTN(B_OCTUP)) && xl_steps && XL_KIT[xl_kit].len > 16u) {
        xl.page = XL_BTN(B_OCTUP) != 0u;
        xl_strip("STEPS", xl.page ? "17 - 32" : "1 - 16", 255);
    } else if ((XL_BTN(B_OCTDN) || XL_BTN(B_OCTUP)) && xl_front) {
        xl_bpm = (uint8_t)clamp((int32_t)xl_bpm + (XL_BTN(B_OCTUP) ? 4 : -4), 40, 220);
        if (xl_beat)
            song.g[G_BPM] = xl_bpm;
        fmt_int(b, xl_bpm);
        xl_strip("TEMPO", b, 255);
    } else if ((XL_BTN(B_OCTDN) || XL_BTN(B_OCTUP)) && !xl_is_drone()) {
        song.octave = clamp(song.octave + (XL_BTN(B_OCTUP) ? 1 : -1), -3, 3);
        fmt_int(b, song.octave);
        xl_strip("OCTAVE", b, 255);
    } else if (XL_BTN(B_OCTDN) || XL_BTN(B_OCTUP)) {
        xl_octave(XL_BTN(B_OCTUP) ? 1 : -1);
        fmt_int(b, xl_oct);
        xl_strip("OCTAVE", b, 255);
    }
    if (XL_BTN(B_ARP)) {
        xl.arp_down = 1;
        xl.arp_turn = 0;
    }
    if (xl.arp_down && !(fm1_in.buttons >> panel.btn[B_ARP] & 1u)) {   /* (let go: if no knob was turned) */
        static const char *const A[4] = {"OFF", "UP", "UP DOWN", "RANDOM"};
        xl.arp_down = 0;
        if (!xl.arp_turn) {
            xl_arp = (uint8_t)((xl_arp + 1u) & 3u);
            xl_wake();
            xl_strip("ARP", A[xl_arp], 255);
        }
    }
    if (XL_BTN(B_SAVE)) {                            /* BRAINROT, while it is down: another each time, all of them before one comes back */
        if (xl.rots == (1u << XL_NROT) - 1u)
            xl.rots = xl.rot < XL_NROT ? 1u << xl.rot : 0u;
        do
            k = xl_dice() % XL_NROT;
        while (xl.rots >> k & 1u);
        xl.rots |= 1u << k;
        xl.rot = (uint8_t)k;
        xl.word = (xl_ed == 1u ? ROT_DAD : ROT)[k];
        xl_rot = (uint8_t)(XL_NMFX + 1u + (xl_ed == 1u ? ROT_DAD_FX[k] : k));
        xl.rot_t = now;
        xl.seed = xl_dice();
        xl.strip_until = 0;
    }
    if (xl_rot && fm1_in.buttons >> panel.btn[B_SAVE] & 1u) {
        xl.rot_until = now + 300u;
        xl.touch_t = now;
    } else if (xl_rot) {
        xl.rot_until = 0;
        xl_rot = 0;
        if (now - xl.rot_t < 350u)
            xl_strip("BRAINROT", "HOLD IT", 255);
    }
    if (XL_BTN(B_REC)) {
        xl.rec_down = 0;
        if (xl.grass) {
            xl_sun_up();
        } else {                                     /* the loop: at once, but for its end, as a hold means something else */
            xl.rec_t = now;
            xl.rec_down = xl_lp == 3u ? 2 : 1;
            xl_wake();
            if (!xl_lp) {
                xl_lp = 1;
                xl_strip("LOOP", "PLAY NOW", 255);
            } else if (xl_lp == 1u) {
                xl_loop_off();
                xl_strip("LOOP", "OFF", 255);
            }
        }
    }
    if (xl_lp == 2u && (lp.pos >= XL_LP_MAX || (XL_BTN(B_REC) && xl.rec_down))) {
        uint32_t has = xl_loop_close();
        if (has & 1u && xl.hold && !xl_is_drone())
            xl.latch = 0;                            /* (the loop has them now) */
        if (has & 2u)
            xl_arp = xl_doom = 0;                    /* (and these) */
        xl_strip("LOOP", has ? "GOES ROUND" : "TOO SHORT", 255);
    } else if (xl_lp == 2u && now - xl.loop_t >= 500u && (int32_t)(xl.strip_until - now) < 900) {
        xl.loop_t = now;
        fmt_int(b, (int32_t)(lp.pos / FS));
        for (k = 0; b[k]; k++)
            ;
        str_cpy(b + k, " S", 3);
        xl_strip("LOOP", b, lp.pos / (XL_LP_MAX / 100u));
    }
    if (xl.rec_down && !(fm1_in.buttons >> panel.btn[B_REC] & 1u)) {
        if (xl.rec_down == 2u) {
            xl_loop_off();
            xl_strip("LOOP", "OFF", 255);
        }
        xl.rec_down = 0;
    } else if (xl.rec_down && now - xl.rec_t >= 700u) {   /* TOUCH GRASS */
        xl.rec_down = 0;
        if (xl_lp == 1u)
            xl_loop_off();
        xl_sun_down();
    }
    if (xl.grass) {
        xl_sun_tick();
        xl.touch_t = now;                            /* (no screensaver over it) */
    } else if (!xl_fade) {                           /* asleep: a note over MIDI wakes it too, once the old ones are gone */
        if (audio_quiet())
            xl.slept = 1;
        else if (xl.slept)
            xl_wake();
    }
    if ((notes & 0x11u) == 0x11u && !xl_front) {   /* 4 + 0 */
        if (!xl.egg_t)
            xl.egg_t = now;
        if (!xl.egg_done && !xl.egg && now - xl.egg_t >= 800u) {
            xl.egg_done = 1;
            if (xl.hold && !xl_chord && !xl.grass && xl_count(xl.latch | 0x11u) <= XL_NV) {   /* (held already: the two keys just let go of them) */
                xl.latch |= 0x11u;
                xl_voices();
            }
            xl_egg_start();
        }
    } else {
        xl.egg_t = 0;
        xl.egg_done = 0;
    }
    /* the knobs */
    for (k = 0; k < 4u; k++) {
        int32_t max = k ? 99 : 40;
        if (!(s = panel_enc(EN_K1 + k)))
            continue;
        xl_egg_stop();
        xl.kv[k] = clamp(xl.kv[k] + accel(EN_K1 + k, s, max + 1), 0, max);
        xl_knob_out(k);
        if (!k && ED->roman) {                       /* AGE, in Phill's: 0 .. XL */
            static const char *const T[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX"};
            static const char *const X[] = {"", "X", "XX", "XXX", "XL"};
            uint32_t l;
            str_cpy(b, xl.kv[0] ? X[xl.kv[0] / 10] : "0", sizeof b);
            for (l = 0; b[l]; l++)
                ;
            str_cpy(b + l, T[xl.kv[0] % 10], sizeof b - l);
        } else {
            fmt_int(b, xl.kv[k]);
        }
        xl_strip(ED->knob[k], b, (uint32_t)(xl.kv[k] * 100 / max));
        touched = 1;
    }
    if ((s = panel_enc(EN_SELECT)) && xl.arp_down) {
        s = clamp(song.g[G_BPM] + s, 40, 220);
        song.g[G_BPM] = (int16_t)s;
        if (xl_beat)
            xl_bpm = (uint8_t)s;
        fmt_int(b, s);
        xl_strip("TEMPO", b, 255);
        xl.arp_turn = touched = 1;
    } else if (s) {
        xl_egg_stop();
        xl.space = (uint8_t)clamp((int32_t)xl.space + s, 0, (int32_t)FX_NSPACE - 1);
        xl_space_out();
        xl_space_text(b);
        xl_strip("SPACE", b, xl.space * 100u / (FX_NSPACE - 1u));
        touched = 1;
    }
    if ((s = panel_enc(EN_ALGO)) && xl.arp_down) {   /* the chord one key plays */
        xl_chord = (uint8_t)clamp((int32_t)xl_chord + s, 0, (int32_t)XL_NCHORD - 1);
        xl_strip("CHORD", XL_CHORDS[xl_chord], 255);
        xl.arp_turn = touched = 1;
        if (xl_chord && xl_count(xl.latch) > 1u && !xl.grass)   /* (several held: the last of them) */
            xl.latch = xl.latch >> xl.last & 1u ? 1u << xl.last : xl.latch & (0u - xl.latch);
        xl_poly();
        xl.mute_t = now + 25u;                       /* (what is held starts again, as that chord) */
        xl_voices();
    } else if (s && xl_steps) {
        xl_lane = (uint8_t)((xl_lane + (s > 0 ? 1u : DRUM_LANES - 1u)) % DRUM_LANES);
        if (!xl_beat)
            xl_try = xl_lane + 1u;
        touched = 1;
    } else if (s) {
        uint32_t i, on = s > 0 ? 1u : XL_NSND - 1u;
        s = (int32_t)xl.pick + accel(EN_ALGO, s, 40);
        for (i = (uint32_t)((s % (int32_t)XL_NSND + (int32_t)XL_NSND) % (int32_t)XL_NSND); !xl_ok(i);)
            i = (i + on) % XL_NSND;
        xl_choose(i);
        touched = 1;
    }
    if ((s = panel_enc(EN_PRESET))) {
        if (xl.arp_down) {
            static const char *const R[3] = {"1/4", "1/8", "1/16"};
            xl_arp_rate = (uint8_t)clamp((int32_t)xl_arp_rate + (s > 0 ? 1 : -1), 0, 2);
            xl_strip("ARP SPEED", R[xl_arp_rate], 255);
            xl.arp_turn = 1;
        } else if (fm1_in.buttons >> panel.btn[B_GLO] & 1u) {   /* the band meeting */
            if (now >= xl.meet_until) {
                xl_egg_stop();
                xl.egg_until = xl.ped_until = 0;
                if (xl.ped) {
                    xl_front_off();
                    xl_pedals_off();
                }
                xl_mon = 0;
                xl_lock(0);
                if (xl_phills) {
                    xl_all_the_phills();
                }
                xl_ed = (uint8_t)((xl_ed + (s > 0 ? 1u : 2u)) % 3u);
                xl.meet_until = now + 3700u;
                xl.meme = (uint8_t)xl_meme_step(XL_NMEME - 1u, 1);
                xl.zine = 0;
            }
        } else if (xl.lock) {                        /* the next one, and what it does: on the beat */
            xl.meme = (uint8_t)xl_meme_step(xl.meme, s);
            xl_lock(1);
            xl_strip(XL_MFX[XL_MEME_FX[xl.meme]].name, "LOCKED", 255);
        } else if (xl.zine) {
            xl.meme = (uint8_t)xl_meme_step(xl.meme, s);
            xl.zine = 1;
            xl.zine_t = now;
        } else if (xl_doom && !xl_front) {           /* swiped: another riff */
            static const char *const S[3][2] = {{"NEXT POST", "ALSO BAD"}, {"NEXT REEL", "FR FR"}, {"NEXT LISTING", "600 QUID"}};
            xl_swipe++;
            xl_wake();
            xl_strip(S[xl_ed % 3u][0], S[xl_ed % 3u][1], 255);
        } else {                                     /* the next kind's first sound (or back) */
            uint32_t i = xl.pick, on = s > 0 ? 1u : XL_NSND - 1u;
            do
                i = (i + on) % XL_NSND;
            while (xl_group(i) == xl_group(xl.pick) || !xl_ok(i));
            if (s < 0) {
                while (i && xl_group(i - 1u) == xl_group(i))
                    i--;
                while (!xl_ok(i))
                    i++;
            }
            xl_choose(i);
        }
        touched = 1;
    }
    if (xl.pick != xl_cur() && now - xl.pick_t >= 120u)
        xl_load(xl.pick);
    /* the zine */
    if (XL_BTN(B_HOME)) {
        if (xl.lock) {
            xl_lock(0);
            xl_strip("MEME", "UNLOCKED", 255);
        } else if (xl.zine) {
            xl_lock(1);
            xl_strip(XL_MFX[XL_MEME_FX[xl.meme]].name, "LOCKED", 255);
        } else {
            xl.zine = 1;
            xl_strip("HOME AGAIN", "LOCKS IT", 255);
        }
        xl.zine_t = now;
    } else if (touched && !(xl.zine == 1u && xl.zine_t == now)) {
        xl.zine = 0;
    }
    if (touched)
        xl.touch_t = now;
    if (!xl.zine && !xl.lock && !xl.grass && !xl_doom && !xl_mon && now - xl.touch_t >= 45000u) {
        xl.zine = 2;
        xl.zine_t = now;
    }
    if (xl.zine == 2u && now - xl.zine_t >= 8000u) {
        xl.meme = (uint8_t)xl_meme_step(xl.meme, 1);
        xl.zine_t = now;
    }
    if (now - xl.aura_t >= 250u) {                   /* aura farms itself while something is held, faster with VIBES */
        static uint32_t posts;
        xl.aura_t = now;
        if (xl.latch || xl_beat || xl_lp > 1u || (!xl.hold && notes))
            xl.aura += 1u + (uint32_t)xl.kv[3] / 10u;
        xl.aura += xl_doom_n - posts;
        posts = xl_doom_n;
    }
    xl_feed_out();
    xl_arp_out();
    xl_keys();
}

/* the idle glow of the buttons (and of the keys picked in the studio's MENU > LIGHTS), under what is lit; dark once
 * TOUCH GRASS has gone to sleep */
UI_SMALL static void xl_glow(void)
{
    uint8_t bl[FM1_NCOL] = {0};
    uint32_t k, c, keys = lights_keys_mask();
    static uint8_t ready;
    if (!ready) {
        led_pos_init();
        ready = 1;
    }
    if (lights_lvl && (xl.grass || xl_fade)) {
        for (k = 0; k < NB; k++)
            led_put(bl, panel.btn[k], 1);
        for (k = 0; k < 27u; k++)
            led_put(bl, 14u + k, (int)(keys >> k & 1u));
    }
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led_dim[c] = 0;                          /* (the studio's landmarks) */
        fm1_led_bg[c] = bl[c];                       /* (fm1_input.h: what is lit stays lit) */
    }
    fm1_led_bg_ns = LIGHTS_NS[lights_lvl % LIGHTS_N];
}

UI_SMALL static void xl_leds(void)
{
    uint32_t k;
    if (!xl_on) {
        ui_leds();
        return;
    }
    xl_glow();
    for (k = 0; k < 27u; k++)
        if (xl_steps) {                              /* the hits; the one playing blinks out, a rest lights up */
            uint32_t w = lane_of_key(k), q = xl.page * 16u + w, on = (xl_grid[xl_kit][xl_lane][0] | xl_grid[xl_kit][xl_lane][1]) >> (q & 31u) & 1u;
            fm1_led_key(14u + k, key_of_lane(w) == k && q < XL_KIT[xl_kit].len && on != (xl_beat && xl_step == q));
        } else if (xl_front) {                       /* each sound lights its white key when it is hit */
            uint32_t l = lane_of_key(k);
            fm1_led_key(14u + k, (fm1_in.notes >> k & 1u) || (key_of_lane(l) == k && xl_pad_ms[l] && fm1_ms - xl_pad_ms[l] < 90u));
        } else {
            fm1_led_key(14u + k, (xl_held() >> k & 1u) != 0u);
        }
    for (k = 0; k < NB; k++)
        panel_led(k, k == B_SEQ ? (xl_front ? xl_steps : xl_doom) : k == B_FX ? xl.frozen : k == B_SCL ? (xl_front ? xl_roll : xl.hold) : k == B_ENV ? xl_beat : k == B_LFO ? xl_phills || xl.ped || xl_mon : k == B_HOME ? (xl.lock ? !xl_beat || (xl_step & 3u) < 2u : xl.zine != 0u) :
                     k == B_REC ? (xl.grass ? fm1_ms >> 9 & 1u : xl_lp == 1u ? fm1_ms >> 7 & 1u : xl_lp == 3u ? lp.pos > lp.len >> 3 : xl_lp != 0u) : k == B_ARP ? xl_arp != 0u : k == B_SAVE ? xl_rot != 0u :
                     k == B_PLAY ? song.playing || (xl_front && xl_beat) : 0);
}

/* ---- the screen */
static uint8_t xl_bits_px[7200] __attribute__((section(".pool")));
static const xl_art_t *xl_art_now;
UI_SMALL static const uint8_t *xl_art(const xl_art_t *a)
{
    if (a != xl_art_now) {
        xl_art_now = a;
        xl_unpack(xl_bits_px, a->z, a->w, a->h);
    }
    return xl_bits_px;
}
static void cv_art(const xl_art_t *a, int32_t x, int32_t y, uint16_t c)
{
    const uint8_t *b = xl_art(a);
    int32_t i, j;
    for (j = 0; j < a->h; j++) {
        uint32_t p = (uint32_t)j * a->w;
        if (y + j + cv_oy < 0 || y + j + cv_oy >= (int32_t)cv_h)
            continue;
        for (i = 0; i < a->w; i++, p++)
            if (b[p >> 3] >> (p & 7u) & 1u)
                cv_pset(x + i, y + j, c);
    }
}
UI_SMALL static void cv_mid(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text(120 - text_w(f, s) / 2, y, f, s, c); }

#include "xl_screens.c"

UI_SMALL static void xl_picture(const xl_art_t *a, uint16_t ink, uint16_t paper)   /* a page of the zine, a splash */
{
    int32_t y;
    for (y = 0; y < 240; y += 120) {
        cv_begin(240, 120, paper);
        cv_oy = -y;
        cv_art(a, 0, 0, ink);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y);
    }
}
UI_SMALL static void xl_strip_draw(void)
{
    cv_begin(240, 28, 0);
    cv_rect(0, 0, 240, 1, ED->dim);
    cv_text(8, 7, &FONT_S, xl.strip, ED->acc);
    if (xl.bar < 255u) {
        cv_rect(76, 12, 100, 6, ED->dim);
        cv_rect(76, 12, xl.bar, 6, ED->acc);
    }
    cv_text(232 - text_w(&FONT_S, xl.strip_v), 7, &FONT_S, xl.strip_v, XL_BONE);
    cv_blit(0, 212);
}
UI_SMALL static void xl_splash(void)                           /* power-on */
{
    xl_picture(&XL_SPLASH[0], ED->acc, 0);
}

UI_SMALL static void xl_draw(void)
{
    static uint32_t shown = ~0u, born, last, strip_at;
    static uint8_t strip;
    static xl_view_t v;
    uint32_t id, k, now = fm1_ms, y0, y1, y, h;
    int full = 0, st;
    if (!xl_on) {
        ui_draw();
        return;
    }
    if (xl_redraw) {
        xl_redraw = 0;
        shown = ~0u;
    }
    /* what to show */
    if (now < xl.meet_until && xl.meet_until - now > 2500u)
        id = 201;                                    /* GOOD RUINS calls a meeting */
    else if (now < xl.meet_until)
        id = XL_S_MEETING;
    else if (now < xl.egg_until)
        id = xl.egg == 2u ? (uint32_t)XL_S_LULL : xl.egg == 3u ? (uint32_t)XL_S_UNC : (uint32_t)XL_S_EGG;
    else if (now < xl.ped_until)
        id = XL_S_BOARD;
    else if (now < xl.rot_until)
        id = XL_S_ROT;
    else if (xl.zine || (xl.lock && !xl_steps))
        id = 100u + xl.meme;
    else if (xl.grass)
        id = XL_S_GRASS;
    else if (xl_steps)
        id = XL_S_STEPS;
    else if (xl_mon)
        id = XL_S_BABY;
    else if (xl_doom)
        id = XL_S_DOOM;
    else
        id = xl_front ? (uint32_t)XL_S_BEAT : xl_phills ? (uint32_t)XL_S_PHILLS : xl_kind(xl.on);
    if (id >= 100u) {
        st = id < 200u && now < xl.strip_until;
        if (id != shown || (strip && !st)) {
            id == 201u ? xl_picture(&XL_SPLASH[1], XL_BONE, 0) : xl_picture(&XL_MEME[id - 100u], 0, xl.lock ? ED->acc : XL_BONE);
            strip = 0;
        }
        if (st && (!strip || strip_at != xl.strip_until)) {
            xl_strip_draw();
            strip_at = xl.strip_until;
        }
        strip = (uint8_t)st;
        shown = id;
        return;
    }
    st = now < xl.strip_until && id != XL_S_EGG && id != XL_S_LULL && id != XL_S_UNC && id != XL_S_MEETING;
    if (id != shown || (strip && !st))
        full = 1;
    if (id != shown)
        born = now;
    if (st && (!strip || strip_at != xl.strip_until)) {
        xl_strip_draw();
        strip_at = xl.strip_until;
    }
    strip = (uint8_t)st;
    if (!full && now - last < XL_SCREEN[id].ms)
        return;
    last = now;
    shown = id;
    y0 = full ? 0u : XL_SCREEN[id].y0;
    y1 = full ? 240u : XL_SCREEN[id].y1;
    if (st && y1 > 212u)
        y1 = 212u;
    /* the view */
    v.ms = now;
    v.t = now - born;
    v.full = (uint8_t)full;
    v.ed = ED;
    v.edition = xl_ed;
    v.acc = ED->acc;
    v.dim = ED->dim;
    v.ink = XL_BONE;
    v.sound = xl_name(xl_cur());
    v.kind = xl_kind_name(xl_cur());
    v.recording = (uint8_t)(xl_is_drone() && !xl_front);
    v.knob[0] = (uint8_t)(xl.kv[0] * 99 / 40);
    for (k = 1; k < 4u; k++)
        v.knob[k] = (uint8_t)xl.kv[k];
    v.space = (uint8_t)(xl.space * 99u / (FX_NSPACE - 1u));
    v.hold = xl.hold;
    v.frozen = xl.frozen;
    v.doom = xl_doom;
    for (k = 0; k < 6u; k++)
        v.crowd[k] = (uint8_t)(k < 4u && xl_is_drone() ? xl_v[k].amp >> 17 : trk[0].v[xl_is_drone() ? k - 4u : k].active ? trk[0].v[xl_is_drone() ? k - 4u : k].env_out >> 8 : 0);
    v.ped = xl.ped;
    v.beat = xl_beat;
    v.step = xl_step;
    v.nstep = XL_KIT[xl_kit].len;
    v.grid = (const volatile uint32_t (*)[2])xl_grid[xl_kit];
    v.lane = xl_lane;
    v.page = xl.page;
    v.lname = LANE_NAME[xl_lane];
    for (k = 0; k < DRUM_LANES; k++) {
        uint32_t ago = now - xl_pad_ms[k];
        v.pad[k] = (uint8_t)(xl_pad_ms[k] && ago < 255u ? 255u - ago : 0u);
    }
    v.nnote = 0;
    for (k = 0; k < 27u; k++) {
        uint8_t c[4];
        uint32_t i, n = xl_held() >> k & 1u ? xl_notes(k, c) : 0u;
        for (i = 0; i < n && v.nnote < 8u; i++)
            v.note[v.nnote++] = c[i];
    }
    v.chord = xl_chord && xl_count(xl_held()) == 1u ? XL_CHORDS[xl_chord] : 0;
    v.level = (uint8_t)(xl_level >> 7);
    for (k = 0; k < 256u; k++)
        main_scratch.snap[k] = scope_buf[(scope_w - 256u + k) & (SCOPE_N - 1u)];
    v.wave = main_scratch.snap;
    v.aura = xl.aura;
    v.posts = xl_doom_n;
    v.mood = xl_mood;
    v.batt = xl_batt;
    v.post = xl_doom_note;
    v.left = xl.grass && now - xl.grass_t < XL_GRASS_MS ? XL_GRASS_MS - (now - xl.grass_t) : 0u;
    v.word = xl.word ? xl.word : "";
    if (xl_rot)
        v.rot = XL_MFX[xl_rot - 1u].name;
    v.seed = xl.seed;
    v.drop = xl_mon_drop;
    v.band = 0;
    for (y = y0; y < y1; y += h) {
        h = y1 - y > 120u ? 120u : y1 - y;
        cv_begin(240, h, 0);
        cv_oy = -(int32_t)y;
        XL_SCREEN[id].draw(&v);
        cv_oy = 0;
        cv_blit(0, y);
        v.band++;
    }
}

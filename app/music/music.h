/* SPDX-License-Identifier: GPL-3.0-only */
/* The yarn: where it flies, when it lands, which note that is. Whole numbers only, so the browser and the FM-1 always
 * agree, and it knows nothing of the screen or the sound.
 *
 * A flight is planned when a ball leaves a surface: first how many sixteenths it takes, then the arc that fits. So a
 * landing is always on the beat, and what is seen and heard is the same moment. Which way a ball goes is a hash of the
 * seed, the place in the two-bar phrase and the ball. The same place in the phrase makes the same choice, so patterns
 * settle into loops by themselves, and changing one place's salt varies them a little. */
#pragma once
#include <stdint.h>

#define MUS_TICKS 24                     /* a sixteenth */
#define MUS_STEPS 32                     /* the phrase: two bars of sixteenths */
#define MUS_BALLS 6
#define MUS_NOTES 2                      /* new notes at once, at most */
#define MUS_EVENTS 8

enum { SURF_FLOOR, SURF_LEFT, SURF_RIGHT, SURF_SILL, NSURF };
enum { CAT_G, CAT_PANCAKE, CAT_ZED, NCATS };
enum { MOOD_MOODY, MOOD_MIDNIGHT, MOOD_SPOOKY, NMOODS };

typedef struct { int16_t x0, x1, y, lift; } surf_t;      /* where yarn can land, and how many scale steps up it plays */
extern const surf_t MUS_SURF[NSURF];

typedef struct {
    int16_t x0, y0, x1, y1, arc;         /* pixels; arc: how far above the straight line the middle is */
    uint32_t t0;                         /* ticks */
    uint16_t dur;                        /* 0: lying still at x1, y1 */
    uint8_t live, surf, energy, degree;  /* degree: its key, 0..15 */
    int8_t twist;                        /* Zed knocked it this many scale steps off */
    uint32_t hit_t;                      /* when it last landed */
} mball_t;

enum { EV_NOTE, EV_BASS, EV_BEAT };
typedef struct { uint8_t kind, note, vel, pan; } mevent_t;   /* pan 0..127, 64 the middle */

typedef struct {
    uint32_t now, seed, rng;             /* now: ticks since the start */
    uint8_t salt[MUS_STEPS];
    mball_t ball[MUS_BALLS];
    uint32_t cat_t[NCATS];               /* when each cat last moved */
    uint8_t next, zoom, mood, root, playing, chord, quiet;
    int8_t octave;
    uint32_t step_t;                     /* the step the note count is for */
    uint8_t step_notes, step_note[MUS_NOTES];
    mevent_t ev[MUS_EVENTS];             /* what happened since the caller last emptied it */
    uint8_t nev;
} music_t;

void music_init(music_t *m, uint32_t seed);
void music_seed(music_t *m, uint32_t seed);      /* a new pattern: new yarn, the same room */
void music_drop(music_t *m, uint32_t degree);    /* a white key: sounds now, lands on the beat */
void music_tick(music_t *m);
void music_place(const mball_t *b, uint32_t now, int32_t *x, int32_t *y);
uint32_t music_note(const music_t *m, int32_t degree);   /* a MIDI note, always in the mood */
int music_in_mood(const music_t *m, uint32_t note);

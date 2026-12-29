/* SPDX-License-Identifier: GPL-3.0-only */
/* The music: a two-bar hook, knitted from a seed, and what the household does to it. Whole numbers only, so the browser
 * and the FM-1 always agree, and it knows nothing of the screen or the sound.
 *
 * Every step of the phrase has a stitch with a rank. ZOOMIES decides how many of them play: at 0 only the bones of the
 * hook, further up its ghosts too. Pancake plays the hook, Zed adds sparkles above it and bats stitches out of place, G
 * has the bass and Mr. Pickles, asleep, the chords. Yarn the player drops bounces, and stays in the loop for a while. */
#pragma once
#include <stdint.h>

#define MUS_TICKS 24                     /* a sixteenth */
#define MUS_STEPS 32                     /* the phrase: two bars of sixteenths */
#define MUS_EVENTS 16
#define MUS_BOUNCES 4
#define MUS_KEEP 4                       /* dropped yarn stays this many times round */

enum { MOOD_MOODY, MOOD_MIDNIGHT, MOOD_SPOOKY, MOOD_SUNNY, NMOODS };
enum { FEEL_DRIVE, FEEL_SLOW, FEEL_JAGGED, FEEL_GENTLE, NFEELS };       /* the hook's rhythms */
enum { BASS_HOLD, BASS_OFFBEAT, BASS_PULSE, BASS_LOPE, NBASSES };

typedef struct { int8_t deg; uint8_t rank, vel; } stitch_t;     /* rank 255: nothing here */
typedef struct { uint8_t live, deg, vel, hop; uint32_t from, to; } bounce_t;    /* steps */

enum { EV_NOTE, EV_SPARK, EV_BASS, EV_CHORD, EV_BEAT };
typedef struct { uint8_t kind, note, vel, arg; } mevent_t;      /* arg: pan 0..127; a bass note's sixteenths; which chord note */

typedef struct {
    uint32_t now, seed, rng;             /* now: ticks since the start */
    stitch_t hook[MUS_STEPS], spark[MUS_STEPS];
    int8_t home[MUS_STEPS];              /* the hook before Zed got to it */
    uint8_t drop[MUS_STEPS], keep[MUS_STEPS];    /* dropped yarn's key, and how many times round it has left */
    uint32_t hit_t[MUS_STEPS];           /* when each stitch last sounded */
    bounce_t bounce[MUS_BOUNCES];
    uint32_t bat_t, chord_t, lit_t;      /* Zed's last swat; G's last move; the last note */
    uint8_t bat, lit;                    /* the stitch she hit; the last note's key */
    uint8_t zoom, mood, root, swing, playing, caught, feel, bass, chord, next;
    int8_t octave;
    mevent_t ev[MUS_EVENTS];             /* what happened since the caller last emptied it */
    uint8_t nev;
} music_t;

void music_init(music_t *m, uint32_t seed);
void music_seed(music_t *m, uint32_t seed);      /* a new hook, knitted in the feel it has now */
void music_drop(music_t *m, uint32_t key);       /* a white key: sounds now, bounces on the beat, joins the loop */
void music_tick(music_t *m);
int music_plays(const music_t *m, const stitch_t *s);    /* with ZOOMIES where it is */
int32_t music_degree(const music_t *m, uint32_t step);   /* the hook's note there, eased off a clash with the bass */
uint32_t music_note(const music_t *m, int32_t degree);   /* a MIDI note, always in the mood */
int music_in_mood(const music_t *m, uint32_t note);
uint32_t music_bass(const music_t *m);           /* the chord's root, a MIDI note */

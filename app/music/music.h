/* SPDX-License-Identifier: GPL-3.0-only */
/* The music: a two-bar hook, knitted from a seed, and what the household does to it. Whole numbers only, so the browser
 * and the FM-1 always agree, and it knows nothing of the screen or the sound.
 *
 * Every step of the phrase has a stitch with a rank. ZOOMIES decides how many of them play: at 0 only the bones of the
 * hook, further up its ghosts too. Pancake plays the hook, Zed adds sparkles above it and puts back what the boys knock out of place, G
 * has the bass and Mr. Pickles, asleep, the chords. Yarn the player drops bounces, and stays in the loop for a while. */
#pragma once
#include <stdint.h>

#define MUS_TICKS 24                     /* a sixteenth */
#define MUS_STEPS 32                     /* the phrase: two bars of sixteenths */
#define MUS_EVENTS 16
#define MUS_BOUNCES 4
#define MUS_KEEP 4                       /* dropped yarn stays this many times round */
#define MUS_HEARD 8                      /* the most of what you threw that Pancake answers */
#define MUS_PAUSE 8                      /* steps of nothing from you, and it is his turn */

enum { MOOD_MOODY, MOOD_MIDNIGHT, MOOD_SPOOKY, MOOD_SUNNY, MOOD_COZY, NMOODS };
enum { FEEL_DRIVE, FEEL_SLOW, FEEL_JAGGED, FEEL_GENTLE, NFEELS };       /* the hook's rhythms */
enum { BASS_HOLD, BASS_OFFBEAT, BASS_PULSE, BASS_LOPE, NBASSES };

typedef struct { int8_t deg; uint8_t rank, vel; } stitch_t;     /* rank 255: nothing here */
typedef struct { uint8_t live, deg, vel, hop; uint32_t from, to; } bounce_t;    /* steps */
#include "band.h"

enum { EV_NOTE, EV_SPARK, EV_BASS, EV_CHORD, EV_BEAT, EV_RISE, EV_HUSH, EV_SLAM, EV_LIFT };
enum { WHO_PANCAKE, WHO_ZED, WHO_G, WHO_PICKLES };       /* who plays: a bit each in out and bed */
/* the mischief, 0..100 each: notes wander, notes jump an octave, notes stutter or go missing, and how long the hook is
 * before it starts over (100: all 32 steps; shorter, and it slides against the bass) */
enum { CH_TANGLE, CH_LEAP, CH_TRIP, CH_LEASH, NCHAOS };
enum { TOY_STUTTER = 1, TOY_REVERSE = 2, TOY_FAST = 4, TOY_UP = 8 };    /* while a key is held */
enum { CHARGE_NO, CHARGE_ASKED, CHARGE_BUILD, CHARGE_RUN };      /* Mr. Pickles: on the next bar he wakes, a bar later he is through */
#define MUS_SECTIONS 7
typedef struct { uint8_t kind, note, vel, arg; } mevent_t;      /* arg: pan 0..127; a bass note's sixteenths; which chord note */

/* The ways a tune is played: one bit for each thing the band has learned since v1.1.0-beta1 that changes how a creation sounds. A creation
 * keeps the bits it was made with, for good; none is as v1.1.0-beta1 played. What a bit does never changes once it is out: to do it
 * otherwise is another bit. docs/implementation/COMPATIBILITY.md */
#define WAY_THEME 1u                     /* the tune is developed in two parts of the song, and comes home */
#define WAY_LEAD 2u                      /* G leads into the next chord */
#define WAY_BREATH 4u                    /* the tune takes a breath at the end of its phrase */
#define WAY_CHORDS 8u                    /* smoother chords, and another third one every other time */
#define WAY_NIGHT 16u                    /* the night ends, and they wake up again with the tune as it was */
#define WAYS_KNOWN (WAY_THEME | WAY_LEAD | WAY_BREATH | WAY_CHORDS | WAY_NIGHT)  /* all this build can play: a creation with another is from a later one */
#define WAYS_NOW (WAY_THEME | WAY_LEAD | WAY_BREATH | WAY_CHORDS | WAY_NIGHT)    /* what a new tune gets */

/* Which engine plays a creation, for good, like its ways. The loop: one two-bar hook, WAY_* and all, as every release to 1.2.4-beta1 played. The band: band.h,
 * which has no ways. What an engine makes of a mind never changes once a build with it is out: that would be another engine */
enum { ENGINE_LOOP, ENGINE_BAND, NENGINES };
#define ENGINE_NOW ENGINE_BAND           /* what a new tune gets */

/* one time round, as it was heard: each stitch as it was when it sounded, not as the boys left it by the end. For catching it afterwards */
typedef struct {
    union { stitch_t hook[MUS_STEPS]; uint8_t mind[MIND_BYTES]; };       /* the band's: the whole phrase, as what it is worked out from */
    uint8_t drop[MUS_STEPS], keep[MUS_STEPS];
    uint32_t round, turn;                /* turn: which time round it was, counted from the start */
    uint8_t out, section, cheer, whole;  /* whole: from its first step to its last, with no drop in it and nothing opened over it */
} pass_t;
typedef struct { pass_t pass[2]; uint8_t at; volatile uint32_t done, since; } passes_t;  /* pass[at] is being played, the other is the last one;
                                                                 * done: how many have ended; since: how often another tune came */

typedef struct {
    passes_t *log;                       /* 0: nobody writes it down */
    uint32_t now, seed, rng;             /* now: ticks since the start */
    stitch_t hook[MUS_STEPS], spark[MUS_STEPS];
    stitch_t home[MUS_STEPS];            /* the hook as it should be, which Zed knows */
    uint8_t drop[MUS_STEPS], keep[MUS_STEPS];    /* dropped yarn's key, and how many times round it has left */
    uint32_t hit_t[MUS_STEPS];           /* when each stitch last sounded */
    bounce_t bounce[MUS_BOUNCES];
    uint32_t treat_t;                    /* Pancake was last given yarn, or got up */
    struct { uint32_t step; uint8_t key; } heard[MUS_HEARD];     /* what you threw since you last paused, for him to answer */
    uint8_t nheard;
    uint32_t reply, reply_step;          /* the steps of the loop where his last answer hangs, a bit each; when it starts */
    uint8_t fix;                         /* the stitch Zed last put back */
    uint32_t fix_t, bat_t, chord_t, lit_t;       /* when; the boys' last swat; G's last move; the last note */
    uint8_t bat, lit;                    /* the stitch she hit; the last note's key */
    uint8_t chaos[NCHAOS], toy, song, out, bed;  /* out: resting in this part of the song; bed: sent there by the player */
    uint8_t section, stir, surge, charge;        /* stir: ZOOMIES as it is now, with the song and Mr. Pickles on top */
    uint32_t toy_step, round, part_bar, charge_step, slam_t;
    uint8_t zoom, mood, root, swing, playing, caught, feel, bass, chord, next;
    int8_t octave;
    uint8_t ways;                        /* WAY_*: the tune's own, from when it was made */
    uint8_t held, held_out;              /* CATCH holds the part of the song too, and who rests in it */
    uint8_t cheer, cheer_next;           /* how they feel, 0..3 each, two bits a WHO_*; the next waits for a new round of chords */
    mevent_t ev[MUS_EVENTS];             /* what happened since the caller last emptied it */
    uint8_t nev;
    uint16_t ev_len[MUS_EVENTS];         /* how many ticks a note is meant to last. 0: as they always did (play.h) */
    /* the band's (ENGINE_BAND). hook, spark, home are then the two bars it is in; round counts phrases */
    uint8_t engine;
    uint32_t from;                       /* the step this phrase began */
    uint32_t turns;                      /* phrases since the start, whatever was opened or caught */
    mind_t mind;
    plan_t plan;
    page_t page;
    struct { mind_t mind; plan_t plan; page_t page; uint8_t ready; } nx;         /* thought out ahead, a piece at a time. ready: how many of those three */
    tune_t yours;                        /* what you threw, until the next phrase is planned */
    uint8_t shown, pad, stab;            /* which two bars are in page; the pad is sounding; steps until a short chord is let go */
} music_t;

/* what it takes to play a phrase again as it goes: kept in saves, boxes and undo. Not in it: what passes by itself (yarn still
 * in the air, held keys, Mr. Pickles on his way) and where in the bar it was. The sparkles and the chances (leaps, trips)
 * follow from seed and round, so a change to pick() or to knit()'s sparkles needs a way of its own (WAY_*) */
typedef struct {
    uint32_t seed, round;
    union { stitch_t hook[MUS_STEPS]; uint8_t mind[MIND_BYTES]; };       /* by engine */
    uint8_t drop[MUS_STEPS], keep[MUS_STEPS];
    uint8_t caught, held, song, bed, out, section, cheer, ways, engine;
} phrase_t;

_Static_assert(sizeof(stitch_t[MUS_STEPS]) == MIND_BYTES, "a mind takes the place of a loop");

void music_init(music_t *m, uint32_t seed);      /* (the loop, with no ways: who wants the band or ways says so, and seeds it again) */
void music_take(const music_t *m, phrase_t *to);
void music_put(music_t *m, const phrase_t *from);        /* time goes on; the hook as it comes is how it should be, from here on */
void music_pass(const music_t *m, const pass_t *p, phrase_t *to);        /* that time round, as a caught phrase for music_put */
void music_catch(music_t *m, uint32_t on);       /* hold the loop, and the part of the song it is in; or let both go on */
void music_song(music_t *m, uint32_t on);        /* asked for with a loop caught: the song arranges that loop */
void music_seed(music_t *m, uint32_t seed);      /* a new hook, knitted in the feel it has now */
void music_drop(music_t *m, uint32_t key);       /* a white key: sounds now, bounces on the beat, joins the loop. Two or more, then a
                                                  * pause, and Pancake throws them back: yarn like any other, so it is kept as yarn */
void music_tick(music_t *m);
void music_top(music_t *m);                      /* from the first bar */
void music_chord(music_t *m);                    /* the chord as it is, now: Mr. Pickles back in the middle of a bar */
void music_toy(music_t *m, uint32_t toys);       /* the ones held now */
void music_charge(music_t *m);
void music_call(music_t *m, uint32_t who);       /* to bed, or up again */
int music_awake(const music_t *m, uint32_t who);
uint32_t music_cheer(const music_t *m, uint32_t who);    /* 0 (as they always play) .. 3 */
uint32_t music_length(const music_t *m);         /* the hook's steps before it starts over */
uint32_t music_at(const music_t *m, uint32_t step);      /* which stitch that step plays */
stitch_t music_stitch(const music_t *m, uint32_t s);     /* that stitch as it goes this time round: the hook's, or what became of it */
int music_plays(const music_t *m, const stitch_t *s);    /* with ZOOMIES where it is */
int32_t music_degree(const music_t *m, uint32_t step);   /* the hook's note there, eased off a clash with the bass */
uint32_t music_note(const music_t *m, int32_t degree);   /* a MIDI note, always in the mood */
extern const uint8_t MUS_MOOD[NMOODS][5];        /* semitones */
int music_in_mood(const music_t *m, uint32_t note);
uint32_t music_bass(const music_t *m);           /* the chord's root, a MIDI note */

/* SPDX-License-Identifier: GPL-3.0-only */
/* The living band: engine 2. It thinks in phrases of eight bars, and remembers. docs/implementation/LIVING-BAND.md has the why.
 *
 *   mind_t   all that is remembered, as it was when this phrase began: four short tunes (subjects), what each of them is doing and for how
 *            long, where in the chapter it is. MIND_BYTES in a save. A phrase is worked out from this and nothing else, so it can be
 *            caught, kept, and played again exactly
 *   plan_t   the phrase: who has which tune in which bar, turned how, over which chords. From the mind, never kept
 *   page_t   two bars of it, step by step, for music.c to play. From the plan, never kept
 *
 * Whole numbers only. No loop here depends on the player. Every choice is a hash of the seed, what is being chosen, and where it is, so
 * nothing else that happens (a screen drawn, a key pressed) uses up its luck. Included by music.h, after stitch_t. */
#pragma once

#define BAND_BARS 8u                     /* a phrase */
#define BAND_PHRASE (BAND_BARS * 16u)    /* in steps */
#define TUNE_NOTES 8u
#define MIND_BYTES 96u                   /* as many as the 32 stitches of a loop take in a save: neither is ever there with the other */

typedef struct { uint8_t at, len, acc; int8_t deg; } tnote_t;    /* a step; steps; 0..3, how much it matters; steps of the mood from the register */
typedef struct { uint8_t n, span; tnote_t note[TUNE_NOTES]; } tune_t;    /* span: 16 or 32 steps. n 0: nobody has thought of it yet */

enum { SUBJ_HOME, SUBJ_OTHER, SUBJ_NEW, SUBJ_YOURS, NSUBJ };     /* the tune's own; its partner; this chapter's; made from what you threw */
/* what can change, one or two at a time, while the rest goes on: how the tune is told, the chords, G, Zed, Mr. Pickles, how high */
enum { DIM_FORM, DIM_CHORDS, DIM_BASS, DIM_ZED, DIM_DOG, DIM_REG, NDIM };
enum { G_PLAIN, G_TALK, G_LOCK, G_PEDAL, G_WALK, G_FEW, G_ROLL, NG };
enum { ZED_BELL, ZED_ECHO, ZED_LACE, ZED_COUNTER, ZED_TWIN, ZED_HUSH, ZED_TICK, ZED_RUN, ZED_DRIP, ZED_REPLY, ZED_PLUCK, NZED };
enum { DOG_FULL, DOG_SEVEN, DOG_OPEN, DOG_BREATHE, NDOG };
enum { CH_HOME, CH_AWAY, CH_TURNED, CH_WIDE, CH_CHAPTER, NCHORDS };
#define NFORMS 12u
/* how they play, by number: manners.h. The first four are FEEL_*. Never moved; a new one goes at the end */
enum { MANNER_BIG_ROOM = NFEELS, MANNER_BLACK_FUR, MANNER_RUST_CLAWS, MANNER_SUNBEAM, MANNER_3AM, MANNER_TOY_BOX, MANNER_RAINY_WINDOW, MANNER_LASER,
       MANNER_BIG_ROOM_2, MANNER_3AM_2, MANNER_SOFA, MANNER_SOFA_2, MANNERS };

typedef struct {
    tune_t subj[NSUBJ];
    uint8_t now[NDIM], age[NDIM];        /* what each is doing, and for how many phrases (to 15) */
    uint8_t lead, second;                /* SUBJ_* */
    uint8_t scene, left, sc, scenes, arc, was;   /* the part of the song (MUS_SECTIONS), phrases left of it, which one of how many this chapter; the one before */
    uint8_t away;                        /* chapters since the home tune led */
    uint8_t dep;                         /* how far from its tunes this phrase may stray, 0..100 */
    uint8_t crew, cheer;                 /* who was in bed, and how they felt, when it was planned */
    uint8_t told, drop, back, boost, song, fresh;        /* told: phrases since the lead was last heard plain; drop: he comes at the end of this one; back: the home tune
                                          * has just returned; boost: he has been; fresh: phrases for which yours is still news */
    int8_t voice[3];                     /* the pad's three notes when it began, from the key */
    uint8_t feel;                        /* the manner it was made in (manners.h). Caught and taken to another vibe, it is still this tune */
    uint16_t chapter;
} mind_t;

typedef struct {
    uint8_t subj[BAND_BARS], what[BAND_BARS];    /* what: OP_* << 4 | up << 2 | end */
    uint8_t chord[BAND_BARS];            /* 0 home .. 5: by what it does, not which it is, so it holds in every mood */
    int8_t voice[BAND_BARS][3];
    uint8_t unit;                        /* a slot is 16 or 32 steps */
    uint8_t in[4];                       /* from which two bars on each of them plays */
    uint8_t fin;                         /* the chapter lands here */
} plan_t;

typedef struct { int8_t semi; uint8_t vel, len; } low_t;         /* semitones from the key's low root; len 0: nothing */
typedef struct {
    stitch_t tune[32], spark[32];
    uint8_t len[32];                     /* the tune's: steps */
    low_t bass[32];
    uint8_t bat, fix;                    /* a step he plays otherwise than it was; one where the home tune is back. 255: none */
    uint8_t lift;                        /* the step where the pad lets go, 255: it doesn't */
    uint8_t mood, style;                 /* what it was worked out for */
    uint8_t led;                         /* the tune is in bass[]: G has it, and tune[] is what Pancake says to that */
} page_t;

typedef struct { uint8_t zoom, tangle, cheer, bed, song, feel; } asked_t;          /* the player's side of it, when a phrase is planned */

void band_new(mind_t *m, uint32_t seed, const asked_t *a);       /* a tune nobody has heard before, and its first phrase */
void band_next(mind_t *m, uint32_t seed, uint32_t phrase, const asked_t *a);     /* the one after. phrase: counted from 0, the new one's */
void band_part(mind_t *m, uint32_t seed, const asked_t *a);      /* only the part of the song moves on: for a loop you caught and gave to it */
void band_plan(const mind_t *m, uint32_t seed, uint32_t phrase, uint32_t mood, plan_t *p);
void band_page(const mind_t *m, const plan_t *p, uint32_t seed, uint32_t phrase, uint32_t page, uint32_t mood, uint32_t bass, page_t *g);
#ifdef PLAT_HOST
int32_t band_manner_wrong(void);         /* the first row of manners.h that makes no sense, or -1 */
#endif
uint32_t band_out(const mind_t *m, uint32_t bed);        /* who rests in this part, a bit a WHO_*. Never so many that nobody is left */
int32_t band_lift(const mind_t *m);
/* how it is played, by style: a vibe's BASS_* with the first living band, a manner since. style is what band_page is given as bass */
uint32_t band_held(uint32_t style);      /* G's notes are long ones */
uint32_t band_front(uint32_t style);     /* the tune is G's */
uint32_t band_whole(uint32_t style);     /* where the tune is G's, it is played as it was written: no note of it goes up an octave by itself */
uint32_t band_comp(uint32_t style, uint32_t dog, uint32_t *len);         /* where in the bar Mr. Pickles plays his chord, for how many steps. 0: he holds it */
uint32_t band_ticks(uint32_t style, uint32_t who, uint32_t len);         /* how long a note of theirs is, that has so many steps to itself. 0: as it says */
int32_t band_root(uint32_t mood, uint32_t chord);        /* semitones above the key */
int band_in_scale(uint32_t mood, int32_t semi);          /* the seven notes the bass and the chords have: the mood's five among them */
int band_yours(tune_t *t, const uint32_t *step, const uint8_t *key, uint32_t n);         /* what you threw, as a tune. 0: it isn't one */
int band_score(const tune_t *t);                         /* how much there is to hold on to. For choosing between a few, not a judgment */
void band_make(tune_t *t, uint32_t luck, uint32_t feel, uint32_t tries);
void band_pack(const mind_t *m, uint8_t *to);            /* MIND_BYTES */
int band_unpack(const uint8_t *from, mind_t *m);         /* 0: it makes no sense */

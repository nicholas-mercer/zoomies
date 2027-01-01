/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound: six notes of three kinds of voice, G's bass, Mr. Pickles' warm chord, and the effects. docs/PLAN.md, section 7.
 * snd_set, snd_scope: main loop. The rest: the audio interrupt. What each call promises, and how another voice would keep it: docs/design-by-playing/SOUND.md.
 * What the knobs are: params.h. */
#pragma once
#include <stdint.h>
#include "feel.h"
#include "../trial.h"

/* the controls, four to a page, each 0..1. The first four are macros: they push the others around */
enum {
    P_BRIGHT, P_FUZZY, P_BOUNCY, P_DREAMY,
    P_SHAPE, P_WIDE, P_METAL, P_CHONK,
    P_GROWL, P_GRIT, P_AIR, P_SQUELCH,
    P_SOFT, P_LENGTH, P_TAIL, P_SNAP,
    P_SPEED, P_AMOUNT, P_WHERE, P_SWIRL,
    P_ECHO, P_GAP, P_ROOMY, P_PUMP,
    P_PANCAKE, P_ZED, P_G, P_PICKLES,    /* how loud each of them is */
    P_TANGLE, P_LEAP, P_TRIP, P_LEASH,   /* the mischief: the music's (music/music.h), not the sound's */
    NPARAM
};
#define SND_SUB 32u                      /* frames between looks at the controls */
#define SND_SCOPE 256u
#define SND_VOICES 6u                     /* notes at once, Pancake's and Zed's. The bass has one of its own, the chord three */

/* What a note is made of before the fold, the filter and the loudness, which are the same for all (docs/sonic-character/SOUND.md):
 * a wave, as it always was; a string, struck and left to ring, or kept going by breath; a throat, sines that bend each other, and a mouth */
enum { MADE_WAVE, MADE_STRING, MADE_THROAT, NMADE };
#define MADE_LEAST MADE_WAVE
typedef struct {
    uint8_t kind;
    float stiff;                         /* a string: METAL at least, 0 gut .. 1 a bell. A throat: how far it bends with SHAPE at nothing */
    float dull;                          /* a string: how soon its top is gone, 0 steel .. 1 felt. A throat: how far its mouth closes as the note goes */
    float breath;                        /* a string: 0 struck and left alone .. 1 kept going while the note lasts */
    float loud;                          /* against the wave that was there, so that who leads doesn't change. 0: 1 */
} made_t;

typedef struct {
    float cutoff;                        /* the filter with BRIGHT in the middle, Hz */
    float trim;                          /* this vibe's loudness against the others */
    float bass_saw;                      /* the bass: 0 a sine .. 1 a saw */
    /* From here on, what a vibe is made of that no knob shows: the knobs move around it. SND_AS_BEFORE is what everything had until 1.2.4-beta1.
     * Each is read once in SND_SUB frames, so none of it costs a sample anything */
    struct {
        float hold;                      /* 0 it dies away from the start, as a string does .. 1 it stays while the note lasts, as breath does. LENGTH, TAIL and SOFT still say how */
        float cut;                       /* 0 the end of a note is not heard .. 1 it stops there (TAIL says how fast) */
        float bell;                      /* METAL's second sine: this many times the note. Whole numbers are in tune */
    } lead;
    struct {
        float bell, metal, shape;        /* Zed's: her own bell; how much of it at least; SHAPE, but this much further on (-1 .. 1) */
        float open, length;              /* octaves her filter is above Pancake's; her length, in powers of two of his */
    } spark;
    struct {
        float cut, reso;                 /* Mr. Pickles: the filter, Hz; 0.3 sings .. 1.5 doesn't */
        float cross;                     /* his two saws a note, in each ear: 0.35 warm and wide .. -1 hollow, as a reed or an old string machine */
        float under, over;               /* how far those two are from the note: 1 is on it */
        float in, out;                   /* how much of the way he goes in a sample: 0.00006 swells for a second or so, 0.004 is there at once */
        float breath;                    /* octaves the filter moves by itself, slowly */
        float touch;                     /* octaves it opens when he is struck hard, and closes again */
    } chord;
    struct {
        float open, pluck;               /* G: octaves on his filter all the time; and more as he plucks */
        float stay, fall;                /* how loud he stays; and how much louder he starts */
        float slide;                     /* how much of the way to his next note in a sample */
    } bass;
    float dark;                          /* the room's walls: 0.2 curtains .. 0.8 tiles */
    /* G with a voice. All 0 until the third look: then he is the one oscillator he always was. With body there are two saws, driven, over a clean low
     * sine: what a small speaker can play of him is made by the driving, and the low end stays one steady note under it */
    struct {
        float body;                      /* how much of him is above the low sine: 0 none, and none of the rest .. 1 */
        float twin;                      /* how far apart the two are, a part of the note: 0.004 leans, 0.012 growls */
        float drive;                     /* how hard they are pushed, before FUZZY has its say */
        float talk;                      /* octaves his mouth opens while a note is held, slowly: a short one never gets there */
        float scoop;                     /* semitones below, where a note that isn't tied to the last begins */
        float room;                      /* how much of the body (never the low sine) goes out into the echoes and the room */
        float string;                    /* 0 the body is two saws .. 1 it is a string that he plucks */
        float loud;                      /* times as loud; 0: as he comes */
    } voice;
    float deep;                          /* octaves DIVE goes down. 0: the usual 4.2, too far for one that is dark already */
    made_t pancake, zed;                 /* what each of them is made of. 0: a wave */
#if FEEL_ANY
    feel_t feel;                         /* (feel.h) */
#endif
} snd_vibe_t;
#define SND_AS_BEFORE {0.0f, 0.0f, 3.0f}, {3.0f, 0.35f, 0.0f, 1.0f, 0.0f}, {520.0f, 1.3f, 0.35f, 0.9972f, 1.0028f, 0.00006f, 0.0003f, 0.35f, 0.0f}, {0.0f, 0.0f, 0.65f, 0.35f, 0.002f}, 0.5f, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, 0.0f, {0, 0.0f, 0.0f, 0.0f, 0.0f}, {0, 0.0f, 0.0f, 0.0f, 0.0f} SND_AS_BEFORE_FEEL
#if FEEL_ANY
#define SND_AS_BEFORE_FEEL , {1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.0f}
#else
#define SND_AS_BEFORE_FEEL
#endif

void snd_init(void);
void snd_vibe(const snd_vibe_t *v);
void snd_set(uint32_t p, float v);
void snd_tempo(uint32_t bpm10);
void snd_note(uint32_t note, float vel, float pan, int spark, float secs);       /* pan 0..1; spark: one of Zed's; secs: how long it is meant to last */
void snd_bass(uint32_t note, float vel, float secs);
void snd_chord(uint32_t which, uint32_t note, float vel);        /* vel: 90 of 127 is as loud as they always were */
void snd_rest(void);                     /* everybody lets go: no gate is open after this. What fades, fades as TAIL says */
void snd_bass_off(void);
void snd_chord_off(void);
void snd_beat(void);                     /* a beat starts: PUMP ducks */
void snd_rise(float secs);               /* the drop: noise climbing, .. */
void snd_hush(void);                     /* .. everything cut but its echoes, .. */
void snd_slam(uint32_t note);            /* .. and a boom on the bass's note */
/* What a hand leans on for a moment, over the settings and never in them: nothing here is read back into a knob, a save or undo, so letting go is always back to
 * where the knobs are by then. v: 0 let go .. 1 as far as it goes. It glides there, and back */
enum { LEAN_WOBBLE, LEAN_SHINE, LEAN_BLOOM, LEAN_PUMP, NLEANS };
void snd_lean(uint32_t what, float v);   /* main loop */
#if TRIAL_PUNCH                           /* (sound/punch.h: in time, BLOOM's keys are CHOP's and PUMP's are SNAG's) */
#define SND_TIMED 15u
#else
#define SND_TIMED (1u << LEAN_WOBBLE | 1u << LEAN_SHINE)
#endif
void snd_timed(uint32_t mask);           /* main loop: which of them go with the music instead (timed.h): SND_TIMED, or 0, as it begins. Let go of them all first */
void snd_where(uint32_t tick, float part, int playing);  /* .. and where the music is, before each snd_render: play.h */
float snd_leaning(uint32_t what);        /* how far it is by now */
void snd_dive(int on);                   /* main loop: under water while it is held */
void snd_silence(void);
void snd_voices(uint32_t n);             /* at most this many notes at once, 2..6 */
void snd_render(int32_t *lr, uint32_t n, float gain);    /* n: SND_SUB at most */

float snd_wave(float turn, float shape);                 /* one turn of what Pancake is made of here, for the screen */
float snd_curl(float x, float growl, float grit);        /* and what GROWL and GRIT do to it */
#ifdef PLAT_HOST
float snd_limiting(void);                /* 1: the limiter leaves it alone .. 0 */
/* for tests and tools/lab: how it is inside. gate: seconds until it lets go, 0 or less: it has. (The chord: how far it is open; it has no length) */
typedef struct { float note, level, gate, rise; } snd_gate_t;
typedef struct { snd_gate_t voice[SND_VOICES], bass, chord; float limit; uint32_t rescued; } snd_probe_t;        /* rescued: how often a sum went wrong and it began again from silence */
void snd_probe(snd_probe_t *to);
#endif
void snd_scope(int8_t *out);             /* the last SND_SCOPE points of the sound, -127..127, every other frame */

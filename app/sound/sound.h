/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound: six notes of one deep voice, G's bass, Mr. Pickles' warm chord, and the effects. docs/PLAN.md, section 7.
 * snd_set, snd_vibe, snd_scope: main loop. The rest: the audio interrupt. */
#pragma once
#include <stdint.h>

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

typedef struct {
    float cutoff;                        /* the filter with BRIGHT in the middle, Hz */
    float trim;                          /* this vibe's loudness against the others */
    float bass_saw;                      /* the bass: 0 a sine .. 1 a saw */
} snd_vibe_t;

void snd_init(void);
void snd_vibe(const snd_vibe_t *v);
void snd_set(uint32_t p, float v);
void snd_tempo(uint32_t bpm10);
void snd_note(uint32_t note, float vel, float pan, int spark);       /* pan 0..1; spark: one of Zed's */
void snd_bass(uint32_t note, float vel, float secs);
void snd_chord(uint32_t which, uint32_t note);
void snd_rest(void);                     /* the bass and the chord let go */
void snd_bass_off(void);
void snd_chord_off(void);
void snd_beat(void);                     /* a beat starts: PUMP ducks */
void snd_rise(float secs);               /* the drop: noise climbing, .. */
void snd_hush(void);                     /* .. everything cut but its echoes, .. */
void snd_slam(uint32_t note);            /* .. and a boom on the bass's note */
void snd_dive(int on);                   /* main loop: under water while it is held */
void snd_silence(void);
void snd_voices(uint32_t n);             /* at most this many notes at once, 2..6 */
void snd_render(int32_t *lr, uint32_t n, float gain);    /* n: SND_SUB at most */

float snd_wave(float turn, float shape);                 /* the plain wave, for the screen */
float snd_curl(float x, float growl, float grit);        /* and what GROWL and GRIT do to it */
void snd_scope(int8_t *out);             /* the last SND_SCOPE points of the sound, -127..127, every other frame */

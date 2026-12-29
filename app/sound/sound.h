/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound: up to six notes of one deep voice, G's bass, and the effects. docs/PLAN.md, section 7.
 * snd_set, snd_vibe: main loop. The rest: the audio interrupt. */
#pragma once
#include <stdint.h>

/* the 24 controls, four to a page, each 0..1. The first four are macros: they push the others around */
enum {
    P_BRIGHT, P_FUZZY, P_BOUNCY, P_DREAMY,
    P_SHAPE, P_WIDE, P_METAL, P_UNDER,
    P_GROWL, P_GRIT, P_AIR, P_SQUELCH,
    P_SOFT, P_LENGTH, P_TAIL, P_SNAP,
    P_SPEED, P_AMOUNT, P_WHERE, P_SWIRL,
    P_ECHO, P_GAP, P_ROOMY, P_PUMP,
    NPARAM
};
#define SND_SUB 32u                      /* frames between looks at the controls */

typedef struct {
    float cutoff;                        /* the filter with BRIGHT in the middle, Hz */
    float trim;                          /* this vibe's loudness against the others */
    float bass_saw;                      /* the bass: 0 a sine .. 1 a saw */
} snd_vibe_t;

void snd_init(void);
void snd_vibe(const snd_vibe_t *v);
void snd_set(uint32_t p, float v);
void snd_tempo(uint32_t bpm10);
void snd_note(uint32_t note, float vel, float pan);      /* pan 0..1 */
void snd_bass(uint32_t note);
void snd_bass_off(void);
void snd_beat(void);                     /* a beat starts: PUMP ducks */
void snd_silence(void);
void snd_render(int32_t *lr, uint32_t n, float gain);    /* n: SND_SUB at most */

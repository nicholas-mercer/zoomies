/* SPDX-License-Identifier: GPL-3.0-only */
/* M0's stand-in voice: six soft plucks. M1 replaces it with the real one.
 * The main loop queues notes; the audio interrupt takes them. One writer, one reader, no lock. */
#pragma once
#include "fastmath.h"

#define PLUCK_VOICES 6u
#define NOTE_Q 16u                       /* a power of two */
#define FULL_SCALE 8300000.0f            /* just under 24-bit full scale */

typedef struct { float phase, inc, env, level; } pluck_t;
static pluck_t pluck[PLUCK_VOICES];
static volatile uint8_t note_q[NOTE_Q];
static volatile uint32_t note_w, note_r;
static float gain_now;

static void pluck_note(uint32_t note)    /* main loop */
{
    if (note_w - note_r >= NOTE_Q)
        return;
    note_q[note_w % NOTE_Q] = (uint8_t)note;
    note_w++;
}

static void pluck_start(uint32_t note)   /* audio interrupt: the quietest voice takes it */
{
    uint32_t i, best = 0;
    for (i = 1; i < PLUCK_VOICES; i++)
        if (pluck[i].env < pluck[best].env)
            best = i;
    pluck[best].inc = 440.0f * fm_exp2f((float)((int32_t)note - 69) / 12.0f) / 44100.0f;
    pluck[best].env = 1.0f;              /* level glides up to it, so a stolen voice does not click */
}

static void pluck_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    float gain = (float)master_q12 / 4096.0f * FULL_SCALE;
    uint32_t i, v;
    while (note_r != note_w) {
        pluck_start(note_q[note_r % NOTE_Q]);
        note_r++;
    }
    for (i = 0; i < n; i++) {
        float s = 0.0f;
        for (v = 0; v < PLUCK_VOICES; v++) {
            pluck_t *p = &pluck[v];
            float tri;
            p->env *= 0.99993f;                          /* about a third of a second to fall to 1/e */
            p->level += (p->env - p->level) * 0.008f;    /* about 3 ms to rise */
            p->phase += p->inc;
            if (p->phase >= 1.0f)
                p->phase -= 1.0f;
            tri = 4.0f * fm_fabsf(p->phase - 0.5f) - 1.0f;
            s += tri * p->level;
        }
        gain_now += (gain - gain_now) * 0.004f;          /* turning MASTER does not click */
        lr[2 * i] = lr[2 * i + 1] = (int32_t)(s * 0.16f * gain_now);   /* six at once stay under full scale */
    }
    for (v = 0; v < PLUCK_VOICES; v++) {
        pluck[v].env = fm_flush(pluck[v].env);
        pluck[v].level = fm_flush(pluck[v].level);
    }
}

static void pluck_silence(void)
{
    uint32_t v;
    note_r = note_w;
    for (v = 0; v < PLUCK_VOICES; v++)
        pluck[v].env = pluck[v].level = 0.0f;
}

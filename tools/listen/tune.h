/* SPDX-License-Identifier: GPL-3.0-only */
/* A tune to listen to or to count: a seed in a vibe, as app.c would have it. Only for this computer.
 * -DBASELINE: the same, for the build before this engine (26194ca, 1.3.0-beta1 as released), compiled in a checkout of its own: tools/listen/make.sh. So both are
 * played by the same program and written down in the same way. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "vibes.h"
#include "save/creation.h"
#define BAR (16u * MUS_TICKS)

#ifdef BASELINE
#define THE_PROFILE(v) profile(look_of(LOOK_NOW, v), v)
#define SHELF_AT(i) SHELF[LOOK_NOW][i]
#else
#define THE_PROFILE(v) profile(v)
#define SHELF_AT(i) SHELF[i]
#endif

static void tune_creation(creation_t *c, uint32_t seed, uint32_t vibe)
{
    const profile_t *v = THE_PROFILE(vibe);
    memset(c, 0, sizeof *c);
    c->vibe = (uint8_t)vibe;
    c->zoom = v->zoom;
    c->bpm10 = v->bpm10;
    c->key = v->key;
    c->mood = v->mood;
    c->swing = v->swing;
    memcpy(c->p, v->p, NPARAM);
    c->ph.seed = seed;
    c->ph.song = 1;
#ifdef BASELINE
    c->look = (uint8_t)look_of(LOOK_NOW, vibe);
    c->ph.engine = ENGINE_BAND;
    creation_fresh(c, v->feel);
#else
    creation_fresh(c, vibe);
#endif
}

static void tune_begin(music_t *m, const creation_t *c)          /* as play_take does, without the sound */
{
    uint32_t i;
    music_init(m, 1);
#ifdef BASELINE
    m->feel = profile(c->look, c->vibe)->feel;
    m->bass = profile(c->look, c->vibe)->bass;
#else
    m->feel = c->vibe;
#endif
    m->zoom = c->zoom;
    m->octave = c->octave;
    m->root = (uint8_t)(c->key > 6u ? 36u + c->key : 48u + c->key);
    m->mood = c->mood;
    m->swing = c->swing;
    for (i = 0; i < NCHAOS; i++)
        m->chaos[i] = c->p[P_TANGLE + i];
    music_put(m, &c->ph);
    music_top(m);
}

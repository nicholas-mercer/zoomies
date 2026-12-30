/* SPDX-License-Identifier: GPL-3.0-only */
/* A tune to listen to or to count: a seed in a vibe, played by either engine, as app.c would. Only for this computer. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../app/app.h"
#include "../../app/vibes.h"
#include "../../app/save/creation.h"
#define BAR (16u * MUS_TICKS)

static void tune_creation(creation_t *c, uint32_t seed, uint32_t vibe, uint32_t engine, uint32_t look)
{
    const profile_t *v = profile(look, vibe);
    memset(c, 0, sizeof *c);
    c->vibe = (uint8_t)vibe;
    c->look = (uint8_t)(engine == ENGINE_LOOP ? look : look_of(look, vibe));
    c->zoom = v->zoom;
    c->bpm10 = v->bpm10;
    c->key = v->key;
    c->mood = v->mood;
    c->swing = v->swing;
    memcpy(c->p, v->p, NPARAM);
    c->ph.seed = seed;
    c->ph.song = 1;
    c->ph.engine = (uint8_t)engine;
    c->ph.ways = engine == ENGINE_BAND ? 0 : WAYS_NOW;
    creation_fresh(c, v->feel);
}

static void tune_controls(music_t *m, const creation_t *c)       /* as play_take does, without the sound */
{
    uint32_t i;
    m->feel = profile(c->look, c->vibe)->feel;
    m->bass = profile(c->look, c->vibe)->bass;
    m->zoom = c->zoom;
    m->octave = c->octave;
    m->root = (uint8_t)(c->key > 6u ? 36u + c->key : 48u + c->key);
    m->mood = c->mood;
    m->swing = c->swing;
    for (i = 0; i < NCHAOS; i++)
        m->chaos[i] = c->p[P_TANGLE + i];
}

static void tune_begin(music_t *m, const creation_t *c)
{
    music_init(m, 1);
    tune_controls(m, c);
    music_put(m, &c->ph);
    music_top(m);
}

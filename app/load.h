/* SPDX-License-Identifier: GPL-3.0-only */
/* Whether the FM-1 keeps up. A block of sound that takes longer to work out than to play is heard as a crackle, and the screen
 * and the keys wait for it. So when it gets close, fewer notes may sound at once until there is room again. And what
 * it was like is kept for each vibe, for a computer to ask: base/tools/fm1_companion.py params. The audio interrupt
 * writes all of this; the main loop only reads it. */
#pragma once
#include "plat.h"
#include "vibes.h"
#include "measure.h"

#define NOTES_MOST 6u
#define NOTES_LEAST 3u
#define LOAD_HIGH 88u                    /* percent: a note fewer above this .. */
#define LOAD_ROOM 65u                    /* .. and one more below this, if it lasts */
#define LOAD_LOOK 24u                    /* blocks between looks (about 140 ms: plat_cpu_pct is an average over 90) */
#define LOAD_BACK 700u                   /* blocks before trying one more (4 s); twice as long each time that was wrong */
#define LOAD_SETTLE 170u                 /* blocks after a new vibe before it is held to account (a second) */

static struct {
    uint32_t notes, wait, room, back, settle, late, vibe;
    volatile uint32_t fewer;                             /* how often a note had to go */
    volatile uint16_t most[NVIBES], lates[NVIBES];
} load = {.notes = NOTES_MOST, .back = LOAD_BACK, .vibe = NVIBES};

static void load_look(uint32_t vibe)     /* once a block */
{
    uint32_t pct = plat_cpu_pct(), late = plat_xruns();
    if (vibe != load.vibe) {
        load.vibe = vibe;
        load.settle = LOAD_SETTLE;
    }
    if (load.settle)
        load.settle--;
    else if (vibe < NVIBES) {
        uint32_t l = load.lates[vibe] + (late - load.late);
        if (pct > load.most[vibe])
            load.most[vibe] = (uint16_t)(pct < 999u ? pct : 999u);
        load.lates[vibe] = (uint16_t)(l < 9999u ? l : 9999u);
    }
    load.late = late;
    load.room = pct < LOAD_ROOM ? load.room + 1u : 0u;
    if (load.wait) {
        load.wait--;
        return;
    }
    if (pct > LOAD_HIGH && load.notes > NOTES_LEAST) {
        load.notes--;
        load.fewer++;
        if (load.back < LOAD_BACK * 16u)
            load.back *= 2u;
    } else if (load.room >= load.back && load.notes < NOTES_MOST) {
        load.notes++;
        load.room = 0;
    } else {
        return;
    }
    load.wait = LOAD_LOOK;
    snd_voices(load.notes);
}

#if ZOOMIES_MEASURE
/* A measuring build's own: this vibe's longest block and each stage of it, since the vibe was turned to. A block, not an average, so one
 * slow one can't hide */
static struct { uint32_t vibe, wait, most[NMEAS], sum[NMEAS], longest[NVIBES], missed; } meas = {.vibe = NVIBES};
static void measured(uint32_t vibe, uint32_t all)        /* once a block, after it */
{
    uint32_t i;
    snd_ticks[MEAS_ALL] = all;
    snd_ticks[MEAS_MUSIC] = all - snd_ticks[MEAS_NEAR] - snd_ticks[MEAS_LOW] - snd_ticks[MEAS_FAR] - snd_ticks[MEAS_WET];
    if (vibe != meas.vibe) {
        for (i = 0; i < NMEAS; i++)
            meas.most[i] = meas.sum[i] = 0;
        meas.vibe = vibe;
        meas.wait = LOAD_SETTLE;
    }
    if (meas.wait)
        meas.wait--;
    else {
        for (i = 0; i < NMEAS; i++) {
            if (snd_ticks[i] > meas.most[i])
                meas.most[i] = snd_ticks[i];
            meas.sum[i] += (snd_ticks[i] - meas.sum[i] / 1024u);         /* an average over some 1024 blocks (6 s), kept times 1024 */
        }
        if (vibe < NVIBES && all > meas.longest[vibe])
            meas.longest[vibe] = all;
    }
    for (i = 0; i < NMEAS; i++)
        snd_ticks[i] = 0;
}
#define MEAS_PARAMS (2u * NMEAS + NVIBES + 4u)   /* after the ordinary ones: longest and average of each stage, each vibe's longest, stacks, misses */
#else
#define MEAS_PARAMS 0u
#endif

/* ------------------------------------------------------- for a computer --- */
enum { LOAD_NOW, LOAD_NOTES, LOAD_FEWER, LOAD_CORES, LOAD_WHY, LOAD_ENGINE, LOAD_ONES };

int app_param(uint32_t i, plat_param_t *p)
{
    static const char *const NAME[LOAD_ONES] = {"Load now", "Notes at once", "Times a note had to go", "Cores", "Second core off because", "What plays"};
    static const char *const WHY[6] = {"it isn't", "it misread", "it was late", "it is barred", "it faulted", "no answer"};
    static const char *const ENGINE[SAVE_ENGINE + 1u] = {"the loop", "the living band", "nothing", "four patterns"};    /* (the first three: other builds) */
    if (i >= LOAD_ONES + 2u * NVIBES + MEAS_PARAMS)
        return -1;
    p->type = PLAT_PT_NUMBER;
    p->flags = PLAT_PA_READONLY;
    p->min = p->def = 0;
    p->max = 9999;
    p->unit = 0;
    p->labels = 0;
    if (i < LOAD_ONES) {
        p->id = (uint16_t)(1u + i);
        p->group = 0;
        p->name = NAME[i];
        p->unit = i == LOAD_NOW ? "%" : 0;
        if (i == LOAD_WHY) {
            p->type = PLAT_PT_ENUM;
            p->max = 5;
            p->labels = WHY;
        } else if (i == LOAD_ENGINE) {   /* (and that there is such a line at all: it is a build that has the band) */
            p->type = PLAT_PT_ENUM;
            p->max = SAVE_ENGINE;
            p->labels = ENGINE;
        }
        return 0;
    }
    i -= LOAD_ONES;
#if ZOOMIES_MEASURE
    if (i >= 2u * NVIBES) {
        static const char *const STAGE[NMEAS] = {"Voices, this core", "Chords and bass", "Second core's voices", "Effects and the rest", "Music and MIDI", "All of it"};
        static const char *const ONE[4] = {"Main stack left", "Interrupt stack left", "Second core's stack left", "Requests missed"};
        i -= 2u * NVIBES;
        p->id = (uint16_t)(100u + i);
        p->max = 99999;
        p->group = (uint8_t)(i < NMEAS ? 3u : i < 2u * NMEAS ? 4u : i < 2u * NMEAS + NVIBES ? 5u : 6u);
        p->name = i < 2u * NMEAS ? STAGE[i % NMEAS] : i < 2u * NMEAS + NVIBES ? VIBES[i - 2u * NMEAS].name : ONE[i - 2u * NMEAS - NVIBES];
        p->unit = p->group < 6u ? "us" : 0;
        p->min = p->group < 6u ? 0 : -1;
        return 0;
    }
#endif
    p->group = (uint8_t)(1u + i / NVIBES);
    p->id = (uint16_t)(20u * p->group + i % NVIBES);
    p->name = VIBES[i % NVIBES].name;
    p->unit = i < NVIBES ? "%" : 0;
    return 0;
}

const char *app_param_group(uint32_t g)
{
#if ZOOMIES_MEASURE
    static const char *const G[7] = {"The FM-1", "Highest load", "Blocks too late", "This vibe, longest block", "This vibe, on average",
        "Longest block (5805 us is late)", "Room"};
#else
    static const char *const G[3] = {"The FM-1", "Highest load", "Blocks too late"};
#endif
    return g < sizeof G / sizeof G[0] ? G[g] : 0;
}

int32_t app_param_get(uint32_t i)
{
    switch (i) {
    case LOAD_NOW: return (int32_t)plat_cpu_pct();
    case LOAD_NOTES: return (int32_t)load.notes;
    case LOAD_FEWER: return (int32_t)load.fewer;
#if FM1B_CPU2
    case LOAD_CORES: return plat_cpu2_on() ? 2 : 1;
    case LOAD_WHY: return plat_cpu2_gave_up();
#else
    case LOAD_CORES: return 1;
    case LOAD_WHY: return 0;
#endif
    case LOAD_ENGINE: return SAVE_ENGINE;
    default: break;
    }
    i -= LOAD_ONES;
#if ZOOMIES_MEASURE
    if (i >= 2u * NVIBES) {
        i -= 2u * NVIBES;
        if (i < NMEAS)
            return (int32_t)(meas.most[i] / PLAT_TICKS_PER_US);
        if (i < 2u * NMEAS)
            return (int32_t)(meas.sum[i - NMEAS] / 1024u / PLAT_TICKS_PER_US);
        if (i < 2u * NMEAS + NVIBES)
            return (int32_t)(meas.longest[i - 2u * NMEAS] / PLAT_TICKS_PER_US);
        i -= 2u * NMEAS + NVIBES;
        return i < 3u ? plat_stack_left((int)i) : (int32_t)meas.missed;
    }
#endif
    return i < NVIBES ? load.most[i] : i < 2u * NVIBES ? load.lates[i - NVIBES] : 0;
}

int32_t app_param_set(uint32_t i, int32_t v) { (void)v; return app_param_get(i); }       /* only to be read */

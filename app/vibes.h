/* SPDX-License-Identifier: GPL-3.0-only */
/* The vibes: each a sound, a mood, a tempo and a colour for the room. docs/PLAN.md, section 7. */
#pragma once
#include "music/music.h"
#include "sound/sound.h"

typedef struct {
    const char *name;
    uint16_t bpm10;
    uint8_t mood, root, zoom;            /* root: a MIDI note, 41..52 */
    snd_vibe_t snd;
    uint8_t p[NPARAM];                   /* 0..100, a page a row */
    uint16_t wall, floor, rug, glow;
} vibe_t;

#define HUE(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))   /* the screen's colours */
#define NVIBES 3u
static const vibe_t VIBES[NVIBES] = {
    {"BIG ROOM, SMALL CAT", 1260, MOOD_MOODY, 53, 50, {1500.0f, 1.6f, 0.55f},
     {50, 50, 50, 50,   66, 62, 0, 60,   4, 12, 2, 28,   6, 42, 42, 55,   22, 25, 0, 40,   42, 55, 48, 72},
     HUE(38, 30, 84), HUE(66, 44, 92), HUE(170, 60, 130), HUE(255, 150, 220)},
    {"BLACK FUR", 840, MOOD_MIDNIGHT, 50, 34, {620.0f, 0.95f, 0.75f},
     {50, 50, 50, 50,   48, 48, 14, 78,   16, 38, 8, 22,   22, 58, 66, 30,   12, 34, 0, 30,   40, 55, 70, 22},
     HUE(22, 24, 36), HUE(40, 38, 48), HUE(84, 44, 58), HUE(190, 200, 220)},
    {"RUST CLAWS", 1000, MOOD_SPOOKY, 48, 58, {900.0f, 1.0f, 0.9f},
     {50, 50, 50, 50,   84, 34, 30, 66,   46, 52, 22, 46,   2, 26, 24, 58,   48, 30, 67, 10,   30, 45, 34, 40},
     HUE(58, 32, 28), HUE(74, 48, 36), HUE(140, 66, 34), HUE(255, 170, 90)},
};

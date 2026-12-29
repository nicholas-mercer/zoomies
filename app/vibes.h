/* SPDX-License-Identifier: GPL-3.0-only */
/* The vibes: each a sound, a feel, a key, a tempo and two colours of yarn. docs/PLAN.md, section 7. */
#pragma once
#include "music/music.h"
#include "sound/sound.h"

typedef struct {
    const char *name;
    uint16_t bpm10;
    uint8_t mood, key, zoom, feel, bass, swing;          /* key: 0 C .. 11 B */
    snd_vibe_t snd;
    uint8_t p[NPARAM];                   /* 0..100, a page a row */
    uint16_t ground, soft, yarn;         /* behind everything; labels and what is at rest; what sounds */
} vibe_t;

#define HUE(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))   /* the screen's colours */
#define NVIBES 4u
static const vibe_t VIBES[NVIBES] = {
    {"BIG ROOM, SMALL CAT", 1260, MOOD_MOODY, 5, 42, FEEL_DRIVE, BASS_OFFBEAT, 0, {2100.0f, 1.4f, 0.5f},
     {50, 50, 50, 50,   66, 66, 0, 14,   0, 6, 0, 22,   4, 40, 36, 50,   18, 22, 0, 26,   40, 55, 46, 66,   78, 74, 66, 36,   50, 16, 14, 100},
     HUE(8, 12, 26), HUE(112, 128, 176), HUE(72, 226, 206)},
    {"BLACK FUR", 840, MOOD_MIDNIGHT, 2, 32, FEEL_SLOW, BASS_HOLD, 0, {1500.0f, 1.25f, 0.6f},
     {50, 50, 50, 50,   44, 50, 16, 34,   10, 26, 6, 16,   20, 58, 58, 26,   12, 30, 0, 24,   42, 55, 68, 20,   80, 70, 74, 42,   40, 20, 6, 100},
     HUE(12, 11, 16), HUE(124, 120, 136), HUE(244, 202, 104)},
    {"RUST CLAWS", 1000, MOOD_SPOOKY, 0, 54, FEEL_JAGGED, BASS_PULSE, 18, {1150.0f, 1.5f, 0.9f},
     {50, 50, 50, 50,   80, 36, 22, 30,   40, 50, 14, 38,   0, 26, 20, 54,   46, 28, 67, 8,   28, 45, 32, 36,   66, 60, 92, 36,   66, 30, 44, 75},
     HUE(20, 10, 8), HUE(164, 126, 108), HUE(255, 96, 52)},
    {"SUNBEAM", 920, MOOD_SUNNY, 7, 36, FEEL_GENTLE, BASS_LOPE, 34, {3000.0f, 1.25f, 0.1f},
     {50, 50, 50, 50,   14, 30, 34, 26,   0, 0, 2, 8,   8, 46, 52, 26,   14, 16, 1, 34,   38, 30, 54, 10,   82, 74, 62, 38,   45, 24, 8, 100},
     HUE(18, 14, 22), HUE(150, 132, 150), HUE(255, 168, 132)},
};
static const char *const MOOD_NAME[NMOODS] = {"MOODY", "MIDNIGHT", "SPOOKY", "SUNNY"};
static const char *const KEY_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

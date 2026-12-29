/* SPDX-License-Identifier: GPL-3.0-only */
/* The vibes: each a sound, a feel, a key, a tempo and two colours of yarn. docs/PLAN.md, section 7. */
#pragma once
#include "music/music.h"
#include "sound/sound.h"

typedef struct {
    const char *name, *what;
    uint16_t bpm10;
    uint8_t mood, key, zoom, feel, bass, swing;          /* key: 0 C .. 11 B */
    snd_vibe_t snd;
    uint8_t p[NPARAM];                   /* 0..100, a page a row */
    uint16_t ground, soft, yarn;         /* behind everything; labels and what is at rest; what sounds */
} vibe_t;

#define HUE(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))   /* the screen's colours */
#define NVIBES 8u
static const vibe_t VIBES[NVIBES] = {
    {"BIG ROOM, SMALL CAT", "wide, glowing, late at night", 1260, MOOD_MOODY, 5, 42, FEEL_DRIVE, BASS_OFFBEAT, 0, {2100.0f, 1.4f, 0.5f},
     {50, 50, 50, 50,   66, 66, 0, 14,   0, 6, 0, 22,   4, 40, 36, 50,   18, 22, 0, 26,   40, 55, 46, 66,   78, 74, 66, 36,   50, 16, 14, 100},
     HUE(8, 12, 26), HUE(112, 128, 176), HUE(72, 226, 206)},
    {"BLACK FUR", "slow, heavy, by moonlight", 840, MOOD_MIDNIGHT, 2, 32, FEEL_SLOW, BASS_HOLD, 0, {1500.0f, 1.25f, 0.6f},
     {50, 50, 50, 50,   44, 50, 16, 34,   10, 26, 6, 16,   20, 58, 58, 26,   12, 30, 0, 24,   42, 55, 68, 20,   80, 70, 74, 42,   40, 20, 6, 100},
     HUE(12, 11, 16), HUE(124, 120, 136), HUE(244, 202, 104)},
    {"RUST CLAWS", "rough, broken machines", 1000, MOOD_SPOOKY, 0, 54, FEEL_JAGGED, BASS_PULSE, 18, {1150.0f, 1.5f, 0.9f},
     {50, 50, 50, 50,   80, 36, 22, 30,   40, 50, 14, 38,   0, 26, 20, 54,   46, 28, 67, 8,   28, 45, 32, 36,   66, 60, 92, 36,   66, 30, 44, 75},
     HUE(20, 10, 8), HUE(164, 126, 108), HUE(255, 96, 52)},
    {"SUNBEAM", "warm floor, lazy afternoon", 920, MOOD_SUNNY, 7, 36, FEEL_GENTLE, BASS_LOPE, 34, {3000.0f, 1.25f, 0.1f},
     {50, 50, 50, 50,   14, 30, 34, 26,   0, 0, 2, 8,   8, 46, 52, 26,   14, 16, 1, 34,   38, 30, 54, 10,   82, 74, 62, 38,   45, 24, 8, 100},
     HUE(18, 14, 22), HUE(150, 132, 150), HUE(255, 168, 132)},
    {"3 AM", "wide awake, for no reason", 1180, MOOD_MIDNIGHT, 9, 38, FEEL_DRIVE, BASS_HOLD, 0, {2400.0f, 0.92f, 0.2f},
     {50, 50, 50, 50,   8, 40, 58, 10,   0, 2, 4, 12,   2, 48, 50, 30,   24, 16, 34, 40,   52, 55, 64, 30,   78, 80, 62, 38,   50, 30, 16, 100},
     HUE(10, 8, 28), HUE(124, 114, 184), HUE(192, 144, 255)},
    {"TOY BOX", "quick, silly, bouncy", 1320, MOOD_SUNNY, 0, 50, FEEL_GENTLE, BASS_LOPE, 20, {3200.0f, 1.3f, 0.1f},
     {50, 50, 50, 50,   24, 12, 40, 6,   0, 0, 0, 14,   0, 20, 22, 60,   30, 6, 34, 12,   26, 40, 30, 16,   84, 80, 60, 24,   50, 34, 22, 100},
     HUE(26, 12, 26), HUE(172, 132, 162), HUE(255, 214, 84)},
    {"RAINY WINDOW", "soft, slow, watching drops", 760, MOOD_COZY, 10, 26, FEEL_SLOW, BASS_HOLD, 24, {1600.0f, 1.08f, 0.2f},
     {50, 50, 50, 50,   28, 44, 6, 22,   0, 4, 20, 6,   26, 60, 64, 14,   12, 22, 0, 48,   44, 70, 78, 12,   78, 72, 66, 46,   36, 14, 6, 100},
     HUE(12, 18, 26), HUE(116, 138, 158), HUE(150, 204, 240)},
    {"LASER POINTER", "fast, squelchy, can't stop", 1360, MOOD_MOODY, 4, 58, FEEL_DRIVE, BASS_PULSE, 8, {900.0f, 1.4f, 0.8f},
     {50, 50, 50, 50,   92, 22, 6, 24,   14, 26, 2, 62,   0, 30, 22, 72,   20, 30, 0, 6,   34, 55, 26, 44,   74, 64, 84, 26,   58, 26, 28, 100},
     HUE(14, 6, 12), HUE(152, 112, 132), HUE(255, 60, 86)},
};
static const char *const MOOD_NAME[NMOODS] = {"MOODY", "MIDNIGHT", "SPOOKY", "SUNNY", "COZY"};
static const char *const KEY_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

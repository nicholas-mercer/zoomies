/* SPDX-License-Identifier: GPL-3.0-only */
/* The vibes. Three things, kept apart:
 *
 *   which one it is    VIBE_*, a number that is written in every creation. Never moved, never used again: a new vibe goes at the end. Its name and
 *                      its colours are VIBES[]; which eight PRESETS goes through, and in what order, is SHELF[]
 *   how it goes        PROFILE[vibe]: tempo, key, knobs, and the sound behind the knobs. What kinds of tune are made there is music/worlds.h, a row each,
 *                      in the same order
 *   as it is now       what the player made of it: app.c's set. Nothing here ever writes there but choosing a vibe
 *
 * How to add one, or make one better: docs/implementation/VIBES.md */
#pragma once
#include "music/music.h"
#include "sound/sound.h"
#include "save/creation.h"
#include "trial.h"

enum { VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM,
       VIBE_3AM, VIBE_TOY_BOX, VIBE_RAINY_WINDOW, VIBE_LASER,
       VIBE_SOFA, NVIBES };
typedef struct {
    const char *name, *what;
    uint16_t ground, soft, yarn;         /* behind everything; labels and what is at rest; what sounds */
} vibe_t;

typedef struct {
    uint16_t bpm10;
    uint8_t mood, key, zoom, swing;      /* key: 0 C .. 11 B */
    snd_vibe_t snd;
    uint8_t p[NPARAM];                   /* 0..100, a page a row */
} profile_t;

#define HUE(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))   /* the screen's colours */
static const vibe_t VIBES[NVIBES] = {
    {"BIG ROOM, SMALL CAT", "huge, glowing, paws up", HUE(8, 12, 26), HUE(112, 128, 176), HUE(72, 226, 206)},
    {"BLACK FUR", "slow, heavy, by moonlight", HUE(12, 11, 16), HUE(124, 120, 136), HUE(244, 202, 104)},
    {"RUST CLAWS", "rough, broken machines", HUE(20, 10, 8), HUE(164, 126, 108), HUE(255, 96, 52)},
    {"SUNBEAM", "warm floor, lazy afternoon", HUE(18, 14, 22), HUE(150, 132, 150), HUE(255, 168, 132)},
    {"3 AM", "one lamp on, making something", HUE(10, 8, 28), HUE(124, 114, 184), HUE(192, 144, 255)},
    {"TOY BOX", "quick, silly, bouncy", HUE(26, 12, 26), HUE(172, 132, 162), HUE(255, 214, 84)},
    {"RAINY WINDOW", "soft, slow, watching drops", HUE(12, 18, 26), HUE(116, 138, 158), HUE(150, 204, 240)},
    {"LASER POINTER", "fast, squelchy, can't stop", HUE(14, 6, 12), HUE(152, 112, 132), HUE(255, 60, 86)},
    {"UNDER THE SOFA", "G has the tune. Mind your ankles", HUE(8, 10, 14), HUE(106, 120, 130), HUE(158, 232, 164)},      /* (a working name: VIBES.md has the others) */
};

/* A row's last four are the MISCHIEF. TANGLE and LEASH are 0 here: each pattern has its own, and they come with the tune (music/worlds.h) */
/* how it answers a hand (sound/feel.h), and nothing at all with both numbers there at 0: room, apart, drift, lean; LENGTH and SOFT as they are in the row of knobs below it; bloom */
#if FEEL_ANY
#define FEEL(...) , .feel = {__VA_ARGS__}
#else
#define FEEL(...)
#endif
static const profile_t PROFILE[NVIBES] = {
    [VIBE_BIG_ROOM] = {.bpm10 = 1240, .mood = MOOD_MOODY, .key = 5, .zoom = 44,
        .snd = {3000.0f, 0.88f, 0.6f, .lead = {0.6f, 0.4f, 2.0f}, .spark = {1.0f, 0.2f, 0.0f, 1.0f, -0.3f},
            .chord = {1000.0f, 1.2f, 0.4f, 0.9965f, 1.0035f, 0.00015f, 0.0003f, 0.7f, 0.5f}, .bass = {0.8f, 0.9f, 0.6f, 0.4f, 0.006f}, .dark = 0.5f,
            .voice = {.body = 0.75f, .twin = 0.005f, .drive = 1.2f, .talk = 0.5f, .room = 0.15f}, .zed = {MADE_STRING, 0.12f, 0.15f, 0.0f, 0.32f} FEEL(1.0f, 0.17f, 0.3f, 0.0f, 0.46f, 0.08f, 2.4f)},
        .p = {50, 50, 50, 50,   64, 70, 0, 26,   0, 28, 6, 22,   8, 46, 44, 46,   16, 18, 0, 22,   34, 56, 54, 66,   92, 84, 78, 52,   0, 14, 6, 0}},
    [VIBE_BLACK_FUR] = {.bpm10 = 780, .mood = MOOD_MIDNIGHT, .key = 2, .zoom = 30,
        .snd = {1000.0f, 1.0f, 0.85f, .lead = {0.45f, 0.3f, 1.0f}, .spark = {1.0f, 0.2f, -0.2f, 0.2f, 0.4f},
            .chord = {260.0f, 0.9f, -0.5f, 0.996f, 1.004f, 0.00005f, 0.0002f, 0.7f, 0.6f}, .bass = {-0.1f, 0.6f, 0.85f, 0.15f, 0.0004f}, .dark = 0.3f,
            .voice = {.body = 0.6f, .twin = 0.003f, .drive = 0.8f, .talk = 0.7f, .scoop = 0.4f, .room = 0.08f, .loud = 0.74f}, .pancake = {MADE_THROAT, 0.3f, 0.7f, 0.0f, 0.69f} FEEL(1.0f, 0.11f, 0.7f, 0.0f, 0.62f, 0.10f, 1.6f)},
        .p = {50, 50, 50, 50,   60, 36, 10, 62,   26, 34, 4, 22,   10, 62, 50, 34,   10, 24, 60, 8,   24, 55, 54, 10,   80, 52, 84, 48,   0, 20, 4, 0}},
    [VIBE_RUST_CLAWS] = {.bpm10 = 1040, .mood = MOOD_SPOOKY, .key = 0, .zoom = 54, .swing = 12,
        .snd = {1250.0f, 1.0f, 1.0f, .lead = {0.0f, 0.75f, 5.0f}, .spark = {7.0f, 0.75f, 0.2f, 1.2f, -1.2f},
            .chord = {1300.0f, 0.5f, -1.0f, 0.99f, 1.01f, 0.004f, 0.0012f, 0.2f, 0.4f}, .bass = {0.5f, 1.6f, 0.45f, 0.55f, 0.02f}, .dark = 0.8f,
            .voice = {.body = 0.8f, .twin = 0.012f, .drive = 2.2f, .talk = 0.3f, .room = 0.1f, .loud = 0.72f}, .pancake = {MADE_WAVE, 0.0f, 0.0f, 0.0f, 1.18f}, .zed = {MADE_STRING, 0.8f, 0.05f, 0.0f, 0.86f} FEEL(1.0f, 0.25f, 0.0f, 0.8f, 0.24f, 0.0f, 2.0f)},
        .p = {50, 50, 50, 50,   84, 22, 34, 34,   46, 56, 16, 44,   0, 24, 18, 52,   46, 30, 67, 0,   18, 20, 30, 24,   66, 60, 88, 50,   0, 26, 40, 0}},
    [VIBE_SUNBEAM] = {.bpm10 = 880, .mood = MOOD_SUNNY, .key = 7, .zoom = 36, .swing = 46,
        .snd = {2300.0f, 0.88f, 0.1f, .lead = {0.2f, 0.4f, 1.0f}, .spark = {4.0f, 0.45f, -0.1f, 0.3f, 0.0f},
            .chord = {1100.0f, 1.4f, 0.6f, 0.998f, 1.002f, 0.0014f, 0.0009f, 0.1f, 0.9f}, .bass = {0.9f, 0.9f, 0.45f, 0.55f, 0.004f}, .dark = 0.45f,
            .voice = {.body = 0.75f, .drive = 0.3f, .room = 0.12f, .string = 1.0f, .loud = 1.15f}, .pancake = {MADE_STRING, 0.06f, 0.4f, 0.0f, 1.01f} FEEL(1.0f, 0.09f, 0.5f, 0.0f, 0.58f, 0.06f, 1.8f)},
        .p = {50, 50, 50, 50,   30, 34, 14, 10,   0, 6, 2, 6,   6, 58, 52, 34,   62, 14, 0, 30,   16, 40, 40, 6,   84, 58, 68, 54,   0, 20, 4, 0}},
    [VIBE_3AM] = {.bpm10 = 940, .mood = MOOD_MIDNIGHT, .key = 3, .zoom = 44, .swing = 24,
        .snd = {2000.0f, 1.49f, 0.1f, .lead = {0.15f, 0.6f, 1.0f}, .spark = {3.0f, 0.35f, -0.2f, 1.1f, -0.4f},
            .chord = {760.0f, 1.4f, 0.55f, 0.9978f, 1.0022f, 0.0012f, 0.0007f, 0.15f, 0.7f}, .bass = {1.1f, 0.6f, 0.5f, 0.5f, 0.003f}, .dark = 0.4f,
            .voice = {.body = 0.6f, .twin = 0.002f, .drive = 0.5f, .scoop = 0.35f, .room = 0.08f}, .pancake = {MADE_THROAT, 0.15f, 0.9f, 0.0f, 0.47f} FEEL(1.0f, 0.13f, 0.6f, 0.0f, 0.34f, 0.05f, 1.8f)},
        .p = {50, 50, 50, 50,   58, 22, 8, 20,   0, 30, 10, 10,   5, 34, 24, 56,   34, 12, 0, 14,   18, 55, 34, 14,   84, 68, 84, 56,   0, 24, 8, 0}},
    [VIBE_TOY_BOX] = {.bpm10 = 1320, .mood = MOOD_SUNNY, .key = 0, .zoom = 48, .swing = 26,
        .snd = {3400.0f, 0.8f, 0.15f, .lead = {0.0f, 0.5f, 4.0f}, .spark = {5.0f, 0.6f, 0.0f, 0.6f, -0.8f},
            .chord = {1700.0f, 1.1f, -1.0f, 0.9975f, 1.0025f, 0.006f, 0.0025f, 0.0f, 0.3f}, .bass = {1.1f, 1.2f, 0.15f, 0.85f, 0.02f}, .dark = 0.7f, .pancake = {MADE_STRING, 0.5f, -0.25f, 0.0f, 0.93f} FEEL(1.0f, 0.21f, 0.0f, 0.3f, 0.22f, 0.0f, 2.0f)},
        .p = {50, 50, 50, 50,   18, 6, 58, 0,   0, 0, 0, 8,   0, 22, 18, 44,   30, 0, 34, 0,   10, 20, 18, 0,   84, 66, 74, 56,   0, 34, 14, 0}},
    [VIBE_RAINY_WINDOW] = {.bpm10 = 700, .mood = MOOD_COZY, .key = 10, .zoom = 24,
        .snd = {900.0f, 0.73f, 0.0f, .lead = {0.55f, 0.1f, 2.0f}, .spark = {2.0f, 0.5f, -0.2f, 1.8f, 0.5f},
            .chord = {420.0f, 1.5f, 0.6f, 0.9975f, 1.0025f, 0.00004f, 0.00008f, 0.5f, 0.0f}, .bass = {0.0f, 0.2f, 0.8f, 0.2f, 0.001f}, .dark = 0.25f, .deep = 2.4f, .zed = {MADE_STRING, 0.3f, 0.6f, 0.0f, 2.46f} FEEL(0.0f, 0.0f, 0.0f, 0.0f, 0.66f, 0.38f, 0.0f)},
        .p = {50, 50, 50, 50,   24, 20, 0, 12,   0, 0, 8, 0,   38, 66, 72, 4,   8, 16, 0, 42,   46, 84, 84, 0,   80, 66, 60, 54,   0, 6, 0, 0}},
    [VIBE_LASER] = {.bpm10 = 1380, .mood = MOOD_MOODY, .key = 4, .zoom = 60, .swing = 0,
        .snd = {750.0f, 1.24f, 0.9f, .lead = {0.2f, 0.85f, 3.0f}, .spark = {3.0f, 0.1f, 0.3f, 1.6f, -1.6f},
            .chord = {2200.0f, 0.6f, 0.2f, 0.993f, 1.007f, 0.004f, 0.0015f, 0.0f, 0.6f}, .bass = {0.2f, 0.7f, 0.35f, 0.65f, 0.01f}, .dark = 0.6f, .pancake = {MADE_WAVE, 0.0f, 0.0f, 0.0f, 0.8f}, .zed = {MADE_THROAT, 0.5f, 0.6f, 0.0f, 0.79f} FEEL(1.0f, 0.0f, 0.0f, 0.7f, 0.26f, 0.0f, 2.0f)},
        .p = {50, 50, 50, 50,   70, 10, 0, 26,   6, 34, 0, 80,   0, 26, 14, 72,   14, 34, 0, 0,   26, 55, 16, 46,   88, 72, 82, 60,   0, 30, 18, 0}},
    [VIBE_SOFA] = {.bpm10 = 920, .mood = MOOD_SPOOKY, .key = 9, .zoom = 40, .swing = 30,
        .snd = {1800.0f, 0.74f, 1.0f, .lead = {0.35f, 0.2f, 3.0f}, .spark = {7.0f, 0.3f, -0.2f, 1.4f, 0.8f},
            .chord = {480.0f, 0.7f, 0.15f, 0.9955f, 1.0045f, 0.00008f, 0.0002f, 0.9f, 0.5f}, .bass = {1.4f, 1.0f, 0.75f, 0.35f, 0.0007f}, .dark = 0.3f,
            .voice = {.body = 0.85f, .twin = 0.008f, .drive = 2.5f, .talk = 1.6f, .scoop = 2.5f, .room = 0.4f}, .pancake = {MADE_STRING, 0.2f, 0.55f, 0.0f, 1.21f}, .zed = {MADE_THROAT, 0.2f, 0.5f, 0.0f, 0.76f} FEEL(1.0f, 0.19f, 1.0f, -0.4f, 0.54f, 0.16f, 1.8f)},
        .p = {50, 50, 50, 50,   10, 26, 24, 0,   4, 36, 12, 34,   16, 54, 58, 22,   12, 26, 34, 34,   30, 70, 54, 0,   84, 68, 82, 58,   0, 22, 6, 0}},
};
#if TRIAL_WORLDS
#include "trial/worlds.h"
static inline const profile_t *profile(uint32_t vibe) { return candidate(vibe % NVIBES) ? candidate(vibe % NVIBES) : &PROFILE[vibe % NVIBES]; }
#else
static inline const profile_t *profile(uint32_t vibe) { return &PROFILE[vibe % NVIBES]; }
#endif

#define NSHELF 8u
static const uint8_t SHELF[NSHELF] = {VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM, VIBE_3AM, VIBE_SOFA, VIBE_RAINY_WINDOW, VIBE_LASER};
static inline uint32_t shelf_next(uint32_t vibe, int32_t d)     /* the one beside it. TOY BOX, which is not there, is where UNDER THE SOFA stands now */
{
    uint32_t at;
    for (at = 0; at < NSHELF && SHELF[at] != vibe; at++)
        ;
    at = at == NSHELF ? 5u : at;
    return SHELF[(at + (d > 0 ? 1u : NSHELF - 1u)) % NSHELF];
}
static const char *const MOOD_NAME[NMOODS] = {"MOODY", "MIDNIGHT", "SPOOKY", "SUNNY", "COZY"};
static const char *const KEY_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

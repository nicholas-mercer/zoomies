/* SPDX-License-Identifier: GPL-3.0-only */
/* The vibes. Three things, kept apart:
 *
 *   which one it is    VIBE_*, a number that is written in every creation. Never moved, never used again: a new vibe goes at the end. Its name and
 *                      its colours are VIBES[]; which eight PRESETS goes through, and in what order, is SHELF[look], and only that. One that has left the
 *                      shelf is still what it was, name and all, to whoever kept a tune in it
 *   how it goes        PROFILE[look][vibe]: tempo, key, knobs, the sound behind the knobs, and the manner they play in (music/manners.h). A creation says
 *                      which look it was made with, and keeps it. A look that has been public never changes; to make a vibe better is another look. A look
 *                      has rows only for what it changes: profile() finds the rest in the one before
 *   as it is now       what the player made of it: app.c's set. Nothing here ever writes there but choosing a vibe
 *
 * How to add one, or make one better: docs/implementation/VIBES.md */
#pragma once
#include "music/music.h"
#include "sound/sound.h"
#include "save/creation.h"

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
    uint8_t feel, bass;                  /* the first look: FEEL_* and BASS_*. Since: its manner, for writing and for playing, mostly the same (MANNERED) */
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

/* LOOK_FIRST: as every release to 1.2.4-beta1 had them. What was made with them reads them still */
/* LOOK_OWN: each its own (d8de7c0). It was heard and liked, so it stays */
/* LOOK_WORLDS: BIG ROOM and 3 AM meant otherwise, G's own in TOY BOX's place, and RAINY WINDOW you can dive in */
/* LOOK_WHOLE: UNDER THE SOFA, with G's tune the same in every key. LOOK_WORLDS was heard (44c47f9), so what was made with it keeps its folds */
enum { LOOK_FIRST, LOOK_OWN, LOOK_WORLDS, LOOK_WHOLE, NLOOKS };
#define LOOK_NOW LOOK_WHOLE               /* what a new tune gets */
#define MANNERED(m) .feel = MANNER_##m, .bass = MANNER_##m
static const profile_t PROFILE[NLOOKS][NVIBES] = {
    [LOOK_FIRST] = {
        [VIBE_BIG_ROOM] = {1260, MOOD_MOODY, 5, 42, 0, FEEL_DRIVE, BASS_OFFBEAT, {2100.0f, 1.4f, 0.5f, SND_AS_BEFORE},
            {50, 50, 50, 50,   66, 66, 0, 14,   0, 6, 0, 22,   4, 40, 36, 50,   18, 22, 0, 26,   40, 55, 46, 66,   78, 74, 66, 36,   50, 16, 14, 100}},
        [VIBE_BLACK_FUR] = {840, MOOD_MIDNIGHT, 2, 32, 0, FEEL_SLOW, BASS_HOLD, {1500.0f, 1.25f, 0.6f, SND_AS_BEFORE},
            {50, 50, 50, 50,   44, 50, 16, 34,   10, 26, 6, 16,   20, 58, 58, 26,   12, 30, 0, 24,   42, 55, 68, 20,   80, 70, 74, 42,   40, 20, 6, 100}},
        [VIBE_RUST_CLAWS] = {1000, MOOD_SPOOKY, 0, 54, 18, FEEL_JAGGED, BASS_PULSE, {1150.0f, 1.5f, 0.9f, SND_AS_BEFORE},
            {50, 50, 50, 50,   80, 36, 22, 30,   40, 50, 14, 38,   0, 26, 20, 54,   46, 28, 67, 8,   28, 45, 32, 36,   66, 60, 92, 36,   66, 30, 44, 75}},
        [VIBE_SUNBEAM] = {920, MOOD_SUNNY, 7, 36, 34, FEEL_GENTLE, BASS_LOPE, {3000.0f, 1.25f, 0.1f, SND_AS_BEFORE},
            {50, 50, 50, 50,   14, 30, 34, 26,   0, 0, 2, 8,   8, 46, 52, 26,   14, 16, 1, 34,   38, 30, 54, 10,   82, 74, 62, 38,   45, 24, 8, 100}},
        [VIBE_3AM] = {1180, MOOD_MIDNIGHT, 9, 38, 0, FEEL_DRIVE, BASS_HOLD, {2400.0f, 0.92f, 0.2f, SND_AS_BEFORE},
            {50, 50, 50, 50,   8, 40, 58, 10,   0, 2, 4, 12,   2, 48, 50, 30,   24, 16, 34, 40,   52, 55, 64, 30,   78, 80, 62, 38,   50, 30, 16, 100}},
        [VIBE_TOY_BOX] = {1320, MOOD_SUNNY, 0, 50, 20, FEEL_GENTLE, BASS_LOPE, {3200.0f, 1.3f, 0.1f, SND_AS_BEFORE},
            {50, 50, 50, 50,   24, 12, 40, 6,   0, 0, 0, 14,   0, 20, 22, 60,   30, 6, 34, 12,   26, 40, 30, 16,   84, 80, 60, 24,   50, 34, 22, 100}},
        [VIBE_RAINY_WINDOW] = {760, MOOD_COZY, 10, 26, 24, FEEL_SLOW, BASS_HOLD, {1600.0f, 1.08f, 0.2f, SND_AS_BEFORE},
            {50, 50, 50, 50,   28, 44, 6, 22,   0, 4, 20, 6,   26, 60, 64, 14,   12, 22, 0, 48,   44, 70, 78, 12,   78, 72, 66, 46,   36, 14, 6, 100}},
        [VIBE_LASER] = {1360, MOOD_MOODY, 4, 58, 8, FEEL_DRIVE, BASS_PULSE, {900.0f, 1.4f, 0.8f, SND_AS_BEFORE},
            {50, 50, 50, 50,   92, 22, 6, 24,   14, 26, 2, 62,   0, 30, 22, 72,   20, 30, 0, 6,   34, 55, 26, 44,   74, 64, 84, 26,   58, 26, 28, 100}},
    },
    /* each with a sound, a touch and a way of playing of its own. What each is after, and what would spoil it: docs/implementation/VIBES.md */
    [LOOK_OWN] = {
        [VIBE_BIG_ROOM] = {.bpm10 = 1260, .mood = MOOD_MOODY, .key = 5, .zoom = 42, MANNERED(BIG_ROOM),
            .snd = {2500.0f, 1.1f, 0.65f, .lead = {0.75f, 0.35f, 2.0f}, .spark = {2.0f, 0.3f, -0.3f, 0.8f, 0.3f},
                .chord = {900.0f, 1.3f, 0.35f, 0.9955f, 1.0045f, 0.00008f, 0.0002f, 0.5f}, .bass = {0.2f, 0.8f, 0.6f, 0.4f, 0.004f}, .dark = 0.6f},
            .p = {50, 50, 50, 50,   66, 80, 0, 16,   0, 8, 0, 20,   16, 44, 46, 34,   16, 20, 0, 24,   42, 56, 62, 74,   88, 68, 72, 42,   46, 14, 6, 100}},
        [VIBE_BLACK_FUR] = {.bpm10 = 780, .mood = MOOD_MIDNIGHT, .key = 2, .zoom = 30, MANNERED(BLACK_FUR),
            .snd = {1000.0f, 1.0f, 0.85f, .lead = {0.45f, 0.3f, 1.0f}, .spark = {1.0f, 0.2f, -0.2f, 0.2f, 0.4f},
                .chord = {260.0f, 0.9f, -0.5f, 0.996f, 1.004f, 0.00005f, 0.0002f, 0.7f}, .bass = {-0.1f, 0.6f, 0.85f, 0.15f, 0.0004f}, .dark = 0.3f},
            .p = {50, 50, 50, 50,   60, 36, 10, 62,   26, 34, 4, 22,   10, 62, 50, 34,   10, 24, 60, 8,   24, 55, 54, 10,   80, 52, 84, 48,   34, 20, 4, 100}},
        [VIBE_RUST_CLAWS] = {.bpm10 = 1040, .mood = MOOD_SPOOKY, .key = 0, .zoom = 54, .swing = 12, MANNERED(RUST_CLAWS),
            .snd = {1250.0f, 1.0f, 1.0f, .lead = {0.0f, 0.75f, 5.0f}, .spark = {7.0f, 0.75f, 0.2f, 1.2f, -1.2f},
                .chord = {1300.0f, 0.5f, -1.0f, 0.99f, 1.01f, 0.004f, 0.0012f, 0.2f}, .bass = {0.5f, 1.6f, 0.45f, 0.55f, 0.02f}, .dark = 0.8f},
            .p = {50, 50, 50, 50,   84, 22, 34, 34,   46, 56, 16, 44,   0, 24, 18, 52,   46, 30, 67, 0,   18, 20, 30, 24,   66, 60, 88, 50,   66, 26, 40, 75}},
        [VIBE_SUNBEAM] = {.bpm10 = 880, .mood = MOOD_SUNNY, .key = 7, .zoom = 36, .swing = 46, MANNERED(SUNBEAM),
            .snd = {2300.0f, 0.88f, 0.1f, .lead = {0.2f, 0.4f, 1.0f}, .spark = {4.0f, 0.45f, -0.1f, 0.3f, 0.0f},
                .chord = {1100.0f, 1.4f, 0.6f, 0.998f, 1.002f, 0.0014f, 0.0009f, 0.1f}, .bass = {0.9f, 0.9f, 0.45f, 0.55f, 0.004f}, .dark = 0.45f},
            .p = {50, 50, 50, 50,   10, 34, 56, 10,   0, 6, 2, 6,   6, 58, 52, 34,   62, 14, 0, 30,   16, 40, 40, 6,   84, 58, 68, 54,   40, 20, 4, 100}},
        [VIBE_3AM] = {.bpm10 = 1080, .mood = MOOD_MIDNIGHT, .key = 9, .zoom = 34, MANNERED(3AM),
            .snd = {1900.0f, 1.32f, 0.0f, .lead = {0.0f, 0.9f, 3.0f}, .spark = {3.0f, 0.0f, -0.4f, 1.8f, -1.2f},
                .chord = {200.0f, 1.0f, -0.95f, 0.9985f, 1.0015f, 0.00004f, 0.0004f, 0.1f}, .bass = {0.6f, 0.5f, 0.2f, 0.8f, 0.02f}, .dark = 0.7f},
            .p = {50, 50, 50, 50,   96, 0, 0, 0,   0, 4, 0, 26,   2, 26, 12, 22,   20, 0, 0, 0,   20, 0, 12, 0,   92, 78, 76, 22,   46, 24, 14, 100}},
        [VIBE_TOY_BOX] = {.bpm10 = 1320, .mood = MOOD_SUNNY, .key = 0, .zoom = 48, .swing = 26, MANNERED(TOY_BOX),
            .snd = {3400.0f, 0.8f, 0.15f, .lead = {0.0f, 0.5f, 4.0f}, .spark = {5.0f, 0.6f, 0.0f, 0.6f, -0.8f},
                .chord = {1700.0f, 1.1f, -1.0f, 0.9975f, 1.0025f, 0.006f, 0.0025f, 0.0f}, .bass = {1.1f, 1.2f, 0.15f, 0.85f, 0.02f}, .dark = 0.7f},
            .p = {50, 50, 50, 50,   18, 6, 58, 0,   0, 0, 0, 8,   0, 22, 18, 44,   30, 0, 34, 0,   10, 20, 18, 0,   84, 66, 74, 56,   48, 34, 14, 100}},
        [VIBE_RAINY_WINDOW] = {.bpm10 = 700, .mood = MOOD_COZY, .key = 10, .zoom = 24, MANNERED(RAINY_WINDOW),
            .snd = {900.0f, 0.73f, 0.0f, .lead = {0.55f, 0.1f, 2.0f}, .spark = {2.0f, 0.5f, -0.2f, 1.8f, 0.5f},
                .chord = {420.0f, 1.5f, 0.6f, 0.9975f, 1.0025f, 0.00004f, 0.00008f, 0.5f}, .bass = {0.0f, 0.2f, 0.8f, 0.2f, 0.001f}, .dark = 0.25f},
            .p = {50, 50, 50, 50,   24, 20, 0, 12,   0, 0, 8, 0,   38, 66, 72, 4,   8, 16, 0, 42,   46, 84, 84, 0,   80, 66, 60, 54,   30, 6, 0, 100}},
        [VIBE_LASER] = {.bpm10 = 1380, .mood = MOOD_MOODY, .key = 4, .zoom = 60, .swing = 0, MANNERED(LASER),
            .snd = {750.0f, 1.24f, 0.9f, .lead = {0.2f, 0.85f, 3.0f}, .spark = {3.0f, 0.1f, 0.3f, 1.6f, -1.6f},
                .chord = {2200.0f, 0.6f, 0.2f, 0.993f, 1.007f, 0.004f, 0.0015f, 0.0f}, .bass = {0.2f, 0.7f, 0.35f, 0.65f, 0.01f}, .dark = 0.6f},
            .p = {50, 50, 50, 50,   70, 10, 0, 26,   6, 34, 0, 80,   0, 26, 14, 72,   14, 34, 0, 0,   26, 55, 16, 46,   88, 72, 82, 60,   56, 30, 18, 100}},
    },
    [LOOK_WORLDS] = {
        [VIBE_BIG_ROOM] = {.bpm10 = 1240, .mood = MOOD_MOODY, .key = 5, .zoom = 44, MANNERED(BIG_ROOM_2),
            .snd = {3000.0f, 0.88f, 0.6f, .lead = {0.6f, 0.4f, 2.0f}, .spark = {1.0f, 0.2f, 0.0f, 1.0f, -0.3f},
                .chord = {1000.0f, 1.2f, 0.4f, 0.9965f, 1.0035f, 0.00015f, 0.0003f, 0.7f}, .bass = {0.8f, 0.9f, 0.6f, 0.4f, 0.006f}, .dark = 0.5f,
                .voice = {.body = 0.75f, .twin = 0.005f, .drive = 1.2f, .talk = 0.5f, .room = 0.15f}},
            .p = {50, 50, 50, 50,   64, 70, 0, 26,   0, 28, 6, 22,   8, 46, 44, 46,   16, 18, 0, 22,   34, 56, 54, 66,   92, 84, 78, 52,   46, 14, 6, 100}},
        [VIBE_3AM] = {.bpm10 = 940, .mood = MOOD_MIDNIGHT, .key = 3, .zoom = 44, .swing = 24, MANNERED(3AM_2),
            .snd = {2000.0f, 1.49f, 0.1f, .lead = {0.15f, 0.6f, 1.0f}, .spark = {3.0f, 0.35f, -0.2f, 1.1f, -0.4f},
                .chord = {760.0f, 1.4f, 0.55f, 0.9978f, 1.0022f, 0.0012f, 0.0007f, 0.15f}, .bass = {1.1f, 0.6f, 0.5f, 0.5f, 0.003f}, .dark = 0.4f,
                .voice = {.body = 0.6f, .twin = 0.002f, .drive = 0.5f, .scoop = 0.35f, .room = 0.08f}},
            .p = {50, 50, 50, 50,   58, 22, 8, 20,   0, 30, 10, 10,   5, 34, 24, 56,   34, 12, 0, 14,   18, 55, 34, 14,   84, 68, 84, 56,   44, 24, 8, 100}},
        [VIBE_RAINY_WINDOW] = {.bpm10 = 700, .mood = MOOD_COZY, .key = 10, .zoom = 24, MANNERED(RAINY_WINDOW),
            .snd = {900.0f, 0.73f, 0.0f, .lead = {0.55f, 0.1f, 2.0f}, .spark = {2.0f, 0.5f, -0.2f, 1.8f, 0.5f},
                .chord = {420.0f, 1.5f, 0.6f, 0.9975f, 1.0025f, 0.00004f, 0.00008f, 0.5f}, .bass = {0.0f, 0.2f, 0.8f, 0.2f, 0.001f}, .dark = 0.25f, .deep = 2.4f},
            .p = {50, 50, 50, 50,   24, 20, 0, 12,   0, 0, 8, 0,   38, 66, 72, 4,   8, 16, 0, 42,   46, 84, 84, 0,   80, 66, 60, 54,   30, 6, 0, 100}},
#define UNDER_THE_SOFA .bpm10 = 920, .mood = MOOD_SPOOKY, .key = 9, .zoom = 40, .swing = 30, .feel = MANNER_SOFA, \
            .snd = {1800.0f, 0.74f, 1.0f, .lead = {0.35f, 0.2f, 3.0f}, .spark = {7.0f, 0.3f, -0.2f, 1.4f, 0.8f}, \
                .chord = {480.0f, 0.7f, 0.15f, 0.9955f, 1.0045f, 0.00008f, 0.0002f, 0.9f}, .bass = {1.4f, 1.0f, 0.75f, 0.35f, 0.0007f}, .dark = 0.3f, \
                .voice = {.body = 0.85f, .twin = 0.008f, .drive = 2.5f, .talk = 1.6f, .scoop = 2.5f, .room = 0.4f}}, \
            .p = {50, 50, 50, 50,   10, 26, 24, 0,   4, 36, 12, 34,   16, 54, 58, 22,   12, 26, 34, 34,   30, 70, 54, 0,   84, 68, 82, 58,   40, 22, 6, 100}
        [VIBE_SOFA] = {UNDER_THE_SOFA, .bass = MANNER_SOFA},
    },
    [LOOK_WHOLE] = {
        [VIBE_SOFA] = {UNDER_THE_SOFA, .bass = MANNER_SOFA_2},
#undef UNDER_THE_SOFA
    },
};
/* the look a vibe has when it is asked for in this one: it can't be older than the vibe is */
static inline uint32_t look_of(uint32_t look, uint32_t vibe) { return vibe >= SAVE_FIRST_VIBES && look < LOOK_WORLDS ? (uint32_t)LOOK_WORLDS : look % NLOOKS; }
static inline const profile_t *profile(uint32_t look, uint32_t vibe)
{
    vibe %= NVIBES;
    look = look_of(look, vibe);
    while (look && !PROFILE[look][vibe].bpm10)
        look--;
    return &PROFILE[look][vibe];
}

#define NSHELF 8u
static const uint8_t SHELF[NLOOKS][NSHELF] = {
    {VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM, VIBE_3AM, VIBE_TOY_BOX, VIBE_RAINY_WINDOW, VIBE_LASER},
    {VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM, VIBE_3AM, VIBE_TOY_BOX, VIBE_RAINY_WINDOW, VIBE_LASER},
    {VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM, VIBE_3AM, VIBE_SOFA, VIBE_RAINY_WINDOW, VIBE_LASER},
    {VIBE_BIG_ROOM, VIBE_BLACK_FUR, VIBE_RUST_CLAWS, VIBE_SUNBEAM, VIBE_3AM, VIBE_SOFA, VIBE_RAINY_WINDOW, VIBE_LASER},
};
static inline uint32_t shelf_next(uint32_t look, uint32_t vibe, int32_t d)       /* the one beside it. TOY BOX, when it is not there any more, is where it stood */
{
    uint32_t at;
    for (at = 0; at < NSHELF - 1u && SHELF[look][at] != vibe && SHELF[LOOK_FIRST][at] != vibe; at++)
        ;
    return SHELF[look][(at + (d > 0 ? 1u : NSHELF - 1u)) % NSHELF];
}
static const char *const MOOD_NAME[NMOODS] = {"MOODY", "MIDNIGHT", "SPOOKY", "SUNNY", "COZY"};
static const char *const KEY_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

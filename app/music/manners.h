/* SPDX-License-Identifier: GPL-3.0-only */
/* Manners: how the band behaves in a vibe. The engine (band.c) knows how to write a tune, tell it, and share it out between four players. What kind of
 * tune, how it is touched, who keeps quiet and how far it may go is here, a row each, and nowhere in the engine is there an "if it is this vibe".
 *
 * A mind says which manner it was made in, by number, so: numbers never move, new ones go at the end, and once a build with a row has been public that row
 * never changes (a better one is another number). The first four are the ones of the first living band, one a feel, as it had them.
 * How to add one: docs/implementation/VIBES.md. Included by band.c only. */
#pragma once

typedef struct {
    /* the tunes he thinks of */
    uint8_t gap[8];                      /* how far apart notes start, in steps: a bar is filled with these */
    uint8_t two;                         /* % of them that take two bars */
    uint8_t rest[4];                     /* the breath at the end, steps: at least, and up to how many more. For two bars, then for one */
    uint8_t shape[6];                    /* SHAPE_*, one is drawn */
    uint8_t wide[2];                     /* how many notes of the mood from low to high: at least, and up to how many more */
    uint8_t stuck;                       /* % of notes that are the one before again */
    uint8_t reg[2];                      /* how high he sits: at least, and up to how many more */
    uint8_t late;                        /* steps, when he is late */
    uint16_t tell;                       /* the ways of telling it, a bit each (band.c BY_ONE). T_ROUND, T_ANSWER, T_HANG tell it plainly: at least one of those */
    /* how the evening goes */
    uint8_t opens;                       /* the part it begins with (MUS_SECTIONS) */
    uint8_t in[3];                       /* and when G, Zed and Mr. Pickles come in there: 0 .. 3, in two bars */
    uint8_t slow;                        /* only every other phrase brings something new */
    uint8_t calm, lively;                /* parts of the song from this lively (0) to this (4) */
    uint8_t lift;                        /* % of what a part does to ZOOMIES */
    uint8_t drops;                       /* Mr. Pickles may come through by himself */
    uint8_t stay[8];                     /* how long chords last, drawn from these (band.c STAY) */
    /* G */
    uint8_t kind;                        /* BASS_*: how long his notes are */
    uint16_t fig[4];                     /* his figures, a bar of sixteenths */
    uint8_t pair;                        /* the second of two bars is another of his figures: he says a thing, and turns it over */
    uint8_t oom;                         /* the second half of a bar is on the fifth */
    uint8_t g[5][4];                     /* G_*, by how lively it is. The first in the middle row is what you hear first */
    uint8_t front;                       /* the tune is his. Pancake answers him, and has it only while G rests (band.c g_leads) */
    uint8_t whole;                       /* and in every key it is the same tune: none of it is folded up an octave to keep it from going low */
    uint8_t slur;                        /* % of its place a note of three steps or more fills: over 100 it is tied to the next. 0: touch_g, as the short ones */
    /* Zed */
    uint8_t z[5][4];                     /* ZED_*, the same */
    int8_t up;                           /* steps of the mood from where she usually is */
    /* Mr. Pickles */
    uint8_t dog;                         /* DOG_*, a bit each */
    uint16_t comp[2];                    /* 0: he holds the chord. Or he plays it here in the bar, */
    uint8_t comp_len;                    /* for this many steps */
    int8_t mid;                          /* the middle of his hands, from the key */
    /* touch, for the sound and for MIDI alike */
    uint8_t touch, touch_g, touch_z;     /* how much of its place a note fills, %: he, G; hers in ticks */
    uint8_t accent;                      /* % : 0 every note the same .. 200 the strong ones shout */
    uint8_t ghost;                       /* how much livelier it has to be before the quiet notes in between come */
} manner_t;

#define ALL_SHAPES {SHAPE_ARCH, SHAPE_DIP, SHAPE_RISE, SHAPE_FALL, SHAPE_PIVOT, SHAPE_STAIR}
#define G_AS_BEFORE {{G_FEW, G_PEDAL, G_PLAIN, G_FEW}, {G_PLAIN, G_FEW, G_TALK, G_PEDAL}, {G_PLAIN, G_TALK, G_WALK, G_LOCK}, {G_TALK, G_LOCK, G_WALK, G_PLAIN}, {G_LOCK, G_PLAIN, G_TALK, G_PEDAL}}
#define Z_AS_BEFORE {{ZED_BELL, ZED_HUSH, ZED_ECHO, ZED_BELL}, {ZED_ECHO, ZED_BELL, ZED_COUNTER, ZED_HUSH}, {ZED_ECHO, ZED_COUNTER, ZED_BELL, ZED_TWIN}, {ZED_LACE, ZED_ECHO, ZED_TWIN, ZED_COUNTER}, {ZED_LACE, ZED_TWIN, ZED_ECHO, ZED_LACE}}
enum { T_ROUND = 1, T_ANSWER = 2, T_HANG = 4, T_CLIMB = 1 << 3, T_STRETCH = 1 << 4, T_BONES = 1 << 5, T_MIRROR = 1 << 6, T_THREES = 1 << 7, T_WAIT = 1 << 8, T_DRESS = 1 << 9, T_DRUM = 1 << 10, T_OTHER = 1 << 11, T_ALL = 0xFFF };
enum { D_FULL = 1 << DOG_FULL, D_SEVEN = 1 << DOG_SEVEN, D_OPEN = 1 << DOG_OPEN, D_BREATHE = 1 << DOG_BREATHE, D_ALL = 15 };
/* what the first four share. (Their figures go by the vibe's BASS_*, not by the manner) */
#define FIRST_TUNES(l) .shape = ALL_SHAPES, .wide = {2, 4}, .reg = {4, 4}, .rest = {6, 5, 3, 3}, .late = l, .tell = T_ALL
#define FIRST_BAND .opens = 1, .in = {1, 2, 0}, .calm = 0, .lively = 4, .lift = 100, .drops = 1, .g = G_AS_BEFORE, .z = Z_AS_BEFORE, .dog = D_ALL, .mid = 6, .touch = 88, .accent = 100

static const manner_t MANNER[MANNERS] = {
    [FEEL_DRIVE] = {.gap = {3, 3, 2, 4, 3, 6, 2, 3}, .two = 35, FIRST_TUNES(1), .stay = {0, 0, 3, 4, 2, 0, 1, 3}, FIRST_BAND},
    [FEEL_SLOW] = {.gap = {4, 6, 4, 8, 2, 6, 4, 3}, .two = 65, FIRST_TUNES(2), .slow = 1, .stay = {0, 1, 5, 0, 3, 4, 1, 0}, FIRST_BAND},
    [FEEL_JAGGED] = {.gap = {1, 3, 2, 5, 3, 1, 4, 2}, .two = 35, FIRST_TUNES(1), .stay = {1, 5, 0, 3, 5, 4, 1, 2}, FIRST_BAND},
    [FEEL_GENTLE] = {.gap = {2, 4, 2, 4, 3, 6, 2, 4}, .two = 50, FIRST_TUNES(2), .stay = {0, 2, 0, 4, 3, 2, 0, 3}, FIRST_BAND},

    /* expansive, driving: long notes that sing over a pulse, G always off the beat, big slow chords, and it builds until he comes through */
    [MANNER_BIG_ROOM] = {.gap = {6, 3, 3, 4, 6, 3, 4, 8}, .two = 75, .rest = {4, 4, 2, 3}, .shape = {SHAPE_ARCH, SHAPE_RISE, SHAPE_ARCH, SHAPE_PIVOT, SHAPE_RISE, SHAPE_STAIR}, .wide = {3, 3},
        .reg = {5, 3}, .late = 1, .tell = T_ROUND | T_ANSWER | T_CLIMB | T_MIRROR | T_THREES | T_WAIT | T_OTHER, .opens = 2, .in = {0, 2, 0}, .calm = 1, .lively = 4, .lift = 120, .drops = 1, .stay = {0, 0, 5, 3, 1, 0, 5, 1},
        .kind = BASS_OFFBEAT, .fig = {R(2, 2, 2, 2), R(2, 2, 2, 6), R(2, 2, 2, 2), R(2, 2, 2, 3)},
        .g = {{G_FEW, G_PEDAL, G_FEW, G_PLAIN}, {G_PLAIN, G_PEDAL, G_PLAIN, G_FEW}, {G_PLAIN, G_PEDAL, G_PLAIN, G_WALK}, {G_PLAIN, G_PEDAL, G_WALK, G_PLAIN}, {G_PLAIN, G_PEDAL, G_PLAIN, G_PEDAL}},
        .z = {{ZED_HUSH, ZED_BELL, ZED_HUSH, ZED_ECHO}, {ZED_ECHO, ZED_COUNTER, ZED_BELL, ZED_ECHO}, {ZED_COUNTER, ZED_ECHO, ZED_TWIN, ZED_COUNTER}, {ZED_LACE, ZED_TWIN, ZED_COUNTER, ZED_LACE}, {ZED_LACE, ZED_TWIN, ZED_LACE, ZED_TWIN}},
        .up = 0, .dog = D_FULL | D_OPEN | D_SEVEN, .mid = 7, .touch = 98, .touch_g = 70, .touch_z = 18, .accent = 80, .ghost = 14},

    /* slow, heavy: few notes, low, each with its weight behind it. The half bar is what you nod to. Nothing sparkles for long */
    [MANNER_BLACK_FUR] = {.gap = {4, 8, 6, 4, 10, 6, 4, 8}, .two = 90, .rest = {8, 5, 5, 3}, .shape = {SHAPE_FALL, SHAPE_DIP, SHAPE_FALL, SHAPE_PIVOT, SHAPE_ARCH, SHAPE_FALL}, .wide = {2, 3},
        .reg = {2, 2}, .late = 2, .tell = T_ANSWER | T_HANG | T_STRETCH | T_BONES | T_WAIT | T_OTHER, .opens = 1, .in = {0, 3, 1}, .slow = 1, .calm = 0, .lively = 3, .lift = 60, .stay = {5, 1, 0, 5, 1, 3, 5, 0},
        .kind = BASS_HOLD, .fig = {R(8, 0, 2, 0), R(8, 0, 2, 0), R(8, 0, 3, 0), R(9, 0, 2, 0)},
        .g = {{G_FEW, G_PEDAL, G_FEW, G_PEDAL}, {G_PLAIN, G_FEW, G_PEDAL, G_PLAIN}, {G_PLAIN, G_PEDAL, G_WALK, G_PLAIN}, {G_PLAIN, G_WALK, G_PEDAL, G_LOCK}, {G_PLAIN, G_LOCK, G_PEDAL, G_PLAIN}},
        .z = {{ZED_HUSH, ZED_HUSH, ZED_BELL, ZED_HUSH}, {ZED_HUSH, ZED_BELL, ZED_HUSH, ZED_COUNTER}, {ZED_COUNTER, ZED_HUSH, ZED_BELL, ZED_ECHO}, {ZED_COUNTER, ZED_ECHO, ZED_BELL, ZED_COUNTER}, {ZED_ECHO, ZED_COUNTER, ZED_TWIN, ZED_ECHO}},
        .up = -3, .dog = D_OPEN | D_FULL, .mid = 0, .touch = 85, .touch_g = 94, .touch_z = 30, .accent = 140, .ghost = 40},

    /* rough machines: short, uneven, hammered. A thing gets stuck, jerks loose, and goes on. The chords are a press coming down */
    [MANNER_RUST_CLAWS] = {.gap = {1, 3, 2, 5, 3, 1, 4, 2}, .two = 25, .rest = {4, 5, 2, 4}, .shape = {SHAPE_PIVOT, SHAPE_DIP, SHAPE_STAIR, SHAPE_PIVOT, SHAPE_FALL, SHAPE_PIVOT}, .wide = {3, 3}, .stuck = 25,
        .reg = {3, 3}, .late = 1, .tell = T_ROUND | T_HANG | T_MIRROR | T_THREES | T_DRUM | T_DRESS, .opens = 2, .in = {1, 0, 2}, .calm = 1, .lively = 4, .lift = 100, .drops = 1, .stay = {5, 5, 1, 3, 5, 1, 5, 0},
        .kind = BASS_PULSE, .fig = {R(A, 9, 2, 8), R(9, 2, 4, A), R(A, 1, 2, 9), R(C, 2, 9, 2)},
        .g = {{G_FEW, G_PLAIN, G_FEW, G_PEDAL}, {G_PLAIN, G_PEDAL, G_TALK, G_FEW}, {G_PLAIN, G_LOCK, G_PEDAL, G_TALK}, {G_LOCK, G_PLAIN, G_PEDAL, G_LOCK}, {G_LOCK, G_PLAIN, G_LOCK, G_PEDAL}},
        .z = {{ZED_TICK, ZED_HUSH, ZED_BELL, ZED_TICK}, {ZED_TICK, ZED_ECHO, ZED_BELL, ZED_TICK}, {ZED_TICK, ZED_ECHO, ZED_BELL, ZED_ECHO}, {ZED_LACE, ZED_TICK, ZED_ECHO, ZED_TICK}, {ZED_LACE, ZED_TICK, ZED_LACE, ZED_ECHO}},
        .up = -2, .dog = D_OPEN | D_FULL, .comp = {R(1, 0, 0, 2), R(0, 0, 9, 0)}, .comp_len = 1, .mid = 2, .touch = 45, .touch_g = 80, .touch_z = 8, .accent = 150, .ghost = 6},

    /* a warm floor: unhurried, a little behind the beat, everybody leaning on everybody. He plays round chords and lets go of them */
    [MANNER_SUNBEAM] = {.gap = {2, 3, 3, 4, 6, 2, 5, 3}, .two = 80, .rest = {7, 5, 4, 3}, .shape = {SHAPE_ARCH, SHAPE_FALL, SHAPE_ARCH, SHAPE_STAIR, SHAPE_DIP, SHAPE_FALL}, .wide = {2, 3},
        .reg = {4, 3}, .late = 1, .tell = T_ANSWER | T_CLIMB | T_MIRROR | T_WAIT | T_DRESS | T_OTHER, .opens = 2, .in = {1, 3, 0}, .calm = 1, .lively = 3, .lift = 60, .stay = {0, 0, 2, 4, 0, 3, 2, 0},
        .kind = BASS_LOPE, .fig = {R(8, 1, 2, 0), R(9, 0, 2, 1), R(8, 0, 9, 0), R(8, 1, 0, 2)},
        .g = {{G_FEW, G_PLAIN, G_FEW, G_WALK}, {G_PLAIN, G_WALK, G_TALK, G_PLAIN}, {G_WALK, G_TALK, G_PLAIN, G_WALK}, {G_WALK, G_TALK, G_PLAIN, G_TALK}, {G_TALK, G_WALK, G_PLAIN, G_LOCK}},
        .z = {{ZED_HUSH, ZED_BELL, ZED_COUNTER, ZED_HUSH}, {ZED_COUNTER, ZED_HUSH, ZED_ECHO, ZED_COUNTER}, {ZED_COUNTER, ZED_ECHO, ZED_TWIN, ZED_COUNTER}, {ZED_TWIN, ZED_COUNTER, ZED_ECHO, ZED_TWIN}, {ZED_TWIN, ZED_ECHO, ZED_COUNTER, ZED_LACE}},
        .up = -1, .dog = D_SEVEN | D_OPEN | D_FULL, .comp = {R(8, 0, 1, 0), R(8, 0, 2, 0)}, .comp_len = 4, .mid = 6, .touch = 74, .touch_g = 80, .touch_z = 24, .accent = 90, .ghost = 24},

    /* wide awake: one thought, short and close up, again, and again, then nothing, then again. No chords to lean on, a clock, a heartbeat. It never lands softly */
    [MANNER_3AM] = {.gap = {1, 5, 2, 7, 3, 9, 1, 6}, .two = 85, .rest = {8, 7, 5, 4}, .shape = {SHAPE_PIVOT, SHAPE_PIVOT, SHAPE_DIP, SHAPE_PIVOT, SHAPE_STAIR, SHAPE_RISE}, .wide = {2, 4}, .stuck = 45,
        .reg = {4, 4}, .late = 1, .tell = T_HANG | T_ROUND | T_ANSWER | T_MIRROR | T_THREES | T_WAIT | T_DRUM, .opens = 5, .in = {2, 0, 0}, .calm = 1, .lively = 3, .lift = 60, .stay = {5, 5, 5, 1, 5, 3, 5, 1},
        .kind = BASS_LOPE, .fig = {R(9, 0, 0, 0), R(9, 0, 0, 0), R(9, 0, 0, 2), R(8, 0, 0, 9)},
        .g = {{G_FEW, G_PEDAL, G_FEW, G_PEDAL}, {G_PEDAL, G_FEW, G_PEDAL, G_PLAIN}, {G_PEDAL, G_PLAIN, G_TALK, G_PEDAL}, {G_PEDAL, G_TALK, G_PLAIN, G_LOCK}, {G_PEDAL, G_LOCK, G_TALK, G_PLAIN}},
        .z = {{ZED_TICK, ZED_HUSH, ZED_TICK, ZED_BELL}, {ZED_TICK, ZED_HUSH, ZED_ECHO, ZED_TICK}, {ZED_TICK, ZED_ECHO, ZED_HUSH, ZED_TICK}, {ZED_TICK, ZED_ECHO, ZED_TICK, ZED_BELL}, {ZED_TICK, ZED_ECHO, ZED_TICK, ZED_ECHO}},
        .up = 2, .dog = D_OPEN | D_BREATHE, .mid = 0, .touch = 42, .touch_g = 45, .touch_z = 6, .accent = 130, .ghost = 60},

    /* quick, silly: little hops, oom and pah, a different chord every bar, and she runs into the next bar. Nothing hangs in the air */
    [MANNER_TOY_BOX] = {.gap = {2, 2, 1, 3, 2, 1, 2, 4}, .two = 45, .rest = {4, 4, 2, 3}, .shape = {SHAPE_STAIR, SHAPE_ARCH, SHAPE_RISE, SHAPE_STAIR, SHAPE_PIVOT, SHAPE_DIP}, .wide = {4, 3},
        .reg = {6, 2}, .late = 1, .tell = T_ROUND | T_ANSWER | T_CLIMB | T_MIRROR | T_DRESS | T_DRUM | T_OTHER, .opens = 2, .in = {0, 1, 0}, .calm = 1, .lively = 4, .lift = 80, .drops = 1, .stay = {2, 2, 4, 2, 2, 0, 2, 4},
        .kind = BASS_PULSE, .fig = {R(8, 0, 8, 0), R(8, 0, 8, 2), R(8, 0, 8, 0), R(8, 0, A, 0)}, .oom = 1,
        .g = {{G_PLAIN, G_FEW, G_PLAIN, G_WALK}, {G_PLAIN, G_WALK, G_PLAIN, G_PLAIN}, {G_PLAIN, G_WALK, G_PLAIN, G_TALK}, {G_PLAIN, G_WALK, G_PLAIN, G_LOCK}, {G_PLAIN, G_WALK, G_PLAIN, G_WALK}},
        .z = {{ZED_RUN, ZED_BELL, ZED_ECHO, ZED_RUN}, {ZED_RUN, ZED_ECHO, ZED_BELL, ZED_RUN}, {ZED_RUN, ZED_ECHO, ZED_TWIN, ZED_RUN}, {ZED_RUN, ZED_TWIN, ZED_ECHO, ZED_LACE}, {ZED_RUN, ZED_TWIN, ZED_LACE, ZED_RUN}},
        .up = 2, .dog = D_FULL | D_SEVEN, .comp = {R(0, 8, 0, 8), R(0, 8, 0, 9)}, .comp_len = 1, .mid = 9, .touch = 48, .touch_g = 75, .touch_z = 8, .accent = 120, .ghost = 0},

    /* soft, slow: a few long notes with room round them, low chords that hardly move, and now and then a drop. It is never in a hurry, however long it goes on */
    [MANNER_RAINY_WINDOW] = {.gap = {6, 8, 4, 10, 6, 7, 8, 5}, .two = 95, .rest = {8, 5, 5, 3}, .shape = {SHAPE_FALL, SHAPE_ARCH, SHAPE_FALL, SHAPE_DIP, SHAPE_ARCH, SHAPE_DIP}, .wide = {2, 2},
        .reg = {3, 2}, .late = 2, .tell = T_HANG | T_ANSWER | T_CLIMB | T_STRETCH | T_BONES | T_WAIT, .opens = 3, .in = {0, 1, 0}, .slow = 1, .calm = 0, .lively = 3, .lift = 30, .stay = {5, 0, 1, 5, 0, 1, 5, 0},
        .kind = BASS_HOLD, .fig = {R(8, 0, 0, 0), R(8, 0, 0, 0), R(8, 0, 0, 0), R(8, 0, 2, 0)},
        .g = {{G_FEW, G_FEW, G_PEDAL, G_FEW}, {G_FEW, G_PLAIN, G_FEW, G_PEDAL}, {G_PLAIN, G_FEW, G_WALK, G_PLAIN}, {G_PLAIN, G_WALK, G_FEW, G_PLAIN}, {G_PLAIN, G_WALK, G_FEW, G_PLAIN}},
        .z = {{ZED_DRIP, ZED_HUSH, ZED_DRIP, ZED_BELL}, {ZED_DRIP, ZED_BELL, ZED_DRIP, ZED_HUSH}, {ZED_DRIP, ZED_COUNTER, ZED_DRIP, ZED_BELL}, {ZED_DRIP, ZED_ECHO, ZED_COUNTER, ZED_DRIP}, {ZED_DRIP, ZED_ECHO, ZED_COUNTER, ZED_DRIP}},
        .up = 2, .dog = D_SEVEN | D_FULL | D_BREATHE, .mid = 4, .touch = 112, .touch_g = 98, .touch_z = 36, .accent = 60, .ghost = 70},

    /* can't stop: one bar of quick short notes, round and round over a chord that stays, and what changes is where it bites */
    [MANNER_LASER] = {.gap = {1, 2, 1, 2, 1, 2, 3, 1}, .two = 0, .rest = {2, 3, 1, 2}, .shape = {SHAPE_PIVOT, SHAPE_STAIR, SHAPE_PIVOT, SHAPE_DIP, SHAPE_RISE, SHAPE_PIVOT}, .wide = {3, 4}, .stuck = 30,
        .reg = {2, 3}, .late = 1, .tell = T_ROUND | T_CLIMB | T_MIRROR | T_THREES | T_DRUM, .opens = 5, .in = {0, 2, 0}, .calm = 2, .lively = 4, .lift = 100, .drops = 1, .stay = {5, 5, 1, 5, 5, 1, 5, 3},
        .kind = BASS_PULSE, .fig = {R(A, A, A, A), R(A, A, B, A), R(B, A, A, A), R(A, A, A, B)},
        .g = {{G_PEDAL, G_PLAIN, G_PEDAL, G_FEW}, {G_PEDAL, G_PLAIN, G_PEDAL, G_PLAIN}, {G_PLAIN, G_PEDAL, G_PLAIN, G_PEDAL}, {G_PLAIN, G_PEDAL, G_PLAIN, G_PLAIN}, {G_PLAIN, G_PEDAL, G_PLAIN, G_PEDAL}},
        .z = {{ZED_HUSH, ZED_TICK, ZED_HUSH, ZED_TICK}, {ZED_TICK, ZED_HUSH, ZED_ECHO, ZED_TICK}, {ZED_TICK, ZED_ECHO, ZED_TWIN, ZED_TICK}, {ZED_LACE, ZED_TICK, ZED_TWIN, ZED_LACE}, {ZED_LACE, ZED_TWIN, ZED_LACE, ZED_TICK}},
        .up = 1, .dog = D_FULL | D_OPEN, .comp = {R(0, 2, 0, 2), R(0, 0, 0, 2)}, .comp_len = 1, .mid = 8, .touch = 50, .touch_g = 60, .touch_z = 6, .accent = 170, .ghost = 0},

    /* ---- the third look. What each is for: docs/implementation/VIBES.md */

    /* alone in your room, and dancing: a pulse with somewhere to go, a line with body, and the chord picked out one note at a time against the four. It
     * turns over every bar or two, opens up, and comes back to what you know */
    [MANNER_BIG_ROOM_2] = {.gap = {3, 3, 2, 6, 3, 4, 3, 5}, .two = 85, .rest = {5, 4, 2, 3}, .shape = {SHAPE_ARCH, SHAPE_RISE, SHAPE_ARCH, SHAPE_DIP, SHAPE_RISE, SHAPE_FALL}, .wide = {3, 3},
        .reg = {4, 3}, .late = 1, .tell = T_ROUND | T_ANSWER | T_CLIMB | T_MIRROR | T_THREES | T_WAIT | T_OTHER, .opens = 2, .in = {0, 1, 0}, .calm = 1, .lively = 4, .lift = 110, .drops = 1, .stay = {0, 3, 0, 4, 0, 1, 3, 2},
        .kind = BASS_OFFBEAT, .fig = {R(A, 2, 2, 2), R(2, 2, A, 2), R(A, 2, 3, 2), R(2, 3, 2, 2)},
        .g = {{G_FEW, G_PEDAL, G_FEW, G_PLAIN}, {G_PLAIN, G_FEW, G_PEDAL, G_ROLL}, {G_ROLL, G_PLAIN, G_WALK, G_ROLL}, {G_ROLL, G_WALK, G_PEDAL, G_ROLL}, {G_ROLL, G_LOCK, G_ROLL, G_WALK}},
        .z = {{ZED_HUSH, ZED_BELL, ZED_REPLY, ZED_HUSH}, {ZED_REPLY, ZED_COUNTER, ZED_PLUCK, ZED_ECHO}, {ZED_PLUCK, ZED_COUNTER, ZED_PLUCK, ZED_ECHO}, {ZED_PLUCK, ZED_TWIN, ZED_PLUCK, ZED_COUNTER}, {ZED_PLUCK, ZED_LACE, ZED_TWIN, ZED_PLUCK}},
        .up = 0, .dog = D_OPEN | D_SEVEN | D_FULL, .mid = 5, .touch = 92, .touch_g = 66, .touch_z = 14, .accent = 110, .ghost = 14},

    /* one lamp on, making something: a small idea with a lilt, a reply, another go at it. Soft hands on the keys, a bass that sways, and nobody in a hurry or alone in it */
    [MANNER_3AM_2] = {.gap = {2, 3, 1, 3, 4, 3, 2, 6}, .two = 80, .rest = {7, 5, 5, 3}, .shape = {SHAPE_DIP, SHAPE_ARCH, SHAPE_STAIR, SHAPE_DIP, SHAPE_PIVOT, SHAPE_FALL}, .wide = {3, 2}, .stuck = 14,
        .reg = {4, 2}, .late = 1, .tell = T_ANSWER | T_HANG | T_ROUND | T_CLIMB | T_WAIT | T_DRESS | T_DRUM | T_OTHER, .opens = 5, .in = {1, 2, 3}, .calm = 1, .lively = 3, .lift = 50, .stay = {0, 4, 3, 0, 2, 0, 4, 3},
        .kind = BASS_LOPE, .fig = {R(8, 1, 0, 2), R(8, 0, 3, 0), R(9, 0, 2, 0), R(8, 2, 1, 0)}, .pair = 1,
        .g = {{G_FEW, G_PLAIN, G_FEW, G_PLAIN}, {G_PLAIN, G_TALK, G_FEW, G_WALK}, {G_PLAIN, G_TALK, G_WALK, G_PLAIN}, {G_TALK, G_PLAIN, G_LOCK, G_WALK}, {G_TALK, G_LOCK, G_PLAIN, G_WALK}},
        .z = {{ZED_HUSH, ZED_REPLY, ZED_BELL, ZED_HUSH}, {ZED_REPLY, ZED_HUSH, ZED_BELL, ZED_REPLY}, {ZED_REPLY, ZED_BELL, ZED_ECHO, ZED_REPLY}, {ZED_REPLY, ZED_COUNTER, ZED_ECHO, ZED_RUN}, {ZED_REPLY, ZED_ECHO, ZED_RUN, ZED_COUNTER}},
        .up = 0, .dog = D_SEVEN | D_OPEN, .comp = {R(9, 0, 2, 0), R(8, 0, 0, 1)}, .comp_len = 3, .mid = 5, .touch = 70, .touch_g = 74, .touch_z = 16, .accent = 135, .ghost = 30, .slur = 92},

    /* under the sofa: the tune is G's, down where it is dark. Short ones and long ones, then nothing; a small voice answers from far off, or doesn't */
#define UNDER_THE_SOFA .gap = {3, 1, 2, 2, 5, 3, 1, 4}, .two = 90, .rest = {6, 5, 4, 3}, .shape = {SHAPE_FALL, SHAPE_PIVOT, SHAPE_DIP, SHAPE_STAIR, SHAPE_RISE, SHAPE_PIVOT}, .wide = {3, 2}, .stuck = 18, \
        .reg = {6, 2}, .late = 1, .tell = T_ANSWER | T_ROUND | T_CLIMB | T_MIRROR | T_WAIT | T_DRUM | T_OTHER, .opens = 1, .in = {0, 2, 1}, .calm = 1, .lively = 4, .lift = 40, .stay = {5, 1, 0, 3, 5, 0, 1, 3}, \
        .kind = BASS_LOPE, .fig = {R(8, 1, 0, 2), R(9, 0, 4, 0), R(8, 0, 1, 2), R(8, 2, 0, 1)}, .front = 1, \
        .g = {{G_FEW, G_PLAIN, G_FEW, G_PEDAL}, {G_PLAIN, G_TALK, G_PEDAL, G_FEW}, {G_TALK, G_PEDAL, G_LOCK, G_PLAIN}, {G_TALK, G_LOCK, G_PEDAL, G_PLAIN}, {G_LOCK, G_TALK, G_PEDAL, G_LOCK}}, \
        .z = {{ZED_HUSH, ZED_BELL, ZED_HUSH, ZED_DRIP}, {ZED_HUSH, ZED_BELL, ZED_DRIP, ZED_HUSH}, {ZED_BELL, ZED_DRIP, ZED_REPLY, ZED_HUSH}, {ZED_REPLY, ZED_TICK, ZED_BELL, ZED_DRIP}, {ZED_TICK, ZED_REPLY, ZED_BELL, ZED_ECHO}}, \
        .up = 2, .dog = D_OPEN | D_BREATHE | D_SEVEN, .mid = 3, .touch = 96, .touch_g = 48, .touch_z = 28, .accent = 140, .ghost = 60, .slur = 106
    [MANNER_SOFA] = {UNDER_THE_SOFA},
    /* ---- the fourth look: the same, and his tune is whole. (To write one it is still MANNER_SOFA that is asked, vibes.h: a seed has the tune it had) */
    [MANNER_SOFA_2] = {UNDER_THE_SOFA, .whole = 1},
#undef UNDER_THE_SOFA
};

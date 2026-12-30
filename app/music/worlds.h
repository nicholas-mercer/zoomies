/* SPDX-License-Identifier: GPL-3.0-only */
/* What each place allows. A seed chooses among these, each choice apart from the others: so two tunes in one place share its character and not their idea.
 * Only music.c reads this. Rows are by VIBE_* (vibes.h). Changing one changes only tunes made afterwards: a kept tune has its notes in it. */
#pragma once
#include "music.h"

#define B(x) (1u << (x))
/* the four lengths: tune, sparkles, bass, and how many chords. Most hold one of them to the bar, so there is always a floor to stand on */
static const uint8_t LENGTHS[16][3] = {{16, 16, 16}, {32, 16, 16}, {32, 12, 16}, {16, 12, 16}, {12, 16, 16}, {24, 16, 16}, {16, 10, 16}, {14, 16, 16},
    {16, 16, 12}, {32, 14, 16}, {20, 16, 16}, {16, 6, 16}, {32, 7, 16}, {28, 16, 16}, {15, 10, 16}, {32, 16, 12}};

/* where in the step each part is played, in ticks (a 96th of a beat), by which quarter of the beat: before it, or after. Always the same: it is a way of
 * playing, not a mistake */
enum { GROOVE_STRAIGHT, GROOVE_LAZY, GROOVE_EAGER, GROOVE_DEEP, GROOVE_LILT, NGROOVES };
static const int8_t GROOVE[NGROOVES][NPATS][4] = {
    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    {{0, 1, 2, 2}, {2, 2, 3, 3}, {1, 2, 2, 2}, {2, 3, 4, 3}},            /* everybody a bit behind, the chords most */
    {{0, 0, -2, -1}, {0, -1, -2, -2}, {0, 0, -1, -1}, {0, -2, -4, -3}},  /* the off-beats lean forward */
    {{0, 1, 0, 1}, {-1, -1, -2, -1}, {3, 3, 3, 3}, {4, 4, 3, 4}},        /* the low end sits back, the sparkles don't */
    {{0, 3, 0, 4}, {1, 3, 1, 4}, {0, 2, 1, 3}, {1, 2, 2, 3}},            /* a skip in it */
};

typedef struct {
    uint16_t onsets, lines, lengths;     /* bits: ON_*, LINE_*, rows of LENGTHS */
    uint8_t g, zed, dog;                 /* bits: G_*, ZED_*, DOG_* */
    uint8_t pace, ways;                  /* bits: 1, 2, 4 bars a chord; bit n: n + 1 chords */
    uint8_t busy;                        /* how many of a bar's steps an even tune takes, in % */
    uint8_t glint;                       /* of the sparkles he thinks of, how many he lets out, in %: a place is as much what isn't played */
    uint8_t low, high;                   /* degrees: where the middle of the tune may lie */
    uint8_t hold[NPATS];                 /* % of the way to the next note each part holds on */
    uint8_t groove, tan;                 /* GROOVE_*; how much they change when nobody has said */
    uint8_t led;                         /* the tune is G's */
    int8_t mid;                          /* the middle of the chords, semitones from the key */
} world_t;

#define ANY_LINE 0xFFu
static const world_t WORLD[] = {
    /* BIG ROOM: a pulse, wide chords, things that answer from far off */
    {B(ON_EVEN) | B(ON_THREES) | B(ON_OFF) | B(ON_CALL) | B(ON_PULSE) | B(ON_PICKUP), ANY_LINE, B(0) | B(1) | B(2) | B(3) | B(5) | B(6) | B(9) | B(12),
     B(G_OFF) | B(G_PULSE) | B(G_LOCK) | B(G_THREES), B(ZED_BELL) | B(ZED_FOLLOW) | B(ZED_FIGURE) | B(ZED_DRIP), B(DOG_HOLD) | B(DOG_LONG) | B(DOG_HALF),
     B(1) | B(2), B(0) | B(1) | B(2) | B(3), 34, 66, 3, 8, {85, 45, 80, 95}, GROOVE_EAGER, 26, 0, 9},
    /* BLACK FUR: few notes, long ones */
    {B(ON_SPARSE) | B(ON_CALL) | B(ON_PICKUP) | B(ON_EVEN), B(LINE_FALL) | B(LINE_PEDAL) | B(LINE_LEAP) | B(LINE_RIFF) | B(LINE_WAVE) | B(LINE_ARCH),
     B(0) | B(1) | B(4) | B(5) | B(10) | B(13) | B(2), B(G_HOLD) | B(G_LOCK) | B(G_THREES) | B(G_OWN), B(ZED_BELL) | B(ZED_FOLLOW) | B(ZED_DRIP) | B(ZED_GAPS),
     B(DOG_HOLD) | B(DOG_LONG), B(1) | B(2), B(0) | B(1) | B(2) | B(3), 18, 50, 1, 6, {110, 60, 100, 100}, GROOVE_DEEP, 22, 0, 5},
    /* RUST CLAWS: machines that don't quite agree */
    {B(ON_THREES) | B(ON_RUN) | B(ON_GALLOP) | B(ON_PULSE) | B(ON_OFF) | B(ON_EVEN), B(LINE_ZIG) | B(LINE_PEDAL) | B(LINE_LEAP) | B(LINE_RIFF) | B(LINE_FALL),
     B(0) | B(3) | B(4) | B(6) | B(7) | B(8) | B(11) | B(14), B(G_LOCK) | B(G_OWN) | B(G_PULSE) | B(G_GAPS) | B(G_THREES), B(ZED_FIGURE) | B(ZED_GAPS) | B(ZED_DOUBLE) | B(ZED_DRIP),
     B(DOG_OFF) | B(DOG_BACK) | B(DOG_PUSH) | B(DOG_HOLD), B(1) | B(2), B(0) | B(1) | B(2), 48, 60, 2, 7, {55, 30, 60, 45}, GROOVE_DEEP, 36, 0, 5},
    /* SUNBEAM: a stroll. Chords with room round them */
    {B(ON_CALL) | B(ON_PICKUP) | B(ON_OFF) | B(ON_THREES) | B(ON_SPARSE) | B(ON_EVEN), ANY_LINE, B(0) | B(1) | B(2) | B(5) | B(10) | B(13) | B(4),
     B(G_WALK) | B(G_THREES) | B(G_HOLD) | B(G_GAPS), B(ZED_BELL) | B(ZED_FOLLOW) | B(ZED_GAPS) | B(ZED_DOUBLE), B(DOG_BACK) | B(DOG_LONG) | B(DOG_PUSH) | B(DOG_HALF) | B(DOG_HOLD),
     B(0) | B(1), B(1) | B(2) | B(3), 30, 55, 3, 8, {90, 45, 85, 80}, GROOVE_LAZY, 24, 0, 8},
    /* 3 AM: somebody trying something, again and again */
    {B(ON_RUN) | B(ON_CALL) | B(ON_THREES) | B(ON_PICKUP) | B(ON_GALLOP) | B(ON_OFF), ANY_LINE, B(0) | B(1) | B(3) | B(4) | B(6) | B(9) | B(10) | B(14),
     B(G_LOCK) | B(G_THREES) | B(G_GAPS) | B(G_OWN) | B(G_HOLD), B(ZED_FOLLOW) | B(ZED_FIGURE) | B(ZED_GAPS) | B(ZED_BELL), B(DOG_BACK) | B(DOG_LONG) | B(DOG_PUSH) | B(DOG_HALF),
     B(0) | B(1), B(0) | B(1) | B(2) | B(3), 33, 50, 3, 8, {75, 38, 85, 75}, GROOVE_LAZY, 30, 0, 7},
    /* TOY BOX */
    {B(ON_GALLOP) | B(ON_PULSE) | B(ON_RUN) | B(ON_EVEN) | B(ON_CALL), B(LINE_ZIG) | B(LINE_LEAP) | B(LINE_WAVE) | B(LINE_RIFF) | B(LINE_RISE), B(0) | B(3) | B(4) | B(6) | B(7) | B(11) | B(14),
     B(G_WALK) | B(G_OFF) | B(G_GAPS) | B(G_THREES), B(ZED_FIGURE) | B(ZED_GAPS) | B(ZED_DOUBLE), B(DOG_OFF) | B(DOG_BACK), B(0) | B(1), B(1) | B(2) | B(3), 46, 70, 6, 10, {50, 30, 50, 40},
     GROOVE_LILT, 34, 0, 10},
    /* RAINY WINDOW: drops, each in its own time */
    {B(ON_SPARSE) | B(ON_EVEN) | B(ON_CALL) | B(ON_PICKUP), B(LINE_FALL) | B(LINE_WAVE) | B(LINE_ARCH) | B(LINE_PEDAL) | B(LINE_LEAP), B(1) | B(2) | B(4) | B(5) | B(9) | B(10) | B(13) | B(12),
     B(G_HOLD) | B(G_OWN), B(ZED_DRIP) | B(ZED_BELL) | B(ZED_FOLLOW) | B(ZED_FIGURE), B(DOG_HOLD) | B(DOG_HALF), B(1) | B(2), B(1) | B(2) | B(3), 18, 55, 2, 8, {120, 65, 110, 100}, GROOVE_STRAIGHT, 22, 0, 9},
    /* LASER POINTER: it can't stop */
    {B(ON_PULSE) | B(ON_RUN) | B(ON_THREES) | B(ON_GALLOP) | B(ON_EVEN), B(LINE_ZIG) | B(LINE_PEDAL) | B(LINE_RIFF) | B(LINE_WAVE) | B(LINE_RISE), B(0) | B(3) | B(4) | B(6) | B(7) | B(11) | B(8) | B(14),
     B(G_PULSE) | B(G_OFF) | B(G_LOCK) | B(G_OWN), B(ZED_FIGURE) | B(ZED_DOUBLE) | B(ZED_GAPS), B(DOG_OFF) | B(DOG_PUSH) | B(DOG_HOLD), B(1) | B(2), B(0) | B(1) | B(2), 62, 65, 2, 7,
     {60, 32, 55, 40}, GROOVE_EAGER, 34, 0, 6},
    /* UNDER THE SOFA: the tune is low, and it is his. Pancake says something back */
    {B(ON_THREES) | B(ON_SPARSE) | B(ON_CALL) | B(ON_PICKUP) | B(ON_GALLOP) | B(ON_OFF), B(LINE_PEDAL) | B(LINE_LEAP) | B(LINE_RIFF) | B(LINE_FALL) | B(LINE_ARCH), B(0) | B(1) | B(5) | B(3) | B(4) | B(13) | B(10),
     B(G_GAPS), B(ZED_BELL) | B(ZED_DRIP) | B(ZED_FIGURE), B(DOG_HOLD) | B(DOG_LONG) | B(DOG_PUSH) | B(DOG_HALF), B(1) | B(2), B(0) | B(1) | B(2) | B(3), 36, 35, 1, 5, {95, 45, 70, 90}, GROOVE_DEEP, 26, 1, 7},
};
#undef B
#define NWORLDS (sizeof WORLD / sizeof WORLD[0])

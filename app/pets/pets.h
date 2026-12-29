/* SPDX-License-Identifier: GPL-3.0-only */
/* The household: how well each of them knows you, which is kept, and how they feel, which starts friendly every time. It
 * knows nothing of the sound or the screen, only what the player did with the music, and when.
 *
 * The rules. Each thing you do is liked by some of them (LIKES in pets.c). The same thing again within 15 seconds is one
 * thing, so turning a knob back and forth counts once. Nobody gets to know you faster than 2 a minute. Time only counts while
 * it plays and you did something in the last 45 seconds. Bonds never go down, nothing happens while it is off, and nothing
 * is locked behind any of it. How good the music is, a cat cannot say. */
#pragma once
#include "../music/music.h"

#define NHOUSE 4u                        /* in the order of WHO_* */
enum { PET_YARN, PET_TONE, PET_CREW, PET_CATCH = PET_CREW + 4, PET_KEEP, PET_NEW, PET_DROP, PET_TOY, PET_CALM, PET_WILD, NPET_ACTS };    /* PET_CREW + who: heard or called alone */
#define PET_LEVELS 5u
#define PETS_BYTES 32u

typedef struct {
    uint16_t bond[NHOUSE];               /* 0..PET_BOND_MAX */
    uint32_t secs;                       /* played together */
    uint16_t yarn, caught, kept, drops;  /* how often */
} pets_t;
#define PET_BOND_MAX 1000u

typedef struct {
    uint8_t mood[NHOUSE];                /* 0..100: 50 is ordinary */
    uint8_t got[NHOUSE];                 /* this minute's bond */
    uint8_t wait[NPET_ACTS];             /* seconds before it counts again */
    uint8_t tick, idle, calm, wild;      /* idle: seconds since you did something */
    uint8_t news;                        /* something worth keeping */
} pets_now_t;

void pets_hello(pets_now_t *n);          /* switched on */
void pets_did(pets_t *p, pets_now_t *n, uint32_t act);
void pets_second(pets_t *p, pets_now_t *n, int playing, uint32_t zoom);  /* once a second */
uint32_t pets_level(const pets_t *p, uint32_t who);      /* 0..PET_LEVELS - 1 */
uint32_t pets_feel(const pets_now_t *n, uint32_t who);   /* 0..3 */
uint32_t pets_cheer(const pets_now_t *n);                /* all four, as music_t has them */
void pets_write(const pets_t *p, uint8_t *to);           /* PETS_BYTES: "ZPET", version, 0 0 0, the numbers */
int pets_read(const uint8_t *from, uint32_t n, pets_t *p);       /* 1 read; 0: p is as new; -1: a newer build's, not to be written over */

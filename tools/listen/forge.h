/* SPDX-License-Identifier: GPL-3.0-only */
/* Three ways to come by a tune, with the same code (band.c) and the same ear (band_score), to settle one question: is it worth making them beforehand?
 *   first   the first that comes, on the FM-1
 *   best    the best of 8, on the FM-1. What the band does
 *   bank    made beforehand: 100,000 a feel, the best 128 of them that are unlike each other, 34 bytes each in flash; a seed picks one and turns it
 * Recipe: feels in order, luck i * 2654435761 + 1, i from 0. The same every time; its CRC is printed. */
#pragma once
#include "tune.h"

#define BANK 128u
#define MADE 100000u
static tune_t bank[NFEELS][BANK];

static uint32_t luck_of(uint32_t i) { return (i * 2654435761u + 1u) ^ 0x5BD1E995u; }
static uint32_t shared(const tune_t *a, const tune_t *b)         /* of 100: notes in the same place at the same height, from the first of each */
{
    uint32_t i, k, n = 0;
    for (i = 0; i < a->n; i++)
        for (k = 0; k < b->n; k++)
            n += a->note[i].at == b->note[k].at && a->note[i].deg - a->note[0].deg == b->note[k].deg - b->note[0].deg;
    return 100u * n / (uint32_t)(a->n + b->n - (int32_t)n);
}

static void bank_make(uint32_t feel)
{
    int want;
    uint32_t n = 0, i, k;
    for (want = 40; want > 0 && n < BANK; want--)
        for (i = 0; i < MADE && n < BANK; i++) {
            tune_t t = {0};
            band_make(&t, luck_of(i), feel, 1);
            if (band_score(&t) != want)
                continue;
            for (k = 0; k < n && shared(&t, &bank[feel][k]) < 50u; k++)
                ;
            if (k == n)
                bank[feel][n++] = t;
        }
}

static void forged(tune_t *t, uint32_t seed, uint32_t feel, uint32_t how)        /* 0 first, 1 best, 2 bank */
{
    if (how < 2u) {
        memset(t, 0, sizeof *t);
        band_make(t, luck_of(seed), feel, how ? 8 : 1);
    } else {
        *t = bank[feel][(luck_of(seed) >> 9) % BANK];
    }
}

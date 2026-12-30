/* SPDX-License-Identifier: GPL-3.0-only */
/* Blocks of sound, timed on this computer stage by stage: tools/lab/cost.sh. The stages are the measuring build's (app/measure.h): the first core's two voices, chords and
 * bass, the second core's four, and everything after. On this computer one core does them all, so what the FM-1 would wait for is a sum here: "two cores" is the first core's
 * own work with the second's four beside it, whichever is longer. Medians, 95th and the most, over blocks; each block is the best of five runs, so what else this computer does stays out. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "vibes.h"
#include "sound/params.h"
#include "measure.h"
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_ticks24(void) { return (uint32_t)clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }
extern uint32_t snd_ticks[NMEAS];
#define BLOCKS 700u
#define RUNS 5u
static uint32_t t[BLOCKS][NMEAS + 1u];
static int up(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }

int main(int argc, char **argv)          /* VIBE KIND(-1: its own) UP(0 or 1: every knob a voice has) WHO(0 Pancake 1 Zed 2 both) LOW */
{
    static int32_t lr[2u * SND_SUB];
    uint32_t v = (uint32_t)atoi(argv[1]), all = (uint32_t)atoi(argv[3]), who = (uint32_t)atoi(argv[4]), low = (uint32_t)atoi(argv[5]), i, k, p, run;
    int kind = atoi(argv[2]);
    snd_vibe_t to = profile(v)->snd;
    (void)argc;
#ifndef BEFORE
    if (kind >= 0)
        to.pancake = to.zed = (made_t){(uint8_t)kind, 0.4f, 0.4f, 0.0f, 0.7f};
#else
    (void)kind;
#endif
    memset(t, 255, sizeof t);
    for (run = 0; run < RUNS; run++) {
        snd_init();
        snd_vibe(&to);
        for (p = 0; p < NPARAM; p++)
            snd_set(p, profile(v)->p[p] / 100.0f);
        for (p = P_SHAPE; all && p <= P_SQUELCH; p++)
            snd_set(p, 1);
        if (all)
            snd_set(P_LENGTH, 1), snd_set(P_TAIL, 1), snd_set(P_AMOUNT, 1), snd_set(P_WHERE, 0.4f);
        snd_silence();
        for (i = 0; i < 300u * 8u; i++)
            snd_render(lr, SND_SUB, 1.0f);
        for (i = 0; i < BLOCKS; i++) {
            uint32_t now[NMEAS + 1u], a;
            if (i % 60u == 0u) {         /* six at once, every third of a second: struck again while the last still ring */
                for (p = 0; p < 6u; p++)
                    snd_note(low + 7u * p % 40u + i / 60u % 5u, 0.8f, 0.5f, who == 2u ? p & 1u : who, 1.5f);
                snd_bass(33 + i / 60u % 5u, 0.8f, 0.4f);
                snd_chord(0, 57, 0.7f), snd_chord(1, 61, 0.7f), snd_chord(2, 64, 0.7f);
            }
            memset(snd_ticks, 0, NMEAS * sizeof snd_ticks[0]);
            a = plat_ticks24();
            for (k = 0; k < 256u / SND_SUB; k++)
                snd_render(lr, SND_SUB, 1.0f);
            a = plat_ticks24() - a;
            for (k = 0; k < 4u; k++)
                now[k] = snd_ticks[k];
            now[4] = a;
            now[5] = now[MEAS_NEAR] + now[MEAS_LOW] > now[MEAS_FAR] ? now[MEAS_NEAR] + now[MEAS_LOW] + now[MEAS_WET] : now[MEAS_FAR] + now[MEAS_WET];
            for (k = 0; k < 6u; k++)
                t[i][k] = now[k] < t[i][k] ? now[k] : t[i][k];
        }
    }
    for (k = 0; k < 6u; k++) {
        static uint32_t s[BLOCKS];
        for (i = 0; i < BLOCKS; i++)
            s[i] = t[i][k];
        qsort(s, BLOCKS, sizeof s[0], up);
        printf("%s%.1f/%.1f/%.1f", k ? " " : "", s[BLOCKS / 2u] / 1e3, s[BLOCKS * 95u / 100u] / 1e3, s[BLOCKS - 1u] / 1e3);
    }
    printf("\n");
    return 0;
}

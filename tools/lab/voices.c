/* SPDX-License-Identifier: GPL-3.0-only */
/* What six voices of each kind cost on this computer, next to the same six in another version of the sound: cc it twice, once with -DBEFORE against the older app/.
 * Everything a voice can be asked for at once is asked for. Fastest of many blocks, on one core. It ranks and compares; how full an FM-1 is, only an FM-1 says
 * (docs/implementation/FM1-MEASURING.md). */
#include <stdio.h>
#include <time.h>
#include "vibes.h"
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e6 + t.tv_nsec / 1e3; }

static double six(uint32_t v, int kind, uint32_t notes, float up, uint32_t low)
{
    static int32_t lr[2u * SND_SUB];
    snd_vibe_t to = profile(v)->snd;
    double best = 1e9;
    uint32_t i, p, k;
#ifndef BEFORE
    if (kind >= 0)
        to.pancake = to.zed = (made_t){(uint8_t)kind, 0.4f, 0.4f, 0.0f, 0.7f};
#else
    (void)kind;
#endif
    snd_init();
    snd_vibe(&to);
    for (p = 0; p < NPARAM; p++)
        snd_set(p, profile(v)->p[p] / 100.0f);
    if (up > 0)
        for (p = P_SHAPE; p <= P_SQUELCH; p++)
            snd_set(p, up);
    snd_set(P_LENGTH, 1), snd_set(P_TAIL, 1);
    for (i = 0; i < 1500u; i++) {
        double t;
        if (i % 300u == 0u) {
            for (p = 0; p < notes; p++)
                snd_note(low + 7u * p, 0.8f, 0.5f, up > 0 ? 0 : p & 1u, 3);
            snd_bass(36, 0.8f, 2);
            snd_chord(0, 57, 0.7f), snd_chord(1, 61, 0.7f), snd_chord(2, 64, 0.7f);
        }
        t = now();
        for (k = 0; k < 256u / SND_SUB; k++)
            snd_render(lr, SND_SUB, 1.0f);
        t = now() - t;
        if (i % 300u > 40u && i % 300u < 200u && t < best)
            best = t;
    }
    return best;
}
int main(void)
{
    static const char *NAME[] = {"wave", "string", "throat"};
    uint32_t v;
    int k;
    printf("microseconds a block of 256 frames\n");
    printf("  nobody but the band's other half   %6.1f\n", six(0, 0, 0, 1, 48));
    for (k = 0; k < 3; k++) {
        printf("  six of a %-7s all up            %6.1f   up high %6.1f\n", NAME[k], six(0, k, 6, 1, 48), six(0, k, 6, 1, 80));
#ifdef BEFORE
        break;
#endif
    }
    for (v = 0; v < NVIBES; v++)
        printf("  %-22s as it is      %6.1f\n", VIBES[v].name, six(v, -1, 6, 0, 52));
    return 0;
}

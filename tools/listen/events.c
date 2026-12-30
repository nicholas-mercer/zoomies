/* SPDX-License-Identifier: GPL-3.0-only */
/* What is played, written down: events VIBE FIRST_SEED HOW_MANY BARS [name=value ...]. A line for each tune, "= vibe seed bpm root mood swing", and then a
 * line for each note: tick, kind (0 tune, 1 sparkles, 2 bass, 3 chord), note, velocity, ticks long. study.py counts them.
 * tangle=N: TANGLE for everybody. leash=PART:STEPS. song=0. zoom=N. flat=1: without accents and places of their own (music.h) */
#include "tune.h"

int main(int argc, char **argv)
{
    static music_t m;
    creation_t c;
    uint32_t n, t, i, vibe, from, many, bars;
    int a;
    if (argc < 5)
        return 2;
    vibe = (uint32_t)atoi(argv[1]) % NVIBES, from = (uint32_t)atoi(argv[2]), many = (uint32_t)atoi(argv[3]), bars = (uint32_t)atoi(argv[4]);
    for (n = 0; n < many; n++) {
        tune_creation(&c, from + n, vibe);
        for (a = 5; a < argc; a++) {
            if (!strncmp(argv[a], "zoom=", 5)) c.zoom = (uint8_t)atoi(argv[a] + 5);
            if (!strncmp(argv[a], "song=", 5)) c.ph.song = (uint8_t)atoi(argv[a] + 5);
        }
        tune_begin(&m, &c);
        for (a = 5; a < argc; a++) {
            if (!strcmp(argv[a], "song=0")) music_song(&m, 0);
#ifndef BASELINE
            if (!strncmp(argv[a], "tangle=", 7)) music_tangle(&m, NPATS, (uint32_t)atoi(argv[a] + 7));
            if (!strncmp(argv[a], "leash=", 6)) music_leash(&m, (uint32_t)atoi(argv[a] + 6), (uint32_t)atoi(strchr(argv[a], ':') + 1));
            if (!strcmp(argv[a], "flat=1")) m.flat = 1;
#endif
        }
        printf("= %u %u %u %u %u %u\n", vibe, from + n, c.bpm10, m.root, m.mood, m.swing);
        for (t = 0; t < bars * BAR; t++) {
            m.nev = 0;
            music_tick(&m);
            for (i = 0; i < m.nev; i++)
                if (m.ev[i].kind <= EV_CHORD)
                    printf("%u %u %u %u %u\n", t, m.ev[i].kind, m.ev[i].note, m.ev[i].vel, m.ev_len[i]);
        }
    }
    return 0;
}

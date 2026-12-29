/* SPDX-License-Identifier: GPL-3.0-only */
/* The music's rules, over many seeds: always in the mood, on the grid, never too many at once, denser with ZOOMIES, a loop
 * that holds still when it should, and never a wrong note against the bass on a beat. music_test SEED FEEL prints one. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/music/music.h"

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 12) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static const int ZOOM[6] = {0, 20, 40, 60, 80, 100};
#define CYCLE (128u * MUS_TICKS)         /* eight bars: the loop under all four chords */
static uint8_t tape[2][CYCLE][4];

static void set(music_t *m, uint32_t seed, uint32_t mood, uint32_t feel, uint32_t zoom)
{
    music_init(m, seed);
    m->mood = (uint8_t)mood;
    m->feel = (uint8_t)feel;
    m->bass = (uint8_t)(seed % NBASSES);
    m->swing = (uint8_t)(seed * 7u % 101u);
    m->zoom = (uint8_t)zoom;
    music_seed(m, seed);
}

int main(int argc, char **argv)
{
    static music_t m;
    uint32_t seed, mood, z, t, i;
    double total[6] = {0};
    long games = 0, moved = 0, chances = 0;
    if (argc > 2) {
        set(&m, (uint32_t)atoi(argv[1]), 0, (uint32_t)atoi(argv[2]), argc > 3 ? (uint32_t)atoi(argv[3]) : 40);
        for (i = 14; i--; printf("\n"))
            for (t = 0; t < MUS_STEPS; t++)
                printf("%s%c", t % 4 ? "" : " ", m.hook[t].deg != (int)i ? '.' : music_plays(&m, &m.hook[t]) ? 'O' : '-');
        return 0;
    }
    for (seed = 1; seed <= 150; seed++)
        for (mood = 0; mood < NMOODS; mood++) {
            int before = -1;
            for (z = 0; z < 6; z++) {
                uint32_t held = z == 5 ? seed & 1u : z == 0, quiet = 0, round, notes = 0;
                set(&m, seed, mood, (seed + mood) % NFEELS, (uint32_t)ZOOM[z]);
                memset(tape, 0, sizeof tape);
                for (round = 0; round < 3; round++) {
                    if (round == 1 && z == 5 && held)
                        m.caught = 1;                    /* CATCH: from here the same loop, whatever ZOOMIES says */
                    for (t = 0; t < CYCLE; t++) {
                        uint32_t n = 0, in16 = m.now % MUS_TICKS, step = m.now / MUS_TICKS;
                        if (round == 0 && z == 2 && t == 700)
                            music_drop(&m, seed % 16u);
                        m.nev = 0;
                        music_tick(&m);
                        for (i = 0; i < m.nev; i++) {
                            const mevent_t *e = &m.ev[i];
                            if (e->kind == EV_NOTE || e->kind == EV_SPARK) {
                                uint32_t late = step & 1u ? m.swing * 9u / 100u : 0u;
                                n++;
                                NEED(music_in_mood(&m, e->note), "seed %u mood %u: note %u is not in it", seed, mood, e->note);
                                NEED(in16 == late || in16 == late + 12u, "seed %u: a note off the grid", seed);
                                NEED(e->note >= 28 && e->note <= 103, "seed %u: note %u out of range", seed, e->note);
                                if (round && n <= 4u)
                                    tape[round - 1][t][n - 1u] = e->note;
                                if (step % 4u == 0u && in16 == 0u && i < 5u && e->kind == EV_NOTE && z != 2) {
                                    uint32_t gap = (e->note + 120u - music_bass(&m)) % 12u;
                                    NEED(gap != 1u && gap != 6u, "seed %u mood %u: a clash on the beat", seed, mood);
                                }
                            } else if (e->kind == EV_BASS)
                                NEED(e->note >= 28 && e->note <= 55, "seed %u: bass %u", seed, e->note);
                        }
                        NEED(n <= 3u, "seed %u: %u notes at once", seed, n);
                        quiet = n ? 0 : quiet + 1u;
                        NEED(quiet <= 17u * MUS_TICKS, "seed %u zoomies %d: silent for a bar", seed, ZOOM[z]);
                        notes += n;
                    }
                }
                if (held && z != 2)
                    NEED(!memcmp(tape[0], tape[1], sizeof tape[0]), "seed %u zoomies %d: the loop moved", seed, ZOOM[z]);
                if (z == 4) {
                    chances++;
                    moved += memcmp(tape[0], tape[1], sizeof tape[0]) != 0;
                }
                if (z != 2)
                    NEED((int)notes >= before, "seed %u: fewer notes at zoomies %d", seed, ZOOM[z]);
                if (z != 2)                      /* (that one had yarn dropped in) */
                    before = (int)notes;
                total[z] += notes / 24.0;
            }
            games++;
        }
    NEED(moved * 10 > chances * 9, "zoomies 80 should not stand still");
    for (z = 0; z < 6; z++)
        printf("  zoomies %3d: %4.1f notes a bar\n", ZOOM[z], total[z] / (double)games);
    printf(fails ? "music: %d FAILED\n" : "music: all rules hold\n", fails);
    return fails != 0;
}

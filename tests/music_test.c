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
    m->zoom = m->stir = (uint8_t)zoom;
    m->chaos[CH_LEAP] = (uint8_t)(seed * 13u % 101u);
    m->chaos[CH_TRIP] = (uint8_t)(seed * 29u % 101u);
    music_seed(m, seed);
}

/* the whole song, with everything turned and held at random: in the mood, never more than three at once, nobody plays from
 * bed, everybody is heard, and Mr. Pickles comes by himself, with a silence before he lands */
static void song(uint32_t seed)
{
    static music_t m;
    uint32_t t, i, r = seed * 7919u, heard[4] = {0}, slams = 0, hush = 0, wild = seed & 1u, quiet = 0, most = 0;
    set(&m, seed, seed % NMOODS, seed % NFEELS, 20 + seed * 11 % 60);
    m.song = 1;
    for (t = 0; t < 52u * 16u * MUS_TICKS; t++) {
        uint32_t n = 0;
        if (wild && t % 97u == 0u) {
            r = r * 1664525u + 1013904223u;
            switch (r >> 28) {
            case 0: case 1: m.chaos[r >> 8 & 3u] = (uint8_t)((r >> 12) % 101u); break;
            case 2: case 3: case 4: music_toy(&m, r >> 8 & 15u); break;
            case 5: music_call(&m, r >> 8 & 3u); break;
            case 6: music_charge(&m); break;
            case 7: music_drop(&m, r >> 8 & 15u); break;
            case 8: m.mood = (uint8_t)((r >> 8) % NMOODS); break;
            case 9: m.zoom = (uint8_t)((r >> 8) % 101u); break;
            default: break;
            }
        }
        m.nev = 0;
        music_tick(&m);
        NEED(m.nev < MUS_EVENTS, "seed %u: too many events", seed);
        for (i = 0; i < m.nev; i++) {
            const mevent_t *e = &m.ev[i];
            if (e->kind <= EV_SPARK) {
                n++;
                NEED(music_in_mood(&m, e->note), "song %u: note %u is not in the mood", seed, e->note);
                NEED(!hush, "song %u: a note in the silence before the drop", seed);
            }
            if (e->kind == EV_SPARK || e->kind == EV_BASS)
                NEED(music_awake(&m, e->kind == EV_SPARK ? WHO_ZED : WHO_G), "song %u: one played from bed", seed);
            if (e->kind <= EV_CHORD)
                heard[e->kind]++;
            hush = e->kind == EV_HUSH ? 1u : e->kind == EV_SLAM ? 0u : hush;
            slams += e->kind == EV_SLAM;
        }
        NEED(n <= 3u, "song %u: %u at once", seed, n);
        quiet = n ? 0 : quiet + 1u;
        most = quiet > most ? quiet : most;
    }
    if (!wild) {
        NEED(slams == 1u, "song %u: Mr. Pickles came %u times", seed, slams);
        for (i = 0; i < 4u; i++)
            NEED(heard[i] > (i == EV_SPARK ? 2u : 8u),   /* (Zed is quiet when ZOOMIES is low) */
                  "song %u: player %u hardly played (%u)", seed, i, heard[i]);
        NEED(most < 5u * 16u * MUS_TICKS, "song %u: no tune for %u ticks", seed, most);
    }
}

/* Zed keeps the tune together: astray on the whole, with her up and with her in bed */
static uint32_t mess(uint32_t seed, int zoom, int abed)
{
    static music_t m;
    uint32_t t, i, n = 0;
    set(&m, seed, seed % NMOODS, seed % NFEELS, zoom);
    m.chaos[CH_TANGLE] = 50;
    m.bed = abed ? 1u << WHO_ZED : 0u;
    for (t = 0; t < 64u * 16u * MUS_TICKS; t++) {
        m.nev = 0;
        music_tick(&m);
        if (t % (16u * MUS_TICKS) == 0u)
            for (i = 0; i < MUS_STEPS; i++)
                n += m.hook[i].deg != m.home[i].deg || m.hook[i].rank != m.home[i].rank;
    }
    return n;
}

/* the bass notes in the two bars after a drop, and in two ordinary ones */
static void outdone(uint32_t seed, uint32_t *before, uint32_t *after)
{
    static music_t m;
    uint32_t t, i;
    *before = *after = 0;
    set(&m, seed, seed % NMOODS, seed % NFEELS, 40);
    for (t = 0; t < 12u * 16u * MUS_TICKS; t++) {
        if (t == 3u * 16u * MUS_TICKS)
            music_charge(&m);
        m.nev = 0;
        music_tick(&m);
        for (i = 0; i < m.nev; i++)
            if (m.ev[i].kind == EV_BASS) {
                *before += t < 2u * 16u * MUS_TICKS;
                *after += m.charge == CHARGE_RUN;
            }
    }
}

/* your yarn: how many times round it stays, with Pancake up and with him in bed */
static uint32_t stays(uint32_t seed, int abed)
{
    static music_t m;
    uint32_t t, i, left = 1;
    set(&m, seed, seed % NMOODS, seed % NFEELS, 40);
    m.bed = abed ? 1u << WHO_PANCAKE : 0u;
    for (t = 0; t < 30u; t++) {
        m.nev = 0;
        music_tick(&m);
    }
    music_drop(&m, 5);
    for (t = 0; left && t < 40u * MUS_STEPS * MUS_TICKS; t++) {
        m.nev = 0;
        music_tick(&m);
        for (i = 0, left = 0; i < MUS_STEPS; i++)
            left += m.keep[i];
    }
    return t / (MUS_STEPS * MUS_TICKS);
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
                                NEED(in16 == late || in16 == late + 12u || in16 == late + 8u || in16 == late + 16u, "seed %u: a note off the grid", seed);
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
                    NEED((int)notes * 100 >= before * 85, "seed %u: far fewer notes at zoomies %d", seed, ZOOM[z]);
                if (z != 2)                      /* (that one had yarn dropped in) */
                    before = (int)notes;
                total[z] += notes / 24.0;
            }
            games++;
        }
    for (seed = 1; seed <= 200; seed++)
        song(seed);
    for (seed = 1; seed <= 20; seed++) {
        uint32_t before, after;
        outdone(seed, &before, &after);
        NEED(after > before, "seed %u: G was outdone by the dog, %u bass notes after %u", seed, (unsigned)after, (unsigned)before);
    }
    for (seed = 1; seed <= 20; seed++) {
        uint32_t up = stays(seed, 0), abed = stays(seed, 1);
        if (seed == 1)
            printf("  yarn stays %u times round with Pancake up, %u with him in bed\n", (unsigned)up, (unsigned)abed);
        NEED(up > abed && up < 20u, "seed %u: yarn stays %u rounds with Pancake up, %u without", seed, (unsigned)up, (unsigned)abed);
    }
    for (z = 40; z <= 100; z += 60) {
        long up = 0, abed = 0;
        for (seed = 1; seed <= 60; seed++) {
            up += mess(seed, (int)z, 0);
            abed += mess(seed, (int)z, 1);
        }
        printf("  zoomies %3d: %.1f stitches astray with Zed up, %.1f with her in bed\n", (int)z, up / 3840.0, abed / 3840.0);
        NEED(up > 0 && up * 2 < abed, "Zed makes no difference at zoomies %d", (int)z);
    }
    NEED(moved * 10 > chances * 9, "zoomies 80 should not stand still");
    for (z = 0; z < 6; z++)
        printf("  zoomies %3d: %4.1f notes a bar\n", ZOOM[z], total[z] / (double)games);
    printf(fails ? "music: %d FAILED\n" : "music: all rules hold\n", fails);
    return fails != 0;
}

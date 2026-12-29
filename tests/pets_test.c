/* SPDX-License-Identifier: GPL-3.0-only */
/* The household: they get to know you slowly, never less, and what they feel nudges the music and never breaks it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/pets/pets.h"

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 15) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)

static void bonds(void)
{
    pets_t p, was;
    pets_now_t n;
    uint32_t i, s, r = 5;
    memset(&p, 0, sizeof p);
    pets_hello(&n);
    for (i = 0; i < 4u; i++)
        NEED(n.mood[i] > 50u && !pets_feel(&n, i), "nobody is cross when you come home, nor beside themselves");
    for (s = 0; s < 8u * 3600u; s++)             /* left playing by itself all night */
        pets_second(&p, &n, 1, 50);
    NEED(!p.secs && !p.bond[0] && !p.bond[1] && !p.bond[2] && !p.bond[3], "time counted with nobody there");
    for (i = 0; i < 500u; i++)                   /* one thing five hundred times in a second */
        pets_did(&p, &n, PET_CATCH);
    NEED(p.caught == 1u && p.bond[WHO_ZED] == 1u, "the same thing at once counted %u times", p.caught);
    for (s = 0; s < 3600u; s++) {                /* everything, all the time, for an hour */
        uint32_t zoom = (r = r * 1664525u + 1013904223u) >> 16 & 63u;
        was = p;
        for (i = 0; i < NPET_ACTS; i++)
            pets_did(&p, &n, i);
        pets_second(&p, &n, 1, s / 300u % 2u ? 90u : zoom / 3u);
        for (i = 0; i < 4u; i++)
            NEED(p.bond[i] >= was.bond[i] && n.mood[i] >= 35u && n.mood[i] <= 100u, "a bond went down, or a mood out of range");
    }
    for (i = 0; i < 4u; i++)
        NEED(p.bond[i] > 60u && p.bond[i] <= 123u, "an hour of everything: %u", p.bond[i]);
    printf("  an hour of doing everything: bonds of %u %u %u %u, levels %u %u %u %u\n", p.bond[0], p.bond[1], p.bond[2], p.bond[3],
           pets_level(&p, 0), pets_level(&p, 1), pets_level(&p, 2), pets_level(&p, 3));
    was = p;
    for (s = 0; s < 3600u; s++)
        pets_second(&p, &n, 0, 50);
    NEED(!memcmp(&p, &was, sizeof p), "something was lost, or gained, while it did not play");
    for (i = 0; i < 4u; i++)
        NEED(n.mood[i] == 50u, "a mood did not pass (%u)", n.mood[i]);
    for (s = 0; s < 100u * 3600u; s++) {
        for (i = 0; i < NPET_ACTS; i++)
            pets_did(&p, &n, i);
        pets_second(&p, &n, 1, 90);
    }
    for (i = 0; i < 4u; i++)
        NEED(p.bond[i] == PET_BOND_MAX && pets_level(&p, i) == PET_LEVELS - 1u, "bond %u: %u", i, p.bond[i]);
}

static void kept(void)
{
    pets_t p = {{9, 41, 121, 301}, 0x01020304, 5, 6, 7, 8}, q;
    uint8_t f[PETS_BYTES];
    pets_write(&p, f);
    NEED(pets_read(f, sizeof f, &q) == 1 && !memcmp(&p, &q, sizeof p), "not as it was");
    NEED(pets_read(f, sizeof f - 1u, &q) == 0 && !q.bond[3], "half of it was read");
    f[13] = 0xFF;                                /* more than there can be */
    NEED(pets_read(f, sizeof f, &q) == 1 && q.bond[0] == PET_BOND_MAX, "a bond over the top");
    f[4] = 2;
    NEED(pets_read(f, sizeof f, &q) == -1, "a later version's was read");
    memset(f, 0xFF, sizeof f);
    NEED(pets_read(f, sizeof f, &q) == 0, "nonsense was read");
}

typedef struct { uint32_t notes, sparks, bass, astray; } heard_t;
static heard_t play(uint32_t seed, uint32_t cheer, int caught, uint32_t *print)
{
    static music_t m;
    heard_t h = {0, 0, 0, 0};
    uint32_t t, i;
    music_init(&m, seed);
    m.feel = (uint8_t)(seed % NFEELS);
    m.mood = (uint8_t)(seed % NMOODS);
    m.bass = (uint8_t)(seed / 4u % NBASSES);
    m.zoom = 55;
    m.chaos[CH_TANGLE] = 40;
    music_seed(&m, seed);
    if (caught) {
        for (t = 0; t < 128u * MUS_TICKS; t++) {
            m.nev = 0;
            music_tick(&m);
        }
        music_catch(&m, 1);
    }
    m.cheer_next = (uint8_t)cheer;
    *print = 2166136261u;
    for (t = 0; t < 64u * 16u * MUS_TICKS; t++) {
        uint32_t together = 0, before = m.cheer, at = m.now;
        if (t % (16u * 16u * MUS_TICKS) == 500u && !caught)
            music_drop(&m, seed & 15u);
        if (t == 20u * 16u * MUS_TICKS && !caught)
            music_charge(&m);
        m.nev = 0;
        music_tick(&m);
        NEED(m.cheer == before || at % (128u * MUS_TICKS) == 0u, "a mood reached the music in the middle of a phrase");
        for (i = 0; i < m.nev; i++) {
            const mevent_t *e = &m.ev[i];
            if (e->kind <= EV_BASS)
                NEED(e->kind == EV_BASS || music_in_mood(&m, e->note), "cheer %02x: note %u is not in the mood", cheer, e->note);
            NEED(e->kind != EV_BASS || (e->note >= 28u && e->note <= 60u), "cheer %02x: bass %u", cheer, e->note);
            together += e->kind <= EV_SPARK;
            h.notes += e->kind == EV_NOTE;
            h.sparks += e->kind == EV_SPARK;
            h.bass += e->kind == EV_BASS;
            *print = ((((*print ^ e->kind) * 16777619u ^ e->note) * 16777619u ^ e->vel) * 16777619u ^ t) * 16777619u;
        }
        NEED(together <= 3u, "cheer %02x: %u at once", cheer, together);
        if (t % (16u * MUS_TICKS) == 0u)
            for (i = 0; i < MUS_STEPS; i++)
                h.astray += m.hook[i].deg != m.home[i].deg;
    }
    return h;
}

static void nudges(void)
{
    uint32_t seed, a, b, c, moved = 0;
    long n0 = 0, n1 = 0, most = 0, stray0 = 0, stray1 = 0;
    for (seed = 1; seed <= 120u; seed++) {
        heard_t calm = play(seed, 0, 0, &a), glad = play(seed, 0xFF, 0, &b), d;
        long off = labs((long)glad.notes - (long)calm.notes) * 100 / (long)(calm.notes + 1u);
        moved += a != b;
        n0 += calm.notes;
        n1 += glad.notes;
        stray0 += calm.astray;
        stray1 += glad.astray;
        most = off > most ? off : most;
        play(seed, 0, 0, &c);
        NEED(a == c, "seed %u: not the same twice", seed);
        play(seed, 0, 1, &a);
        d = play(seed, 0xFF, 1, &b);
        NEED(a == b && d.notes, "seed %u: moods changed a caught loop", seed);
    }
    NEED(moved > 60u, "their moods make no difference (%u of 120)", moved);
    NEED(labs(n1 - n0) * 10 < n0 && most <= 30, "their moods changed the tune by %ld%%, once by %ld%%", labs(n1 - n0) * 100 / n0, most);
    printf("  all four at their happiest: %.0f notes for every 1000, %ld stitches astray for %ld; the most one tune changed is %ld%%\n",
           (double)n1 * 1000.0 / (double)n0, stray1, stray0, most);
}

int main(void)
{
    bonds();
    kept();
    nudges();
    printf(fails ? "pets: %d FAILED\n" : "pets: all is well at home\n", fails);
    return fails != 0;
}

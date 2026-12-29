/* SPDX-License-Identifier: GPL-3.0-only */
/* The yarn's rules, over many seeds, moods and ZOOMIES settings: every note in the mood and on the beat, never more
 * than two at once, never quiet for long, yarn always in the room, and the same seed the same music. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/music/music.h"

#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); exit(1); } } while (0)
#define BARS 32

static uint32_t run(uint32_t seed, uint32_t mood, uint32_t zoom, uint32_t *notes, int show)
{
    static music_t m;
    uint32_t t, i, sum = 2166136261u, last = 0, tick = 0;
    music_init(&m, seed);
    m.mood = (uint8_t)mood;
    m.zoom = (uint8_t)zoom;
    m.nev = 0;
    *notes = 0;
    for (t = 0; t < BARS * 16u * MUS_TICKS; t++) {
        uint32_t n = 0;
        if (t == 1234u)
            music_drop(&m, seed % 16u);          /* a key off the beat: sounds at once */
        tick = m.now;
        for (i = 0; i < m.nev; i++)
            CHECK(m.ev[i].kind == EV_NOTE && t == 1234u, "event outside a tick");
        m.nev = 0;
        music_tick(&m);
        for (i = 0; i < m.nev; i++) {
            const mevent_t *e = &m.ev[i];
            sum = (sum ^ (t * 4u + e->kind)) * 16777619u;
            sum = (sum ^ (e->note | (uint32_t)e->vel << 8 | (uint32_t)e->pan << 16)) * 16777619u;
            if (e->kind != EV_NOTE)
                continue;
            n++;
            (*notes)++;
            CHECK(tick % MUS_TICKS == 0u, "note off the beat at %u", tick);
            CHECK(music_in_mood(&m, e->note), "note %u not in mood %u", e->note, mood);
            CHECK(e->vel > 0 && e->vel < 128 && e->pan < 128, "vel %u pan %u", e->vel, e->pan);
            last = t;
            if (show)
                printf("%2u.%02u n%u v%u\n", t / 384u, t / 24u % 16u, e->note, e->vel);
        }
        CHECK(n <= MUS_NOTES, "%u notes at once", n);
        CHECK(zoom < 5u || t - last <= 3u * 16u * MUS_TICKS, "quiet too long: seed %u zoom %u bar %u", seed, zoom, t / 384u);
        for (i = 0; i < MUS_BALLS; i++)
            if (m.ball[i].live) {
                int32_t x, y;
                music_place(&m.ball[i], m.now, &x, &y);
                CHECK(x >= 0 && x < 240 && y >= 30 && y <= MUS_SURF[SURF_FLOOR].y, "yarn at %d,%d", x, y);
            }
        m.nev = 0;
    }
    if (zoom == 0u)
        CHECK(t - last > 8u * 384u, "zoom 0 should settle");
    return sum;
}

int main(int argc, char **argv)
{
    static const uint8_t ZOOM[] = {0, 10, 30, 45, 60, 80, 100};
    uint32_t seed, mood, z, n, a, b, other = 0;
    if (argc > 1) {
        run((uint32_t)atoi(argv[1]), 0, 45, &n, 1);
        return 0;
    }
    for (z = 0; z < sizeof ZOOM; z++) {
        uint32_t total = 0, lo = 0xFFFFFFFFu, hi = 0;
        for (seed = 1; seed <= 300u; seed++)
            for (mood = 0; mood < NMOODS; mood++) {
                a = run(seed, mood, ZOOM[z], &n, 0);
                b = run(seed, mood, ZOOM[z], &n, 0);
                CHECK(a == b, "seed %u not repeatable", seed);
                other += a == run(seed + 1000u, mood, ZOOM[z], &n, 0);
                total += n;
                lo = n < lo ? n : lo;
                hi = n > hi ? n : hi;
            }
        printf("  zoomies %3u: %4.1f notes a bar (%.1f to %.1f)\n", ZOOM[z], total / 900.0 / BARS, lo / (double)BARS,
               hi / (double)BARS);
    }
    CHECK(other == 0, "%u seeds alike", other);
    printf("music: all rules hold\n");
    return 0;
}

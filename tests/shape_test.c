/* SPDX-License-Identifier: GPL-3.0-only */
/* What is already made goes on sounding as it does: the notes of 40 seeds, and of real creations from v1.1.0-beta1, event for event
 * against tests/fixtures/v1/events.txt. And, asked to, the shape of the music in numbers: how much it repeats, whether it moves on
 * and comes back. That says what happens, not whether it is good.
 *   shape_test            checks. In tests/run_sound.sh
 *   shape_test report     the numbers (docs/implementation/SHAPE.md). The same every time. report new: of tunes as they are made now
 * And every way there was up to v1.2.4-beta1, all 32 together or apart, in every vibe: tests/fixtures/v124/events.txt, written by this
 * same code over the sources of a22e5d0, before the living band was there.
 *   shape_test write      events.txt's lines. Only when a line is added: one that is there may never change. write ways: v124's */
#include <stdio.h>
#include <string.h>
#include "../app/app.h"
#include "../app/vibes.h"
#include "../app/save/creation.h"

#define DIR "tests/fixtures/v1/"
#define BAR (16u * MUS_TICKS)
static const char *const FILES[] = {"vibe0-wandering", "vibe1-caught", "vibe2-wandering", "vibe3-caught", "vibe4-wandering", "vibe5-caught",
    "vibe6-wandering", "vibe7-caught", "calm", "warm", "playful", "wild"};
#define NFILES (sizeof FILES / sizeof FILES[0])
#define NSEEDS 40u
#define PLAINLY (NSEEDS + NFILES)
#define NTAPES (PLAINLY + NFILES)
static int fails;
static uint8_t ways;                     /* what fresh() makes tunes with: none, as v1.1.0-beta1, unless asked */

static void controls(music_t *m, const creation_t *c)    /* as play_take does, without the sound */
{
    uint32_t i;
    m->feel = PROFILE[LOOK_FIRST][c->vibe].feel;
    m->bass = PROFILE[LOOK_FIRST][c->vibe].bass;
    m->zoom = c->zoom;
    m->octave = c->octave;
    m->root = (uint8_t)(c->key > 6u ? 36u + c->key : 48u + c->key);
    m->mood = c->mood;
    m->swing = c->swing;
    for (i = 0; i < NCHAOS; i++)
        m->chaos[i] = c->p[P_TANGLE + i];
}

static void fresh(creation_t *c, uint32_t seed, uint32_t vibe)   /* a tune as the vibe has it */
{
    const profile_t *v = &PROFILE[LOOK_FIRST][vibe];
    memset(c, 0, sizeof *c);
    c->vibe = (uint8_t)vibe;
    c->zoom = v->zoom;
    c->bpm10 = v->bpm10;
    c->key = v->key;
    c->mood = v->mood;
    c->swing = v->swing;
    memcpy(c->p, v->p, NPARAM);
    c->ph.seed = seed;
    c->ph.song = 1;
    c->ph.ways = ways;
    creation_fresh(c, v->feel);
}

static void begin(music_t *m, const creation_t *c)
{
    music_init(m, 1);
    controls(m, c);
    music_put(m, &c->ph);
    music_top(m);
}

static int slurp(const char *name, creation_t *c)
{
    char path[120];
    uint8_t f[FILE_BYTES + 1];
    FILE *h;
    uint32_t n;
    snprintf(path, sizeof path, DIR "%s.zoomies", name);
    h = fopen(path, "rb");
    if (!h)
        return 0;
    n = (uint32_t)fread(f, 1, sizeof f, h);
    fclose(h);
    return file_read(f, n, c) == SAVE_OK;
}

/* 96 bars of it, as a number: every event, its tick and all it says. hands: the drop, held keys and a knob, and in a caught loop yarn,
 * all at set moments. Not yarn while it wanders: what the band makes of that may change */
static uint32_t hash(const creation_t *c, int hands, uint32_t *events)
{
    static music_t m;
    uint32_t t, i, h = 0x811C9DC5u;
    begin(&m, c);
    *events = 0;
    for (t = 0; t < 96u * BAR; t++) {
        if (hands) {
            uint32_t bar = t / BAR, in = t % BAR;
            if (bar % 24u == 9u && in == 100u)
                music_charge(&m);
            if (bar % 16u == 5u && (in == 50u || in == 250u))
                music_toy(&m, in == 50u ? 1u << (bar / 16u % 4u) : 0u);
            if (bar % 32u == 20u && !in)
                m.zoom = (uint8_t)((m.zoom + 37u) % 101u);
            if (bar % 40u == 30u && in == 7u)
                music_call(&m, bar / 40u);
            if (m.caught && bar % 12u == 3u && in % 90u == 10u)
                music_drop(&m, (bar + in / 90u) % 16u);
        }
        m.nev = 0;
        music_tick(&m);
        for (i = 0; i < m.nev; i++) {
            const uint8_t b[8] = {(uint8_t)t, (uint8_t)(t >> 8), (uint8_t)(t >> 16), m.ev[i].kind, m.ev[i].note, m.ev[i].vel, m.ev[i].arg, 0};
            uint32_t k;
            for (k = 0; k < 8u; k++)
                h = (h ^ b[k]) * 0x01000193u;
            ++*events;
        }
    }
    return h;
}

static void one(uint32_t i, char *line, uint32_t size)
{
    creation_t c;
    uint32_t n, h;
    if (i < NSEEDS)
        fresh(&c, i * 2654435761u + 7u, i % SAVE_FIRST_VIBES);
    else if (!slurp(FILES[(i - NSEEDS) % NFILES], &c)) {
        printf("FAIL %s does not open (run from the repository)\n", FILES[(i - NSEEDS) % NFILES]);
        fails++;
        return;
    }
    h = hash(&c, i >= PLAINLY, &n);
    if (i < NSEEDS)
        snprintf(line, size, "seed%u %08x %u", (unsigned)i, (unsigned)h, (unsigned)n);
    else
        snprintf(line, size, "%s%s %08x %u", FILES[(i - NSEEDS) % NFILES], i < PLAINLY ? "" : "+hands", (unsigned)h, (unsigned)n);
}

static void check(void)
{
    FILE *f = fopen(DIR "events.txt", "r");
    char line[100], is[100];
    uint32_t i;
    for (i = 0; i < NTAPES; i++) {
        is[0] = 0;
        one(i, is, sizeof is);
        if (!f || !fgets(line, sizeof line, f))
            line[0] = 0;
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, is) && fails++ < 10)
            printf("FAIL it was \"%s\" and is \"%s\": something already made would sound different\n", line, is);
    }
    if (f)
        fclose(f);
    printf(fails ? "shape: %d FAILED\n" : "shape: %d seeds and creations of v1.1.0-beta1 play as they did, event for event\n", fails ? fails : (int)NTAPES);
}

#define NWAYS (32u * SAVE_FIRST_VIBES)
static void a_way(uint32_t i, char *line, uint32_t size)         /* half of them with hands on it, a quarter caught */
{
    creation_t c;
    uint32_t n, h, was = ways;
    ways = (uint8_t)(i / SAVE_FIRST_VIBES);
    fresh(&c, i * 2246822519u + 11u, i % SAVE_FIRST_VIBES);
    ways = (uint8_t)was;
    c.ph.caught = c.ph.held = i % 4u == 3u;
    h = hash(&c, (i / SAVE_FIRST_VIBES + i) % 2u, &n);
    snprintf(line, size, "ways%u-vibe%u %08x %u", (unsigned)(i / SAVE_FIRST_VIBES), (unsigned)(i % SAVE_FIRST_VIBES), (unsigned)h, (unsigned)n);
}

static void check_ways(void)
{
    FILE *f = fopen("tests/fixtures/v124/events.txt", "r");
    char line[100], is[100];
    uint32_t i, bad = 0;
    for (i = 0; i < NWAYS; i++) {
        a_way(i, is, sizeof is);
        if (!f || !fgets(line, sizeof line, f))
            line[0] = 0;
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, is) && bad++ < 10)
            printf("FAIL it was \"%s\" and is \"%s\": something already made would sound different\n", line, is);
    }
    if (f)
        fclose(f);
    fails += (int)bad;
    printf(bad ? "ways: %u FAILED\n" : "ways: all 32 of v1.2.4-beta1, in every vibe (%u), play as they did, event for event\n", bad ? bad : (unsigned)NWAYS);
}

/* ------------------------------------------------------------ the report --- */
#define BARS 88u
typedef struct { uint16_t lead[BARS * 16u]; uint8_t bass[BARS * 16u], root[BARS * 16u], part[BARS * 16u]; uint32_t chords[BARS][3]; } heard_t;     /* pitch classes; a note; who is on */

static uint32_t astray(const music_t *m)
{
    uint32_t s, n = 0;
    for (s = 0; s < MUS_STEPS; s++)
        n += m->hook[s].deg != m->home[s].deg || m->hook[s].rank != m->home[s].rank;
    return n;
}

static void listen(const creation_t *c, heard_t *h)
{
    static music_t m;
    uint32_t t, i;
    begin(&m, c);
    memset(h, 0, sizeof *h);
    for (t = 0; t < BARS * BAR; t++) {
        uint32_t s = t / MUS_TICKS;
        m.nev = 0;
        music_tick(&m);
        for (i = 0; i < m.nev; i++) {
            const mevent_t *e = &m.ev[i];
            if (e->kind == EV_NOTE)
                h->lead[s] |= (uint16_t)(1u << e->note % 12u);
            else if (e->kind == EV_BASS)
                h->bass[s] = e->note;
            else if (e->kind == EV_CHORD && e->arg < 3u)
                h->chords[s / 16u][e->arg] = e->note;
        }
        h->root[s] = (uint8_t)music_bass(&m);
        h->part[s] = m.section;
    }
}

static uint32_t bits(uint32_t x) { uint32_t n = 0; while (x) x &= x - 1u, n++; return n; }

static void report(void)
{
    static heard_t h;
    static music_t m;
    static const char *const PART[MUS_SECTIONS] = {"waking up", "finding their feet", "everybody", "a breather", "zoomies", "just the cats", "settling down"};
    static const char *const FEEL[NFEELS] = {"drive", "slow", "jagged", "gentle"};
    creation_t c;
    uint32_t v, i, s, t, k;
    printf("Rhythms of the tune, two bars, in 2,000 seeds at ZOOMIES 40:");
    for (v = 0; v < NFEELS; v++) {
        static uint32_t seen[2000];
        uint32_t n = 0, gaps = 0;
        for (i = 0; i < 2000u; i++) {
            uint32_t on = 0, run = 0, most = 0;
            music_init(&m, i + 1u);
            m.feel = (uint8_t)v;
            m.ways = ways;
            music_seed(&m, i + 1u);
            for (s = 0; s < MUS_STEPS; s++)
                on |= (uint32_t)(m.hook[s].rank < 46u) << s;
            for (k = 0; k < n && seen[k] != on; k++)
                ;
            if (k == n)
                seen[n++] = on;
            for (s = 0; s < 2u * MUS_STEPS; s++) {       /* round the corner too */
                run = on >> s % MUS_STEPS & 1u ? 0 : run + 1u;
                most = run > most ? run : most;
            }
            gaps += most >= 6u && most <= 12u;
        }
        printf(" %s %u (%u%% with a gap of 6 to 12 sixteenths)%s", FEEL[v], (unsigned)n, (unsigned)(gaps / 20u), v + 1u < NFEELS ? "," : ".\n");
    }
    for (k = 0; k < 2u; k++) {
        uint32_t at40 = 0, at640 = 0, home = 0;
        for (i = 0; i < 100u; i++) {
            stitch_t was[MUS_STEPS];
            music_init(&m, i + 1u);
            m.ways = ways;
            music_seed(&m, i + 1u);
            m.bed = k ? 1u << WHO_ZED : 0u;
            memcpy(was, m.home, sizeof was);
            for (t = 0; t < 640u * BAR; t++) {
                m.nev = 0;
                music_tick(&m);
                if (t == 40u * BAR)
                    at40 += astray(&m);
            }
            at640 += astray(&m);
            home += memcmp(was, m.home, sizeof was) != 0;
        }
        printf("Steps of 32 away from home, 100 seeds, Zed %s: %u.%u after 40 bars, %u.%u after 640. Home itself changed in %u.\n", k ? "in bed" : "up",
               (unsigned)(at40 / 100u), (unsigned)(at40 / 10u % 10u), (unsigned)(at640 / 100u), (unsigned)(at640 / 10u % 10u), (unsigned)home);
    }
    printf("\n%u bars of the song, 25 seeds a vibe. Alike: steps of 32 where the tune does the same as two bars before, or as the first time all of it played. "
           "In brackets: of the steps where either of them has a note, so that a rest they share is not counted as something they have in common. Both go by "
           "the name of the note, not its octave, its length or how hard it is played, and only by the tune: not the bass, the chords or Zed.\n", BARS);
    printf("| Vibe | Alike: two bars before | Alike: the start | Longest gap | Beats on the chord | Bass off the root | Chord changes in one time round | Chord notes move |\n| --- | --- | --- | --- | --- | --- | --- | --- |\n");
    {
        static uint32_t notes[MUS_SECTIONS], bars[MUS_SECTIONS];
        for (v = 0; v < SAVE_FIRST_VIBES; v++) {
            uint32_t before = 0, start = 0, pairs = 0, nb = 0, ns = 0, ob = 0, os = 0, gap = 0, beats = 0, on = 0, bass = 0, off = 0, moves = 0, moved = 0, kinds = 0;
            for (i = 0; i < 25u; i++) {
                uint32_t run = 0, most = 0, last[3] = {0}, had = 0;
                fresh(&c, i * 7919u + 3u, v);
                listen(&c, &h);
                for (s = 0; s < BARS * 16u; s++) {
                    uint32_t from = (h.root[s] + 120u) % 12u;
                    run = h.lead[s] ? 0 : run + 1u;
                    if (h.part[s] != 3u)                 /* (the breather is his rest: not a gap) */
                        most = run > most ? run : most;
                    else
                        run = 0;
                    notes[h.part[s]] += bits(h.lead[s]);
                    bars[h.part[s]] += s % 16u == 0u;
                    if (s % 4u == 0u && h.lead[s]) {
                        for (k = 0; k < 12u; k++)
                            if (h.lead[s] >> k & 1u) {
                                uint32_t g = (k + 12u - from) % 12u;
                                beats++;
                                on += g == 0u || g == 3u || g == 4u || g == 7u;
                            }
                    }
                    if (h.bass[s]) {
                        bass++;
                        off += h.bass[s] % 12u != from;
                    }
                }
                for (s = 6u; s < BARS / 2u; s++) {       /* phrases, from the first bar they are all awake */
                    uint32_t a = 0, b = 0;
                    if (h.part[s * 32u] == 3u || h.part[(s - 1u) * 32u] == 3u)
                        continue;
                    for (k = 0; k < 32u; k++) {
                        uint32_t is = h.lead[s * 32u + k], b4 = h.lead[(s - 1u) * 32u + k], st = h.lead[2u * 32u + k];
                        ob += (is | b4) != 0u;
                        nb += is && is == b4;
                        os += (is | st) != 0u;
                        ns += is && is == st;
                        a += h.lead[s * 32u + k] == h.lead[(s - 1u) * 32u + k];
                        b += h.lead[s * 32u + k] == h.lead[2u * 32u + k];
                    }
                    before += a;
                    start += b;
                    pairs++;
                }
                gap += most;
                for (s = 0; s < BARS; s += 2u) {
                    if (!h.chords[s][0])
                        continue;
                    if (had)
                        for (k = 0; k < 3u; k++) {
                            moves++;
                            moved += h.chords[s][k] > last[k] ? h.chords[s][k] - last[k] : last[k] - h.chords[s][k];
                        }
                    memcpy(last, h.chords[s], sizeof last);
                    had = 1;
                }
                for (s = 8u; s + 8u <= BARS; s += 8u) {
                    uint32_t same = 1;
                    for (k = 0; k < 8u * 16u; k++)
                        same &= h.root[s * 16u + k] == h.root[k];
                    kinds += !same;
                }
            }
            printf("| %s | %u.%u (%u%%) | %u.%u (%u%%) | %u.%u | %u%% | %u%% | %u of %u | %u.%u |\n", VIBES[v].name, before / pairs, before * 10u / pairs % 10u, nb * 100u / ob, start / pairs, start * 10u / pairs % 10u, ns * 100u / os,
                   gap / 25u, gap * 10u / 25u % 10u, on * 100u / beats, off * 100u / bass, kinds, 25u * (BARS / 8u - 1u), moved / moves, moved * 10u / moves % 10u);
        }
        printf("\nNotes of the tune in a bar, by part of the song:");
        for (k = 0; k < MUS_SECTIONS; k++)
            printf(" %s %u.%u%s", PART[k], notes[k] / bars[k], notes[k] * 10u / bars[k] % 10u, k + 1u < MUS_SECTIONS ? "," : ".\n");
    }
}

int main(int argc, char **argv)
{
    uint32_t i;
    char line[100];
    if (argc > 1 && !strcmp(argv[1], "report")) {
        ways = argc > 2 ? WAYS_NOW : 0;
        report();
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "write")) {
        for (i = 0; i < (argc > 2 ? NWAYS : NTAPES); i++) {
            (argc > 2 ? a_way : one)(i, line, sizeof line);
            puts(line);
        }
        return fails != 0;
    }
    check();
    check_ways();
    return fails != 0;
}

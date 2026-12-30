/* SPDX-License-Identifier: GPL-3.0-only */
/* The band and the loop, side by side, in numbers. What happens, not whether it is good: no score here is one to make bigger, and nothing is chosen by them.
 *   study [dev|held|last] [ZOOMIES]    the table: 8 vibes, 12 seeds each, 256 bars. dev: the seeds it was made with. held: others, looked at once the band was as good as done; one thing
 *                                  was changed after that (how often a tune is told plainly), so last: others again, looked at after everything
 *   study hour ENGINE SEED VIBE      what happened in an hour, phrase by phrase (or two bars of the loop's four chords)
 * With them three that are known: `the same two bars` for ever, an `ostinato` under a tune that develops as slowly as it can, and `shuffled`: the
 * band's own bars in an order without sense. A number that can't tell those from music is of no use, and one of them always does badly somewhere. */
#include "tune.h"

#define NB 256u
#define NS 12u
typedef struct { uint8_t lead[NB * 16u], len[NB * 16u], bass[NB * 16u], spark[NB * 16u], part[NB], chord[NB][3], pad[NB]; } score_t;
enum { E_LOOP, E_BAND, E_SAME, E_OSTINATO, E_SHUFFLED, NKINDS };
static const char *const NAME[NKINDS] = {"the loop (1.2.4)", "**the living band**", "control: the same two bars", "control: ostinato", "control: shuffled"};

static int zoom = -1;
static uint32_t mix(uint32_t h) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return h ^ h >> 15; }

static void play(score_t *o, uint32_t engine, uint32_t seed, uint32_t vibe)
{
    static music_t m;
    creation_t c;
    uint32_t t, i, k;
    vibe = SHELF[engine == E_LOOP ? LOOK_FIRST : LOOK_NOW][vibe];
    tune_creation(&c, seed, vibe, engine == E_LOOP ? ENGINE_LOOP : ENGINE_BAND, engine == E_LOOP ? LOOK_FIRST : LOOK_NOW);
    if (zoom >= 0) {
        c.zoom = (uint8_t)zoom;
        creation_fresh(&c, profile(c.look, c.vibe)->feel);
    }
    tune_begin(&m, &c);
    memset(o, 0, sizeof *o);
    for (t = 0; t < NB * BAR; t++) {
        uint32_t s = t / MUS_TICKS, b = t / BAR;
        m.nev = 0;
        music_tick(&m);
        for (i = 0; i < m.nev; i++) {
            const mevent_t *e = &m.ev[i];
            if (e->kind == EV_NOTE && m.charge != CHARGE_BUILD)
                o->lead[s] = e->note, o->len[s] = m.ev_len[i];
            else if (e->kind == EV_SPARK)
                o->spark[s] = e->note;
            else if (e->kind == EV_BASS)
                o->bass[s] = e->note;
            else if (e->kind == EV_CHORD && e->arg < 3u)
                o->chord[b][e->arg] = e->note, o->pad[b] = 1;
        }
        if (t % BAR == 0u) {
            o->part[b] = m.section;
            if (b && !o->pad[b])
                memcpy(o->chord[b], o->chord[b - 1u], 3);
        }
    }
    if (engine == E_SAME || engine == E_OSTINATO)
        for (k = 0; k < NB * 16u; k++) {
            uint32_t from = 32u * 4u + k % 32u;
            o->bass[k] = o->bass[from];
            o->spark[k] = o->spark[from];
            if (engine == E_SAME)
                o->lead[k] = o->lead[from], o->len[k] = o->len[from];
            else if (k % 128u >= 96u)            /* one end in four is its own */
                o->lead[k] = o->lead[96u + k % 32u + 128u * (k / 512u % 4u)];
            else
                o->lead[k] = o->lead[from + k / 1024u % 2u * 32u];
            memcpy(o->chord[k / 16u], o->chord[8u + k / 16u % 2u], 3);
        }
    if (engine == E_SHUFFLED) {
        static score_t was;
        was = *o;
        for (k = 0; k < NB; k++) {
            uint32_t a = mix(seed * 31u + k) % NB, b = mix(seed * 77u + k) % NB, g = mix(seed * 99u + k) % NB, q;
            for (q = 0; q < 16u; q++) {
                o->lead[k * 16u + q] = was.lead[a * 16u + mix(k * 16u + q) % 16u];        /* (and its notes in any order) */
                o->bass[k * 16u + q] = was.bass[b * 16u + q];
                o->spark[k * 16u + q] = was.spark[g * 16u + q];
            }
            memcpy(o->chord[k], was.chord[b], 3);
        }
    }
}

typedef struct { double n, sum; } mean_t;
static void add(mean_t *m, double x) { m->n += 1; m->sum += x; }
static double is(const mean_t *m) { return m->n ? m->sum / m->n : 0; }

/* two bars against two others, only where at least one of them has a note. -1: both are silent, which says nothing. how 0: the same note, octave and
 * all; 1: only when */
static double alike(const uint8_t *a, const uint8_t *b, uint32_t n, int how)
{
    uint32_t s, both = 0, any = 0;
    for (s = 0; s < n; s++) {
        any += a[s] || b[s];
        both += a[s] && b[s] && (how || a[s] == b[s]);
    }
    return any ? (double)both / any : -1;
}

/* a turn of phrase: three notes in a row, how far apart in time, and which way and about how far they move. Not at what pitch: so it is found again when
 * a tune comes back higher, with another end, or in another part of the bar */
#define CELLS 4096u
static uint32_t cell(const uint8_t *l, uint32_t s, uint32_t end)
{
    uint32_t at[3], k, n = 0;
    int32_t a, b;
    for (k = s; k < end && n < 3u; k++)
        if (l[k])
            at[n++] = k;
    if (n < 3u || at[1] - at[0] > 8u || at[2] - at[1] > 8u)
        return CELLS;
    a = l[at[1]] - l[at[0]], b = l[at[2]] - l[at[1]];
#define WAY(x) ((x) == 0 ? 0u : (x) > 0 ? ((x) > 4 ? 2u : 1u) : ((x) < -4 ? 4u : 3u))
    return (at[1] - at[0] - 1u) * 8u * 25u + (at[2] - at[1] - 1u) * 25u + WAY(a) * 5u + WAY(b);
}

enum { M_2, M_8, M_32, M_RHY, M_KIN, M_NEW, M_RETURN, M_PROG, M_CLASH, M_REST, M_BUSY, M_FILL, M_LOCK, M_BASS, M_SEEDS, M_SEEDR, NM };
static const char *const WHAT[NM] = {
    "tune: the same note as 2 bars before", "... as 8 bars before", "... as 32 bars before", "rhythm of the tune as 2 bars before",
    "turns of phrase heard before in it", "different 2-bar tunes, of the 128", "comes back after 16 bars or more as something else",
    "different chord sequences of 8 bars, of the 32", "notes on a beat that rub against the chord", "2 bars without the tune", "busiest eighth against calmest, notes a bar",
    "Zed plays where the tune doesn't", "G plays with the tune", "different bars of bass, of the 256", "two seeds: the same note in the first 8 bars", "two seeds: the same rhythm"};
static const int PCT[NM] = {1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 2, 1, 1, 0, 1, 1};

static void count(const score_t *o, mean_t *m)
{
    static uint8_t seen[CELLS];
    uint32_t w, s, k, kin = 0, cells = 0, fresh = 0, back = 0, prog = 0, rub = 0, beats = 0, rest = 0, fill = 0, sparks = 0, lock = 0, low = 0, kinds = 0, per[NB / 8u];
    static uint32_t names[NB / 8u][8];           /* a chord by its notes, however they lie */
    static const uint32_t LAG[3] = {1, 4, 16};
    memset(seen, 0, sizeof seen);
    for (w = 0; w < NB / 2u; w++) {
        const uint8_t *l = o->lead + w * 32u;
        double most = -1, lately = -1, x;
        uint32_t notes = 0;
        for (s = 0; s < 32u; s++)
            notes += l[s] != 0;
        rest += !notes;
        for (k = 0; k < 3u; k++)
            if (w >= LAG[k] && (x = alike(l, l - 32u * LAG[k], 32, 0)) >= 0)
                add(&m[M_2 + k], x);
        if (w && (x = alike(l, l - 32, 32, 1)) >= 0)
            add(&m[M_RHY], x);
        if (notes < 2u)
            continue;
        for (k = 0; k < w; k++) {
            x = alike(l, o->lead + k * 32u, 32, 0);
            if (k + 8u <= w)
                most = x > most ? x : most;
            else
                lately = x > lately ? x : lately;
        }
        fresh += most < 0.999 && lately < 0.999;
        back += most >= 0.7 && lately < 0.5;             /* it was away, and here it is */
    }
    for (s = 0; s < NB * 16u; s++) {
        uint32_t c, b = s / 16u;
        if (o->lead[s] && (c = cell(o->lead, s, NB * 16u)) < CELLS) {
            if (s >= 32u * 16u) {
                cells++;
                kin += seen[c] > 1u;
            }
            if (seen[c] < 255u)
                seen[c]++;
        }
        if (o->lead[s] && s % 4u == 0u && o->chord[b][0]) {
            uint32_t bad = 0;
            for (k = 0; k < 3u; k++) {
                uint32_t g = (o->lead[s] + 120u - o->chord[b][k]) % 12u;
                bad |= g == 1u || g == 11u;
            }
            beats++;
            rub += bad;
        }
        if (o->spark[s])
            sparks++, fill += !o->lead[s];
        if (o->bass[s])
            low++, lock += o->lead[s] != 0;
    }
    for (w = 0; w < NB / 8u; w++) {
        uint32_t of[8], q;
        for (k = 0; k < 8u; k++)
            for (of[k] = 0, q = 0; q < 3u; q++)
                of[k] |= 1u << o->chord[w * 8u + k][q] % 12u;
        for (k = 0; k < w && memcmp(of, names[k], sizeof of); k++)
            ;
        memcpy(names[w], of, sizeof of);
        prog += k == w;
        for (per[w] = 0, s = 0; s < 128u; s++)
            per[w] += (o->lead[w * 128u + s] != 0) + (o->bass[w * 128u + s] != 0) + (o->spark[w * 128u + s] != 0);
    }
    for (w = 0; w < NB; w++) {
        for (k = 0; k < w && memcmp(o->bass + w * 16u, o->bass + k * 16u, 16); k++)
            ;
        kinds += k == w;
    }
    for (w = 1; w < NB / 8u; w++)
        for (k = w; k && per[k] < per[k - 1u]; k--) {
            uint32_t t = per[k];
            per[k] = per[k - 1u];
            per[k - 1u] = t;
        }
    if (cells)
        add(&m[M_KIN], (double)kin / cells);
    add(&m[M_NEW], fresh);
    add(&m[M_RETURN], back);
    add(&m[M_PROG], prog);
    if (beats)
        add(&m[M_CLASH], (double)rub / beats);
    add(&m[M_REST], rest / (NB / 2.0));
    for (s = 0, k = 0, w = 0; w < 4u; w++)
        s += per[w], k += per[NB / 8u - 1u - w];
    add(&m[M_BUSY], (k + 1.0) / (s + 1.0));
    if (sparks)
        add(&m[M_FILL], (double)fill / sparks);
    if (low)
        add(&m[M_LOCK], (double)lock / low);
    add(&m[M_BASS], kinds);
}

static void table(uint32_t base)
{
    static score_t o;
    static uint8_t first[NS][128];
    static mean_t by[NSHELF][NKINDS][NM], all[NKINDS][NM];
    uint32_t e, v, i, k, q;
    for (e = 0; e < NKINDS; e++)
        for (v = 0; v < NSHELF; v++) {
            mean_t *m = by[v][e];
            for (i = 0; i < NS; i++) {
                play(&o, e, base + i * 7919u + v * 101u, v);
                count(&o, m);
                memcpy(first[i], o.lead, 128);
                for (k = 0; k < i; k++) {
                    double x = alike(first[i], first[k], 128, 0), y = alike(first[i], first[k], 128, 1);
                    if (x >= 0)
                        add(&m[M_SEEDS], x), add(&m[M_SEEDR], y);
                }
            }
            for (q = 0; q < NM; q++)
                all[e][q].n += m[q].n, all[e][q].sum += m[q].sum;
        }
#define SHOW(q, x) PCT[q] == 1 ? printf(" %.0f%% |", 100 * (x)) : printf(PCT[q] ? " %.1f x |" : " %.1f |", x)
    printf("| %u bars, %u seeds a vibe, the 8 on the shelf |", NB, NS);
    for (e = 0; e < NKINDS; e++)
        printf(" %s |", NAME[e]);
    printf("\n| --- | --- | --- | --- | --- | --- |\n");
    for (q = 0; q < NM; q++) {
        printf("| %s |", WHAT[q]);
        for (e = 0; e < NKINDS; e++)
            SHOW(q, is(&all[e][q]));
        printf("\n");
    }
    printf("\n| By vibe: loop, band | 2 bars before | 8 before | heard before | different 2 bars | comes back | rubs | no tune | seeds alike |\n| --- | --- | --- | --- | --- | --- | --- | --- | --- |\n");
    for (v = 0; v < NSHELF; v++) {
        static const uint8_t SOME[8] = {M_2, M_8, M_KIN, M_NEW, M_RETURN, M_CLASH, M_REST, M_SEEDS};
        printf("| %s |", VIBES[SHELF[LOOK_NOW][v]].name);
        for (k = 0; k < 8u; k++) {
            double x = is(&by[v][E_LOOP][SOME[k]]), y = is(&by[v][E_BAND][SOME[k]]);
            PCT[SOME[k]] == 1 ? printf(" %.0f%%, %.0f%% |", 100 * x, 100 * y) : printf(" %.0f, %.0f |", x, y);
        }
        printf("\n");
    }
}

static void hour(uint32_t engine, uint32_t seed, uint32_t vibe)
{
    static const char *const FORM[NFORMS] = {"goes round", "asks, answers", "left hanging", "climbs", "stretched", "bare bones", "mirrored", "three against four", "waits", "late, dressed up", "drummed", "partner first"};
    static const char *const CH[NCHORDS] = {"home", "away", "turned", "wide", "chapter's"}, *const GG[NG] = {"plain", "talks", "with the tune", "pedal", "walks", "few", "rolls"};
    static const char *const ZZ[NZED] = {"bell", "echo", "lace", "counter", "twin", "hush", "clock", "runs", "drips", "replies", "plucks"}, *const SU[NSUBJ] = {"HOME", "partner", "new", "yours"};
    static const char *const PA[MUS_SECTIONS] = {"waking up", "finding their feet", "everybody", "a breather", "zoomies", "just the cats", "settling down"};
    static music_t m;
    creation_t c;
    uint32_t t = 0, i, bars, notes[3] = {0};
    tune_creation(&c, seed, vibe, engine, engine == ENGINE_LOOP ? LOOK_FIRST : LOOK_NOW);
    tune_begin(&m, &c);
    bars = 60u * c.bpm10 / 40u;
    printf("| min | bar | part | tune | told | chords | G | Zed | notes a bar: Pancake, G, Zed |  |\n| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |\n");
    for (; t < bars * BAR; t++) {
        m.nev = 0;
        music_tick(&m);
        if (t % (8u * BAR) == 0u) {
            uint32_t sec = t / BAR * 2400u / c.bpm10;
            notes[0] = notes[1] = notes[2] = 0;
            printf("| %u:%02u | %u | %s |", sec / 60u, sec % 60u, t / BAR, PA[m.section]);
            if (engine == ENGINE_BAND)
                printf(" %s | %s | %s | %s | %s |", SU[m.mind.lead], FORM[m.mind.now[DIM_FORM]], CH[m.mind.now[DIM_CHORDS]], GG[m.mind.now[DIM_BASS]], ZZ[m.mind.now[DIM_ZED]]);
            else
                printf(" the loop | | | | |");
        }
        for (i = 0; i < m.nev; i++) {
            notes[0] += m.ev[i].kind == EV_NOTE;
            notes[1] += m.ev[i].kind == EV_BASS;
            notes[2] += m.ev[i].kind == EV_SPARK;
        }
        if (t % (8u * BAR) == 8u * BAR - 1u)
            printf(" %u, %u, %u | %s%s%s |\n", notes[0] / 8u, notes[1] / 8u, notes[2] / 8u, engine == ENGINE_BAND && m.mind.back ? "home again " : "", engine == ENGINE_BAND && m.mind.drop ? "the dog comes " : "",
                   engine == ENGINE_BAND && m.plan.fin ? "lands" : "");
    }
}

int main(int argc, char **argv)
{
    if (argc > 4 && !strcmp(argv[1], "hour"))
        hour((uint32_t)atoi(argv[2]) % NENGINES, (uint32_t)atoi(argv[3]), (uint32_t)atoi(argv[4]) % NVIBES);
    else
        zoom = argc > 2 ? atoi(argv[2]) : -1, table(argc > 1 && !strcmp(argv[1], "held") ? 900001u : argc > 1 && !strcmp(argv[1], "last") ? 7000033u : 1u);
    return 0;
}

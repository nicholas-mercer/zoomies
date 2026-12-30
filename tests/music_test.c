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

static uint8_t ways;                     /* what set() makes tunes with */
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
    m->ways = ways;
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

/* Pancake answers: two or more, then a pause, and he throws them back in the same rhythm, home at the end, over nothing of yours. One
 * alone, one chord, a caught loop or him in bed: nothing. And a tune nobody plays into never knows the difference */
static void run_to(music_t *m, uint32_t t)
{
    while (m->now < t) {
        m->nev = 0;
        music_tick(m);
    }
}
static void answers(void)
{
    static music_t m;
    uint32_t n, i, k, given = 0, crowded = 0, gone = 0;
    for (n = 1; n <= 500u; n++) {
        uint32_t r = n * 2654435761u, count = 2u + r % 7u, at = (64u + r / 8u % 32u) * MUS_TICKS, step[9], key[9], got = 0, first = 0, late = 0, heard = 0, from;
        set(&m, n, n % NMOODS, n % NFEELS, (uint32_t)ZOOM[n % 6u]);
        for (i = 0; i < count; i++) {
            run_to(&m, at);
            r = r * 1664525u + 1013904223u;
            step[i] = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
            key[i] = r >> 9 & 15u;
            music_drop(&m, key[i]);
            at += (1u + (r >> 20) % 4u) * MUS_TICKS;
        }
        while (step[count - 1u] - step[first] > 15u)     /* a bar of it is as much as he keeps in mind */
            first++;
        run_to(&m, step[count - 1u] * MUS_TICKS);
        run_to(&m, (step[count - 1u] + MUS_PAUSE) * MUS_TICKS);
        NEED(!m.reply, "phrase %u: answered before the pause", n);
        run_to(&m, (step[count - 1u] + MUS_PAUSE + 1u) * MUS_TICKS);
        if (!m.reply) {
            crowded++;
            NEED(count > 4u, "phrase %u: %u notes, and no answer", n, count);
            continue;
        }
        given++;
        from = m.reply_step;
        NEED(from > step[count - 1u] + MUS_PAUSE && from <= step[first] + 28u, "phrase %u: the answer is not next", n);
        for (i = first; i < count; i++) {
            k = (from + step[i] - step[first]) % MUS_STEPS;
            NEED(m.keep[k], "phrase %u: not your rhythm", n);
            got |= 1u << k;
        }
        NEED(!(m.reply & ~got), "phrase %u: a note that is not in your rhythm", n);
        k = (from + step[count - 1u] - step[first]) % MUS_STEPS;
        NEED(m.reply >> k & 1u && m.drop[k] % 5u == 0u, "phrase %u: it does not come home (%u)", n, m.drop[k]);
        for (i = 0; i < count; i++)
            NEED(!(m.reply >> step[i] % MUS_STEPS & 1u) && (m.drop[step[i] % MUS_STEPS] == key[i] || (i + 1u < count && step[i + 1u] == step[i])),
                  "phrase %u: something you threw was written over", n);
        for (got = m.reply; m.now < (from + MUS_STEPS) * MUS_TICKS;) {   /* all of it is heard, once, in its place */
            uint32_t s = m.now / MUS_TICKS, on, note = music_note(&m, m.drop[s % MUS_STEPS]), hit = 0;
            on = got >> s % MUS_STEPS & 1u && s >= from && m.now % MUS_TICKS == (s & 1u ? m.swing * 9u / 100u : 0u);
            m.nev = 0;
            music_tick(&m);
            for (i = 0; i < m.nev; i++)
                hit |= m.ev[i].kind == EV_NOTE && m.ev[i].note == note;
            late += on && !hit;
            heard += on && hit;
        }
        NEED(!late && heard, "phrase %u: %u of the answer not heard", n, late);
        run_to(&m, m.now + 30u * MUS_STEPS * MUS_TICKS);
        gone += !m.reply;
    }
    NEED(given > 440u, "only %u of 500 phrases answered", given);
    NEED(gone == given, "%u answers never faded", given - gone);
    printf("  Pancake answers %u of 500 phrases, all those of up to four notes; in %u long ones yours was where his last would go\n", given, crowded);
    for (n = 1; n <= 40u; n++)                   /* when he does not */
        for (k = 0; k < 4u; k++) {
            set(&m, n, n % NMOODS, n % NFEELS, 40);
            m.bed = k == 2u ? 1u << WHO_PANCAKE : 0u;
            run_to(&m, 65u * MUS_TICKS);
            if (k == 3u)
                music_catch(&m, 1);
            music_drop(&m, 3);
            if (k == 1u)
                music_drop(&m, 6);               /* two at once are one throw */
            for (i = 1; k > 1u && i < 4u; i++) {
                run_to(&m, (65u + 2u * i) * MUS_TICKS);
                music_drop(&m, 3u + i);
            }
            run_to(&m, 90u * MUS_TICKS);
            NEED(!m.reply, "seed %u: answered %s", n, k == 0u ? "one note" : k == 1u ? "one chord" : k == 2u ? "from bed" : "into a caught loop");
        }
    for (n = 1; n <= 40u; n++) {                 /* mashing: at most one answer hangs there, and never in the middle of it */
        uint32_t r = n;
        set(&m, n, n % NMOODS, n % NFEELS, 60);
        for (i = 0; i < 200u; i++) {
            run_to(&m, (64u + i) * MUS_TICKS);
            r = r * 1664525u + 1013904223u;
            music_drop(&m, r >> 12 & 15u);
            NEED(!m.reply, "seed %u: answered while you were still playing", n);
        }
        run_to(&m, (64u + 220u) * MUS_TICKS);
        for (i = 0, k = 0; i < MUS_STEPS; i++)
            k += m.reply >> i & 1u;
        NEED(k <= MUS_HEARD, "seed %u: %u in the answer", n, k);
    }
}

/* The last times round, caught afterwards: each comes back as it was HEARD, note for note, though the boys have changed it since, some of
 * it before that time round was even over */
static uint32_t listen(music_t *m, uint32_t steps, mevent_t *to)
{
    uint32_t t, i, n = 0;
    for (t = 0; t < steps * MUS_TICKS; t++) {
        m->nev = 0;
        music_tick(m);
        for (i = 0; i < m->nev; i++)
            if (m->ev[i].kind != EV_BEAT && n < 600u) {
                uint32_t step = t / MUS_TICKS, late = step & 1u ? m->swing * 9u / 100u : 0u;
                to[n] = m->ev[i];
                to[n].arg = (uint8_t)(step | (step % 8u == 7u && t % MUS_TICKS > late ? 0x80u : 0u));   /* (when, in place of where) */
                n++;
            }
    }
    return n;
}
/* 0: the same. 1: but for the tail of a stutter on the last step before the boys have a go: it stuttered on as they had just left it, and a
 * stitch cannot be two things. 2: not the same */
static uint32_t unlike(const mevent_t *a, uint32_t na, const mevent_t *b, uint32_t nb)
{
    uint32_t i = 0, k = 0, tail = na != nb || memcmp(a, b, na * sizeof *a);
    for (;; i++, k++) {
        while (i < na && a[i].arg & 0x80u)
            i++;
        while (k < nb && b[k].arg & 0x80u)
            k++;
        if (i == na || k == nb)
            return i != na || k != nb ? 2u : tail;
        if (memcmp(&a[i], &b[k], sizeof *a))
            return 2;
    }
}
static void before(void)
{
    static music_t m, then;
    static passes_t log;
    static mevent_t a[2][600], b[600];
    uint32_t seed, r, i, turns = 0, differs = 0, odd = 0, tails = 0;
    for (seed = 1; seed <= 120; seed++) {
        uint32_t na[2] = {0, 0}, air[2] = {1, 1};
        stitch_t end[2][MUS_STEPS];
        set(&m, seed, seed % NMOODS, seed % NFEELS, (uint32_t)ZOOM[1u + seed % 5u]);
        m.song = seed & 1u;
        m.bed = seed % 5u == 0u ? 1u << WHO_ZED : 0u;
        memset(&log, 0, sizeof log);
        m.log = &log;
        for (r = 0; r < 24u; r++) {
            uint32_t was = log.done, n, w = r & 1u;
            air[w] = m.reply | m.nheard;
            for (i = 0; i < MUS_BOUNCES; i++)
                air[w] |= m.bounce[i].live;
            na[w] = listen(&m, MUS_STEPS, a[w]);
            memcpy(end[w], m.hook, sizeof end[w]);
            w ^= 1u;                                     /* the one before: written off as this one began */
            if (r && log.done != was && !air[w]) {
                phrase_t p;
                const pass_t *it = &log.pass[log.at ^ 1u];
                NEED(it->turn == r - 1u, "seed %u: time round %u is written down as %u", seed, r - 1u, it->turn);
                music_pass(&m, it, &p);
                memcpy(&then, &m, sizeof m);
                then.log = 0;
                music_put(&then, &p);
                then.now = (r + 3u) * MUS_STEPS * MUS_TICKS;     /* under the same chord as it was */
                then.surge = 0;
                then.charge = CHARGE_NO;
                n = listen(&then, MUS_STEPS, b);
                turns++;
                i = unlike(a[w], na[w], b, n);
                odd += i == 2u;
                tails += i == 1u;
                for (i = 0; i < MUS_STEPS; i++)
                    if (end[w][i].deg != p.hook[i].deg || end[w][i].rank != p.hook[i].rank) {
                        differs++;
                        break;
                    }
            }
            if (r % 8u == 2u) {                          /* (some yarn, so that there is some to catch) */
                music_drop(&m, seed % 16u);
                music_drop(&m, (seed + 5u) % 16u);
            }
        }
    }
    NEED(turns > 1000u, "only %u times round to compare", turns);
    NEED(!odd, "%u of %u times round come back otherwise than they were heard", odd, turns);
    NEED(tails * 50u < turns, "%u of %u times round differ in the tail of a stutter", tails, turns);
    NEED(differs * 2u > turns, "only %u of %u had changed by their end: this shows nothing", differs, turns);
    printf("  %u times round caught afterwards: %u not as heard, %u but for the tail of one stutter; %u had already changed by their end\n", turns, odd, tails, differs);
}

/* WAY_THEME, against the same tune without it. The boys and Zed do the same in both, only two parts of the song differ, never in more than
 * a quarter of the loop (in a tune with few notes that can be half of them), and each ends on the tune as it is */
static void theme(void)
{
    static music_t a, b;
    uint32_t seed, r, s, k, passes = 0, other = 0, tunes = 0, most = 0;
    for (seed = 1; seed <= 200; seed++) {
        uint32_t heard = 0, whole = 0;
        ways = 0;
        set(&a, seed, seed % NMOODS, seed % NFEELS, 40);
        ways = WAY_THEME;
        set(&b, seed, seed % NMOODS, seed % NFEELS, 40);
        a.song = b.song = 1;
        music_top(&a);
        music_top(&b);
        for (r = 0; r < 44u; r++) {
            uint32_t on = 0, off = 0, part = 0, turn = 0;
            for (s = 0; s < MUS_STEPS * MUS_TICKS; s++) {
                a.nev = b.nev = 0;
                music_tick(&a);
                music_tick(&b);
                if (s == MUS_STEPS * MUS_TICKS / 2u)     /* in the middle of it: which it is, and how it goes */
                    for (part = b.section, turn = b.now / (32u * MUS_TICKS) - b.part_bar / 2u, k = 0; k < MUS_STEPS; k++) {
                        stitch_t x = music_stitch(&a, k), y = music_stitch(&b, k);
                        uint32_t p = (uint32_t)music_plays(&a, &x), q = (uint32_t)music_plays(&b, &y);
                        on += p | q;
                        off += p != q || (p && x.deg != y.deg);
                    }
                NEED(b.section == 4u || b.section == 5u || (a.nev == b.nev && !memcmp(a.ev, b.ev, a.nev * sizeof a.ev[0])), "tune %u: something else changed, part %u", seed, b.section);
            }
            NEED(!memcmp(a.hook, b.hook, sizeof a.hook) && !memcmp(a.home, b.home, sizeof a.home) && a.rng == b.rng, "tune %u: it got at the tune itself", seed);
            NEED(off <= MUS_STEPS / 4u && off * 2u <= on, "tune %u: %u of %u stitches differ", seed, off, on);
            NEED(!off || (part == 4u && turn % 2u == 0u) || (part == 5u && (turn == 1u || turn == 2u)), "tune %u: part %u, time round %u is not as it should be", seed, part, turn);
            most = off * 100u / (on ? on : 1u) > most ? off * 100u / (on ? on : 1u) : most;
            passes++;
            other += off != 0u;
            heard += off;
            whole += part == 5u && !off;
        }
        tunes += heard != 0u;
        NEED(whole >= 2u, "tune %u: it never comes home", seed);
    }
    NEED(tunes > 195u, "only %u of 200 tunes go anywhere", tunes);
    printf("  the theme: %u of 200 tunes go somewhere, in %u of 100 times round, by %u%% of the stitches at most, and all come home\n", tunes, other * 100u / passes, most);
}

/* WAY_LEAD, against the same tune without it: one bass note at most in two bars differs, the last eighth before the chord moves; it is in the
 * mood, within four semitones of where he goes, and does not rub against the tune there */
static void leads(void)
{
    static music_t a, b;
    uint32_t seed, t, i, k, led = 0, chances = 0, sames = 0;
    for (seed = 1; seed <= 300; seed++) {
        ways = 0;
        set(&a, seed, seed % NMOODS, seed % NFEELS, 40);
        ways = WAY_LEAD;
        set(&b, seed, seed % NMOODS, seed % NFEELS, 40);
        a.song = b.song = seed & 1u;
        for (t = 0; t < 64u * 16u * MUS_TICKS; t++) {
            uint32_t step = t / MUS_TICKS, na = 0, nb = 0, bass = 0, late = step & 1u ? b.swing * 9u / 100u : 0u, moves = b.bass == BASS_OFFBEAT || b.bass == BASS_PULSE || b.bass == BASS_LOPE;
            uint32_t s = music_at(&b, step);
            a.nev = b.nev = 0;
            music_tick(&a);
            music_tick(&b);
            for (i = 0; i < a.nev; i++)          /* all but the bass */
                if (a.ev[i].kind != EV_BASS)
                    a.ev[na++] = a.ev[i];
            for (i = 0; i < b.nev; i++)
                if (b.ev[i].kind != EV_BASS)
                    b.ev[nb++] = b.ev[i];
                else
                    bass = b.ev[i].note;
            NEED(na == nb && !memcmp(a.ev, b.ev, na * sizeof a.ev[0]) && a.rng == b.rng, "tune %u: more than the bass changed", seed);
            if (!music_awake(&b, WHO_G) || step % 32u != 30u || t % MUS_TICKS != late || b.charge)
                continue;
            chances += moves;
            if (!bass || (bass + 120u - music_bass(&b)) % 12u == 0u) {
                sames += moves;
                continue;
            }
            led++;
            NEED(moves, "tune %u: a long note was cut short", seed);
            NEED(music_in_mood(&b, bass), "tune %u: he leads with %u, not in the mood", seed, bass);
            k = b.chord;
            b.chord = (uint8_t)((k + 1u) % 4u);
            i = (bass + 120u - music_bass(&b)) % 12u;
            b.chord = (uint8_t)k;
            NEED(i <= 4u || i >= 8u, "tune %u: he is %u semitones from where he goes", seed, i);
            for (k = 0; k < nb; k++)
                if (b.ev[k].kind == EV_NOTE && !b.bounce[0].live) {
                    i = (bass + 120u - b.ev[k].note) % 12u;
                    NEED(i != 1u && i != 6u && i != 11u, "tune %u: %u rubs against %u at step %u", seed, bass, b.ev[k].note, s);
                }
        }
    }
    NEED(led * 2u > chances, "he leads only %u times of %u", led, chances);
    printf("  G leads into %u of %u chords, and stays put for %u\n", led, chances, sames);
}

/* WAY_BREATH, against the same seed without it: as many notes at every ZOOMIES, and a rest at the end where there was none */
static void breath(void)
{
    static music_t a, b;
    static const char *const FEEL[NFEELS] = {"drive", "slow", "jagged", "gentle"};
    uint32_t seed, z, s, f;
    for (f = 0; f < NFEELS; f++) {
        uint32_t was = 0, is = 0, full = 0, least = 99, ends = 0;
        for (seed = 1; seed <= 1000; seed++) {
            uint32_t ra = 0, rb = 0;
            ways = 0;
            set(&a, seed, 0, f, 40);
            ways = WAY_BREATH;
            set(&b, seed, 0, f, 40);
            NEED(a.rng == b.rng && !memcmp(a.spark, b.spark, sizeof a.spark), "seed %u: more than the tune changed", seed);
            for (z = 0; z <= 100u; z++) {
                uint32_t na = 0, nb = 0;
                a.stir = b.stir = (uint8_t)z;
                for (s = 0; s < MUS_STEPS; s++) {
                    na += (uint32_t)music_plays(&a, &a.hook[s]);
                    nb += (uint32_t)music_plays(&b, &b.hook[s]);
                }
                NEED(na == nb, "seed %u at ZOOMIES %u: %u notes, and it was %u", seed, z, nb, na);
            }
            a.stir = b.stir = 40;
            for (s = MUS_STEPS; s-- && !music_plays(&a, &a.hook[s]); )
                ra++;
            for (s = MUS_STEPS; s-- && !music_plays(&b, &b.hook[s]); )
                rb++;
            NEED(b.hook[MUS_STEPS - 1u - rb].deg == 5 || b.hook[MUS_STEPS - 1u - rb].rank >= 46u, "seed %u: the last note is not home", seed);
            was += ra;
            is += rb;
            least = rb < least ? rb : least;
            ends += rb < 8u;
            b.stir = 100;
            for (z = 0, s = 24; s < MUS_STEPS; s++)
                z += (uint32_t)music_plays(&b, &b.hook[s]);
            full += z;
        }
        printf("  a breath, %s: %u.%u sixteenths at the end of the loop, it was %u.%u; never under %u. The last note is in the last half bar in %u of 100. At ZOOMIES 100, %u.%u notes there\n", FEEL[f], is / 1000u, is / 100u % 10u,
               was / 1000u, was / 100u % 10u, least, ends / 10u, full / 1000u, full / 100u % 10u);
        NEED(least >= 2u, "%s: some do not breathe", FEEL[f]);
    }
}

/* WAY_CHORDS: three notes of the mood on every root (or the root itself), the first chord always the same one, the third another every other
 * time; the voices move less than they did; and a caught loop goes round the same four */
static void chords(void)
{
    static music_t m;
    uint32_t mood, key, way, t, i, moved[2] = {0, 0};
    for (mood = 0; mood < NMOODS; mood++)
        for (key = 0; key < 12u; key++)
            for (way = 0; way < 2u; way++) {
                uint32_t last[3] = {0}, now[3] = {0}, first = 0, thirds[2] = {0, 0}, held[4] = {0}, bar = 0;
                ways = way ? WAY_CHORDS : 0;
                set(&m, key + 1u, mood, 0, 40);
                m.root = (uint8_t)(key > 6u ? 36u + key : 48u + key);
                music_top(&m);
                for (t = 0; t < 96u * 16u * MUS_TICKS; t++) {
                    uint32_t n = 0;
                    m.nev = 0;
                    if (t == 60u * 16u * MUS_TICKS)
                        music_catch(&m, 1);
                    music_tick(&m);
                    for (i = 0; i < m.nev; i++)
                        if (m.ev[i].kind == EV_CHORD)
                            now[n++ % 3u] = m.ev[i].note;
                    if (!n)
                        continue;
                    bar = t / (16u * MUS_TICKS);
                    NEED(n == 3u && now[0] != now[1] && now[1] != now[2] && now[0] != now[2], "mood %u key %u: a chord of %u notes", mood, key, n);
                    for (i = 0; i < 3u; i++) {
                        NEED(!way || (now[i] >= 38u && now[i] <= 69u), "mood %u key %u: a chord note at %u", mood, key, now[i]);
                        NEED(now[i] % 12u == music_bass(&m) % 12u || music_in_mood(&m, now[i]), "mood %u key %u: %u is not of the mood", mood, key, now[i]);
                        if (last[0])
                            moved[way] += now[i] > last[i] ? now[i] - last[i] : last[i] - now[i];
                    }
                    NEED(now[0] % 12u == music_bass(&m) % 12u || now[1] % 12u == music_bass(&m) % 12u || now[2] % 12u == music_bass(&m) % 12u, "a chord without its root");
                    if (!m.chord) {
                        NEED(!first || first == music_bass(&m), "mood %u: it does not come back to the first chord", mood);
                        first = music_bass(&m);
                    }
                    if (m.chord == 2u && bar < 60u)
                        thirds[bar / 8u % 2u] = music_bass(&m);
                    if (bar >= 64u) {
                        i = now[0] | now[1] << 8 | now[2] << 16;
                        NEED(!held[m.chord] || held[m.chord] == i, "mood %u: the chords changed under a caught loop", mood);
                        held[m.chord] = i;
                    }
                    memcpy(last, now, sizeof last);
                }
                NEED((thirds[0] != thirds[1]) == (way == 1u), "mood %u: the third chord is %u and %u", mood, thirds[0], thirds[1]);
            }
    NEED(moved[1] * 4u < moved[0] * 3u, "the chords move %u, and it was %u", moved[1], moved[0]);
    printf("  chords: each voice moves %u.%02u semitones a change, it was %u.%02u\n", moved[1] / (60u * 47u * 3u), moved[1] * 100u / (60u * 47u * 3u) % 100u,
           moved[0] / (60u * 47u * 3u), moved[0] * 100u / (60u * 47u * 3u) % 100u);
}

/* WAY_NIGHT: 48 bars, round and round, each from the first chord; one note of the tune in the last bar, and it is home; then the tune as it
 * was, if Zed is up. Caught on the way out, it stays; let go, the night goes on */
static void nights(void)
{
    static music_t m;
    static const uint8_t FROM[MUS_SECTIONS + 1u] = {0, 4, 12, 20, 24, 32, 40, 48};
    uint32_t seed, t, i, same[2] = {0, 0}, dawns[2] = {0, 0};
    for (seed = 1; seed <= 100; seed++) {
        uint32_t abed = seed & 1u, last = 0;
        ways = WAYS_NOW;
        set(&m, seed, seed % NMOODS, seed % NFEELS, 60);
        m.song = 1;
        m.bed = abed ? 1u << WHO_ZED : 0u;
        music_top(&m);
        for (t = 0; t < 4u * 48u * 16u * MUS_TICKS; t++) {
            uint32_t bar = t / (16u * MUS_TICKS), in = bar % 48u, part = 0;
            m.nev = 0;
            music_tick(&m);
            while (in >= FROM[part + 1u])
                part++;
            NEED(m.section == part, "night %u, bar %u: part %u, not %u", seed, bar, m.section, part);
            for (i = 0; i < m.nev && in == 47u; i++)
                if (m.ev[i].kind == EV_NOTE) {
                    last++;
                    NEED(t / MUS_TICKS % 16u == 0u, "night %u: he goes on playing after the end", seed);
                }
            if (in == 0u && t % (16u * MUS_TICKS) == 0u) {
                NEED(!m.chord, "night %u: it starts on chord %u", seed, m.chord);
                NEED(!bar || last, "night %u: it ends without a note", seed);
                last = 0;
                dawns[abed]++;
                same[abed] += !memcmp(m.hook, m.home, sizeof m.hook);
            }
        }
        for (t = 0; t < 47u * 16u * MUS_TICKS + 3u * MUS_TICKS; t++) {
            m.nev = 0;
            music_tick(&m);
        }
        music_catch(&m, 1);
        for (t = 0; t < 64u * 16u * MUS_TICKS; t++) {
            m.nev = 0;
            music_tick(&m);
        }
        NEED(m.section == MUS_SECTIONS - 1u && m.held, "night %u: caught, it went on", seed);
        NEED(music_awake(&m, WHO_PANCAKE), "night %u: caught at the end, there is no tune in it", seed);
        music_catch(&m, 0);
        for (t = 0; t < 10u * 16u * MUS_TICKS; t++) {
            m.nev = 0;
            music_tick(&m);
        }
        NEED(m.section == 0u, "night %u: let go, it does not end", seed);
    }
    NEED(same[0] == dawns[0] && same[1] < dawns[1], "Zed up: %u of %u mornings as it was. In bed: %u of %u", same[0], dawns[0], same[1], dawns[1]);
    printf("  a night is 48 bars and ends on home. With Zed up the tune is as it was in %u of %u mornings, with her in bed in %u of %u\n", same[0], dawns[0], same[1], dawns[1]);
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
    for (seed = 1; seed <= 400; seed++) {        /* as it was, and as it is now */
        ways = seed & 1u ? 0 : WAYS_NOW;
        song((seed + 1u) / 2u);
    }
    ways = 0;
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
    answers();
    before();
    ways = WAYS_NOW;
    before();
    theme();
    leads();
    breath();
    chords();
    nights();
    ways = 0;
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

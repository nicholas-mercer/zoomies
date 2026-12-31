/* SPDX-License-Identifier: GPL-3.0-only */
/* The music's rules (app/music/music.h), over many seeds in every world: in the mood and in range, a lock that is a lock, change that is as big as its knob,
 * parts that go round by themselves, what is kept comes back as it was heard, a tune shown twice is learnt and one shown once isn't, and rough hands. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/save/creation.h"

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 40) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
#define WORLDS 9u

typedef struct { uint32_t t; uint8_t kind, note, vel; uint16_t len; } ev_t;
#define MOST_EV 60000u
static ev_t tape[2][MOST_EV];
static uint32_t ntape[2];

static void start(music_t *m, uint32_t seed, uint32_t world, uint32_t zoom)
{
    music_init(m, seed);
    m->feel = (uint8_t)world;
    m->mood = (uint8_t)(seed % NMOODS);
    m->root = (uint8_t)(43u + seed / 5u % 12u);
    m->zoom = (uint8_t)zoom;
    music_seed(m, seed);
    m->stir = (uint8_t)zoom;
}

static void run(music_t *m, uint32_t ticks, int to)      /* to: which tape, or -1 */
{
    uint32_t i;
    while (ticks--) {
        m->nev = 0;
        music_tick(m);
        for (i = 0; to >= 0 && i < m->nev; i++)
            if (ntape[to] < MOST_EV)
                tape[to][ntape[to]++] = (ev_t){m->now - 1u, m->ev[i].kind, m->ev[i].note, m->ev[i].vel, m->ev_len[i]};
    }
}
static void to_bar(music_t *m, uint32_t n)       /* until n more bars have been thought about, and not the next */
{
    uint32_t to = (m->step / 16u + n) * 16u;
    while (m->step < to)
        run(m, 1, -1);
}

static void in_the_mood(void)            /* what everybody plays, everywhere, however busy: theirs, in range, on time, and never nothing */
{
    uint32_t w, s, i, z;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 40u; s++) {
            static music_t m;
            uint32_t by[NWHO] = {0}, most = 0;
            z = s * 37u % 101u;
            start(&m, s, w, z);
            m.swing = (uint8_t)(s * 13u % 101u);
            m.chaos[CH_LEAP] = m.chaos[CH_TRIP] = (uint8_t)(s % 3u * 50u);
            music_tangle(&m, NPATS, s * 29u % 101u);
            NEED(music_good(&m.ph), "world %u seed %u: a fresh tune is not a good one", w, s);
            for (i = 0; i < 64u * 384u; i++) {
                uint32_t k;
                m.nev = 0;
                music_tick(&m);
                NEED(m.nev < MUS_EVENTS, "world %u seed %u: too much at once", w, s);
                most = m.nev > most ? m.nev : most;
                for (k = 0; k < m.nev; k++) {
                    const mevent_t *e = &m.ev[k];
                    int32_t semi = (int32_t)e->note - m.root;
                    if (e->kind == EV_NOTE || e->kind == EV_SPARK) {
                        NEED(music_in_mood(&m, e->note), "world %u seed %u: %u is not in the mood", w, s, e->note);
                        NEED(e->note >= 28u && e->note <= 103u && e->vel >= 20u && m.ev_len[k] >= 8u, "world %u seed %u: note %u vel %u len %u", w, s, e->note, e->vel, m.ev_len[k]);
                        by[e->kind == EV_NOTE ? WHO_PANCAKE : WHO_ZED]++;
                    } else if (e->kind == EV_BASS) {
                        NEED(music_in_scale(m.mood, semi), "world %u seed %u: G's %u is not in the scale", w, s, e->note);
                        NEED(e->note >= 19u && e->note <= (m.led ? 90u : 62u), "world %u seed %u: G's %u", w, s, e->note);
                        by[WHO_G]++;
                    } else if (e->kind == EV_CHORD) {
                        NEED(music_in_scale(m.mood, semi), "world %u seed %u: the chord's %u is not in the scale", w, s, e->note);
                        NEED(e->note >= 36u && e->note <= 80u, "world %u seed %u: the chord's %u", w, s, e->note);
                        by[WHO_PICKLES]++;
                    }
                }
                if (!m.charge) {         /* where a step sounds: its place, the swing, and at most a groove's bit either side (and an even half or third after) */
                    for (k = 0; k < m.nev; k++)
                        if (m.ev[k].kind == EV_CHORD) {
                            uint32_t in = (m.now - 1u) % 48u;
                            NEED(in <= 4u || in >= 44u || (in >= 20u && in <= 24u + 9u + 4u), "world %u seed %u: a chord %u ticks in", w, s, in);
                        }
                }
            }
            for (i = 0; i < NWHO; i++)
                NEED(by[i] > 8u, "world %u seed %u: %u hardly played (%u notes in 64 bars, ZOOMIES %u)", w, s, i, by[i], z);
        }
}

static void locks(void)                  /* TANGLE at nothing, or caught: not a step, a chord or an idea changes, for as long as you like, whoever is up */
{
    uint32_t w, s, k;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 12u; s++) {
            static music_t m;
            phrase_t was;
            start(&m, s, w, 70);
            music_tangle(&m, NPATS, 90);
            to_bar(&m, 20);
            if (s & 1u)
                music_catch(&m, 1);
            else
                music_tangle(&m, NPATS, 0);
            music_take(&m, &was);
            to_bar(&m, 400);
            NEED(!memcmp(was.cur, m.cur, sizeof was.cur) && !memcmp(was.way, m.way, sizeof was.way) && !memcmp(was.gen, m.gen, sizeof was.gen) && !memcmp(was.len, m.len, sizeof was.len)
                 && !memcmp(was.home, m.home, sizeof was.home), "world %u seed %u: locked, and it changed", w, s);
            /* one of them only: that one changes, and nobody else */
            music_catch(&m, 0);
            for (k = 0; k < NPATS; k++) {
                static const uint8_t FROM[NPATS + 1] = {0, 32, 48, 64, 80};
                uint32_t i, moved = 0, others = 0;
                music_tangle(&m, NPATS, 0);
                music_tangle(&m, k, 100);
                music_take(&m, &was);
                to_bar(&m, 60);
                for (i = 0; i < PAT_CELLS; i++)
                    *(i >= FROM[k] && i < FROM[k + 1u] ? &moved : &others) += was.cur[i] != m.cur[i];
                NEED(moved && !others, "world %u seed %u: TANGLE for %u alone moved %u of its steps and %u of the others'", w, s, k, moved, others);
                NEED(k == PAT_CHORD || !memcmp(was.way, m.way, sizeof was.way), "world %u seed %u: and the chords with it", w, s);
            }
        }
}

static void as_big_as_its_knob(void)     /* small is small: nobody loses the rhythm or what holds it up below half; and more is more. And Zed brings it home */
{
    static const uint32_t AT[5] = {0, 15, 40, 60, 100};
    uint32_t w, s, a, i, b, far[5] = {0}, bars = 48, out = 0, home = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 12u; s++)
            for (a = 0; a < 5u; a++) {
                static music_t m;
                start(&m, s, w, 70);
                m.song = 0;
                music_tangle(&m, NPATS, AT[a]);
                for (b = 0; b < bars; b++) {
                    to_bar(&m, 1);
                    for (i = 0; i < 64u; i++) {
                        far[a] += m.cur[i] != m.home[i];
                        if (AT[a] <= 50u)
                            NEED(cell_on(m.cur[i]) == cell_on(m.home[i]), "world %u seed %u: at %u the rhythm changed", w, s, AT[a]);
                        if (AT[a] <= 60u && cell_acc(m.home[i]) == 3u)
                            NEED(m.cur[i] == m.home[i], "world %u seed %u: at %u what holds it up moved", w, s, AT[a]);
                    }
                }
                if (AT[a] == 60u) {      /* and turned down from there it comes back, by itself */
                    out += music_strays(&m.ph);
                    music_tangle(&m, NPATS, 10);
                    to_bar(&m, 48);
                    home += music_strays(&m.ph);
                }
            }
    printf("  steps astray, of 64: TANGLE 0 %.1f, 15 %.1f, 40 %.1f, 60 %.1f, 100 %.1f\n", far[0] / (108.0 * bars), far[1] / (108.0 * bars), far[2] / (108.0 * bars), far[3] / (108.0 * bars),
           far[4] / (108.0 * bars));
    NEED(!far[0] && far[1] && far[2] > 3u * far[1] && far[3] > far[2] && far[4] > 2u * far[3], "TANGLE is not one knob");
    printf("  from TANGLE 60 back to 10, 48 bars: %u steps astray, then %u\n", out, home);
    NEED(home * 5u < out, "and it didn't come home");
}

static uint32_t only(uint32_t from, uint32_t kind, ev_t *to, uint32_t most)      /* one part of a tape */
{
    uint32_t i, n = 0;
    for (i = 0; i < ntape[from] && n < most; i++)
        if (tape[from][i].kind == kind)
            to[n++] = tape[from][i];
    return n;
}

static void apart(void)                  /* another length for one: that one alone is another. And each comes round when it says */
{
    static ev_t a[MOST_EV / 4], b[MOST_EV / 4];
    static const uint8_t KIND[3] = {EV_NOTE, EV_SPARK, EV_BASS};
    uint32_t s, w, k, j, moved = 0, tried = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 10u; s++)
            for (k = PAT_SPARK; k <= PAT_BASS; k++) {
                static music_t m;
                uint32_t v;
                for (v = 0; v < 2u; v++) {
                    ntape[v] = 0;
                    start(&m, s, w, 60);
                    m.song = 0;
                    m.out = 0;
                    music_tangle(&m, NPATS, 0);
                    if (v)
                        music_leash(&m, k, m.len[k] == 11u ? 13u : 11u);
                    run(&m, 48 * 384, (int)v);
                }
                for (j = 0; j < 3u; j++) {
                    uint32_t na = only(0, KIND[j], a, MOST_EV / 4), nb = only(1, KIND[j], b, MOST_EV / 4), same = na == nb && !memcmp(a, b, na * sizeof *a);
                    if (music_does(&m.ph, j) == k)
                        moved += !same, tried++;
                    else
                        NEED(same, "world %u seed %u: another length for %u, and %u plays otherwise", w, s, k, j);
                }
            }
    NEED(moved * 10u > tried * 9u, "a length changed and nothing did (%u of %u)", moved, tried);
    for (s = 1; s <= 60u; s++) {         /* round: the tune's rhythm repeats after its own length, whatever that is, and never a hidden bar line */
        static music_t m;
        static uint8_t hit[1600];
        uint32_t i, len = 1u + s % 32u;
        start(&m, s, s % 8u, 100);
        m.song = 0;
        music_tangle(&m, NPATS, 0);
        music_leash(&m, PAT_TUNE, len);
        memset(hit, 0, sizeof hit);
        while (m.step < 1600u) {
            uint32_t at = m.step;
            uint32_t p = m.at[PAT_TUNE];
            run(&m, 1, -1);
            if (m.step != at)
                hit[at] = (uint8_t)(1u + p);
        }
        for (i = len; i < 1600u; i++)
            NEED(hit[i] == hit[i - len], "a leash of %u: step %u is not step %u again", len, i, i - len);
    }
}

static void lengths_whenever(void)       /* turned while it plays: never out of bounds, never late, and what is kept is where it was */
{
    static music_t m;
    uint32_t r = 7, i;
    start(&m, 3, 0, 60);
    for (i = 0; i < 40000u; i++) {
        r = r * 1664525u + 1013904223u;
        if (r >> 28 == 0u) {
            uint32_t p = r >> 20 & 3u, n = (r >> 8) % 40u, k;
            music_leash(&m, p, n);
            NEED(music_good(&m.ph), "a leash of %u for %u: not good any more", n, p);
            for (k = 0; k < 3u; k++)
                NEED(m.at[k] < m.len[k], "a head outside its pattern");
            if (m.step % 16u && !m.fresh)
                for (k = 0; k < 3u; k++)
                    NEED((m.pos[k] + m.step % 16u) % m.len[k] == m.at[k], "%u is not where it was kept: %u + %u is not %u of %u", k, m.pos[k], m.step % 16u, m.at[k], m.len[k]);
        }
        run(&m, 1, -1);
    }
}

static void comes_back(void)             /* kept at the end of a bar and opened elsewhere: that bar as it was heard, and then on as it would have gone */
{
    uint32_t w, s, same = 0, all = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 24u; s++) {
            static music_t m, n;
            static ev_t a[4000], b[4000];
            static const uint8_t KIND[3] = {EV_NOTE, EV_SPARK, EV_BASS};
            phrase_t kept;
            uint32_t k, i, bars = 5u + s * 7u % 60u, at;
            start(&m, s, w, 55);
            music_tangle(&m, NPATS, s * 9u % 101u);
            m.chaos[CH_LEAP] = m.chaos[CH_TRIP] = 40;
            m.swing = 30;
            to_bar(&m, bars);
            if (m.charge)
                continue;
            music_take(&m, &kept);       /* the bar that has just been thought about: its last step may be ringing still */
            n = m;
            music_init(&n, 999);
            n.feel = m.feel;
            n.mood = m.mood;
            n.root = m.root;
            n.zoom = m.zoom;
            n.swing = m.swing;
            memcpy(n.chaos, m.chaos, sizeof m.chaos);
            n.cheer_next = m.cheer_next;
            music_put(&n, &kept);
            ntape[0] = ntape[1] = 0;
            at = m.step * MUS_TICKS;
            run(&m, 24u * 384u, 0);
            run(&n, 25u * 384u, 1);
            for (k = 0; k < 3u; k++) {
                uint32_t na = only(0, KIND[k], a, 4000), nb = only(1, KIND[k], b, 4000), j = 0, off = 0;
                while (j < nb && b[j].t < 384u + 24u)
                    j++;
                for (i = 0; i < na && a[i].t < at + 24u; i++)
                    ;
                for (; i < na && j < nb; i++, j++)
                    off += a[i].t - at + 384u != b[j].t || a[i].note != b[j].note || a[i].vel != b[j].vel || a[i].len != b[j].len;
                all++;
                same += !off;
                NEED(!off, "world %u seed %u: kept after %u bars, %u goes on otherwise (%u notes)", w, s, bars, k, off);
            }
        }
    printf("  kept and opened elsewhere: %u of %u parts go on note for note, 24 bars\n", same, all);
}

static void a_time_round(void)           /* the last MUS_ROUND bars, caught afterwards: their last bar is as it was heard */
{
    uint32_t w, s, tried = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 16u; s++) {
            static music_t m, n;
            static passes_t log;
            static ev_t a[400], b[400];
            uint32_t k, i, seen;
            start(&m, s, w, 60);
            memset(&log, 0, sizeof log);
            m.log = &log;
            music_tangle(&m, NPATS, 100);
            to_bar(&m, 11);
            seen = log.done;
            for (i = 0; i < 40u && !(m.step % (16u * MUS_ROUND) == 0u && log.pass[log.at].whole); i++)
                to_bar(&m, 1);
            ntape[0] = 0;
            /* this is the end of a round, and the next bar line writes it down */
            {
                static music_t back;
                pass_t *p;
                uint32_t at = log.at, bar;
                back = m;
                for (bar = 0; bar < 1u; bar++)
                    run(&m, 24, -1);
                if (log.done == seen || !log.pass[at].whole)
                    continue;
                p = &log.pass[at];
                NEED(music_good(&p->ph), "world %u seed %u: a time round that is no good", w, s);
                music_init(&n, 5);
                n.feel = back.feel; n.mood = back.mood; n.root = back.root; n.zoom = back.zoom;
                n.cheer_next = back.cheer;
                music_put(&n, &p->ph);
                music_catch(&n, 1);
                NEED(!memcmp(n.cur, back.cur, sizeof n.cur), "world %u seed %u: a time round, and its steps are others", w, s);
                to_bar(&n, MUS_ROUND);
                for (k = 0; k < 3u; k++)
                    NEED(n.at[k] == back.at[k], "world %u seed %u: a time round, and %u ends at %u, not %u", w, s, k, n.at[k], back.at[k]);
                NEED(n.chord == back.chord, "world %u seed %u: a time round, on another chord", w, s);
                tried++;
                (void)a, (void)b;
            }
        }
    NEED(tried > 80u, "too few times round to say (%u)", tried);
}

static void throw_it(music_t *m, const uint8_t *key, const uint8_t *step, uint32_t n)
{
    uint32_t from = (m->step + 15u) / 16u * 16u, i;
    for (i = 0; i < n; i++) {
        while (m->now < (from + step[i]) * MUS_TICKS)
            run(m, 1, -1);
        music_drop(m, key[i], 100);
    }
    while (m->now < (from + step[n - 1u] + 12u) * MUS_TICKS)
        run(m, 1, -1);
}

/* One ball, at every moment of a step: when does it come round again? Two bars on, and four times in all, whether that step had been thought of already as the key went
 * down (MUS_AHEAD) or not. What may keep it quiet: the tune plays that key there itself (in
 * LASER POINTER often an octave off), or Mr. Pickles is on his way. Those are counted, not wished away */
static int there(music_t *m, uint32_t step, uint32_t note)       /* on to the end of that step, which some lean ahead of. Did this note sound? 1, and 2 for the same in another octave only */
{
    uint32_t i;
    int is = 0, near = 0;
    while (m->now < step * MUS_TICKS + MUS_TICKS - MUS_AHEAD - 1u) {
        m->nev = 0;
        music_tick(m);
        for (i = 0; i < m->nev; i++)
            if (m->ev[i].kind == EV_NOTE) {
                is |= m->ev[i].note == note;
                near |= m->ev[i].note % 12u == note % 12u;
            }
    }
    m->nev = 0;
    return is ? 1 : near ? 2 : 0;
}
static void comes_round(void)
{
    uint32_t w, s, at, way, r, balls = 0, heard[7] = {0}, same = 0, octave = 0, coming = 0, his_only = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 6u; s++)
            for (at = 0; at < MUS_TICKS; at++)
                for (way = 0; way < 4u; way++) {         /* his key or a visitor's; Pancake up or in bed */
                    static music_t m, bare, calm, bare_calm;
                    uint32_t key = (s * 5u + at) % 16u, step, note, k;
                    start(&m, s, w, 50);
                    m.swing = (uint8_t)(s * 17u % 101u);
                    m.bed = way & 2u ? 1u << WHO_PANCAKE : 0;
                    to_bar(&m, 3u + s * 7u % 40u);
                    while (m.now % MUS_TICKS != at || m.step % 16u != s * 3u % 16u)
                        run(&m, 1, -1);
                    step = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
                    k = step % MUS_STEPS;
                    note = music_note(&m, (int32_t)key);
                    m.nev = 0;
                    (way & 1u ? music_visit : music_drop)(&m, key, 100);
                    NEED(m.nev == 1u && m.ev[0].kind == EV_NOTE && m.ev[0].note == note, "world %u seed %u tick %u: a key, and it doesn't sound at once", w, s, at);
                    balls++;
                    while (m.step <= step)
                        run(&m, 1, -1);
                    NEED(m.keep[k] == MUS_KEEP, "world %u seed %u tick %u way %u: once its step has been, %u times to go and not %u", w, s, at, way, m.keep[k], MUS_KEEP);
                    for (r = 1; r <= 6u; r++) {
                        int is, tune, dog;
                        there(&m, step + MUS_STEPS * r - 1u, note);
                        bare = m;
                        bare.keep[k] = 0;
                        calm = m;                /* the same moment, and nobody is coming */
                        calm.song = 0;
                        calm.charge = CHARGE_NO;
                        bare_calm = calm;
                        bare_calm.keep[k] = 0;
                        is = there(&m, step + MUS_STEPS * r, note) == 1 && m.rang == k && (int32_t)(m.rang_t - (step + MUS_STEPS * r) * MUS_TICKS) >= 0;
                        tune = there(&bare, step + MUS_STEPS * r, note);
                        dog = m.charge == CHARGE_BUILD;
                        heard[r] += (uint32_t)is;
                        if (dog) {
                            int would = there(&calm, step + MUS_STEPS * r, note), has = there(&bare_calm, step + MUS_STEPS * r, note);
                            NEED(!is, "world %u seed %u tick %u way %u: round %u, he is coming, and it sounds", w, s, at, way, r);
                            NEED(r > MUS_KEEP || (would == 1 && calm.rang == k) || has, "world %u seed %u tick %u way %u: round %u is quiet, and not because he is coming", w, s, at, way, r);
                            his_only += r == 1u && !tune;
                        }
                        NEED(r <= MUS_KEEP ? is || tune || dog : !is, "world %u seed %u tick %u way %u: round %u, and it %s", w, s, at, way, r, is ? "still sounds" : "isn't there");
                        same += r == 1u && !is && tune == 1;
                        octave += r == 1u && !is && tune == 2;
                        coming += r == 1u && !is && !tune && dog;
                    }
                }
    printf("  %u balls at every moment of a step: heard %u, %u, %u and %u times, then %u. The first, else: %u the tune's own note, %u its own an octave off, %u had Mr. Pickles coming\n"
           "  those %u, once more without him: each is heard, or the tune has that key\n",
           balls, heard[1], heard[2], heard[3], heard[4], heard[5], same, octave, coming, his_only);
}

static void he_comes(void)               /* a drop: for the bar he takes to get here nobody else plays, and that goes for yours. It isn't put off, so one of its four is gone. A key still sounds */
{
    uint32_t w, s, r;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 20u; s++) {
            static music_t m, key;
            uint32_t step, k, i, from, n[7] = {0}, rest = 0;
            start(&m, s, w, 50);
            m.song = 0;
            m.out = 0;
            to_bar(&m, 4);
            from = m.step;
            while (m.now < (from + s % 12u) * MUS_TICKS + 5u)
                run(&m, 1, -1);
            step = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
            k = step % MUS_STEPS;
            music_drop(&m, 8, 100);
            for (i = 0; i < MUS_BOUNCES; i++)
                m.bounce[i].live = 0;
            while (m.step < from + 20u)
                run(&m, 1, -1);
            music_charge(&m);            /* in the next bar: he comes in the one after, where the first return is */
            for (r = 1; r <= 6u; r++) {
                uint32_t was = m.keep[k];
                while (m.step <= step + MUS_STEPS * r)
                    run(&m, 1, -1);
                n[r] = m.rang == k && (int32_t)(m.rang_t - (step + MUS_STEPS * r) * MUS_TICKS) >= 0;
                NEED(r != 1u || (m.charge == CHARGE_BUILD && !n[1] && was == MUS_KEEP && m.keep[k] == MUS_KEEP - 1u), "world %u seed %u: he comes, and yours is heard, or waits", w, s);
                rest += r > 1u && n[r];
                NEED(n[r] ? r <= MUS_KEEP : r == 1u || r > MUS_KEEP || (cell_on(m.cur[m.shown]) && !m.led), "world %u seed %u: a drop, and round %u", w, s, r);
                if (r > 1u)
                    continue;
                key = m;                 /* a key while he is coming. (On a copy: it would be thrown on this very step) */
                key.nev = 0;
                music_drop(&key, 5, 100);
                NEED(key.nev == 1u && key.ev[0].kind == EV_NOTE && key.ev[0].note == music_note(&key, 5), "world %u seed %u: he is coming, and a key is dumb", w, s);
            }
            NEED(rest <= 3u, "world %u seed %u: %u after a drop", w, s, rest);
        }
}

static void two_at_once(void)            /* of what is thrown, at most two on a step, whoever threw it, and what bounces goes first. It is a rule of the music's: nobody asked how busy the sound is */
{
    uint32_t s, k, n;
    for (s = 1; s <= 40u; s++)
        for (n = 0; n <= 4u; n++) {
            static music_t m;
            uint32_t i, yarn_ = 0, left;
            start(&m, s, s % WORLDS, 50);
            m.song = 0;
            m.out = 0;
            m.bed = 15;                  /* (nobody has a key of theirs) */
            to_bar(&m, 4);
            k = m.step % MUS_STEPS;
            m.drop[k] = 15;
            m.keep[k] = MUS_KEEP;
            for (i = 0; i < n; i++)
                m.bounce[i] = (bounce_t){.live = 1, .deg = (uint8_t)(2u * i), .vel = 90, .from = m.step - 4u, .to = m.step};
            for (i = m.step; m.step == i; )
                run(&m, 1, -1);
            for (i = 0; i < MUS_WAITS; i++)
                yarn_ += m.wait[i].live && m.wait[i].kind == EV_NOTE;
            yarn_ += m.nev && m.ev[0].kind == EV_NOTE ? m.nev : 0;
            left = m.keep[k];
            NEED(yarn_ == (n >= 2u ? 2u : n + 1u) && left == MUS_KEEP - 1u, "seed %u: %u bounce and one returns, %u sound, and %u to go", s, n, yarn_, left);
            NEED((m.rang == k) == (n < 2u) || k == 0u, "seed %u: %u bounce, and the return is %s", s, n, m.rang == k ? "there" : "not");
        }
}

static void whose_again(void)            /* HOME, and HOME again: every ring is whose it was, and as many times to go. They aren't new, he doesn't remember hearing them, and no bounce comes back */
{
    uint32_t s, both = 0;
    for (s = 1; s <= 60u; s++) {
        static music_t m;
        uint32_t i, his, reply, said, mine_, before;
        uint8_t drop[MUS_STEPS], keep[MUS_STEPS];
        start(&m, s, s % WORLDS, 50);
        m.held = 1;
        m.out = 0;
        to_bar(&m, 4);
        music_drop(&m, 3, 100);
        run(&m, MUS_TICKS * 3u, -1);
        music_drop(&m, 7, 100);
        for (i = 0; i < 40u && !music_aloft(&m, 1); i++)
            run(&m, MUS_TICKS, -1);
        run(&m, s % MUS_TICKS, -1);
        music_drop(&m, 11, 100);
        while (m.step <= (m.now + MUS_TICKS / 2u) / MUS_TICKS)
            run(&m, 1, -1);
        mine_ = music_aloft(&m, 0), before = music_aloft(&m, 1), his = m.his, reply = m.reply, said = m.just;
        memcpy(drop, m.drop, sizeof drop);
        memcpy(keep, m.keep, sizeof keep);
        music_clear_air(&m);
        NEED(!music_aloft(&m, 0) && !music_aloft(&m, 1) && !m.just && !m.nheard, "seed %u: HOME, and something still hangs", s);
        music_air_back(&m);
        NEED(music_aloft(&m, 0) == mine_ && music_aloft(&m, 1) == before && m.his == his && m.reply == reply && !memcmp(keep, m.keep, sizeof keep), "seed %u: HOME twice, and they aren't whose they were", s);
        for (i = 0; i < MUS_STEPS; i++) {
            NEED(!keep[i] || drop[i] == m.drop[i], "seed %u: HOME twice, and step %u is another key", s, i);
            NEED(!music_you(&m, i), "seed %u: put back, and it says \"you\" as if just thrown", s);
        }
        NEED(said && !m.just && !m.nheard && !m.nbefore, "seed %u: put back, and taken for new", s);
        both += mine_ && before;
    }
    NEED(both > 50u, "yours and his, together, only %u times", both);
}

static void throws_again(void)           /* into the step it hangs on, late or early: once more from the beginning, and as one. And several, out and in again with HOME */
{
    static const uint8_t KEY[4] = {2, 9, 5, 12}, STEP[4] = {0, 3, 6, 11};
    uint32_t s, at, i;
    for (s = 1; s <= 20u; s++)
        for (at = 0; at < MUS_TICKS; at++) {
            static music_t m;
            uint32_t step, from, on = 0;
            start(&m, s, s % WORLDS, 50);
            to_bar(&m, 4);
            while (m.now % MUS_TICKS != at)
                run(&m, 1, -1);
            step = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
            music_drop(&m, 4, 100);
            run(&m, MUS_STEPS * MUS_TICKS * (s % 3u + 1u) + s % 5u, -1);
            music_drop(&m, 11, 100);
            i = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
            while (m.step <= i)
                run(&m, 1, -1);
            NEED(m.keep[i % MUS_STEPS] == MUS_KEEP && m.drop[i % MUS_STEPS] == 11u, "seed %u tick %u: thrown again, and %u to go", s, at, m.keep[i % MUS_STEPS]);
            NEED(music_aloft(&m, 0) == 1u + (i % MUS_STEPS != step % MUS_STEPS), "seed %u tick %u: thrown again, and %u rings", s, at, music_aloft(&m, 0));
            /* four, wherever in a step each lands; HOME, held, and HOME again: the same four, and each is back when it would have been */
            start(&m, s, s % WORLDS, 50);
            m.song = 0;
            m.out = 0;
            to_bar(&m, 4);
            from = m.step;
            for (i = 0; i < 4u; i++) {
                while (m.now < (from + STEP[i]) * MUS_TICKS - MUS_TICKS / 2u + (at + i * 7u) % MUS_TICKS)
                    run(&m, 1, -1);
                music_drop(&m, KEY[i], 100);
            }
            run(&m, MUS_TICKS, -1);
            music_clear_air(&m);
            run(&m, MUS_TICKS * 3u, -1);
            NEED(!music_aloft(&m, 0), "seed %u tick %u: HOME, and %u still hang", s, at, music_aloft(&m, 0));
            music_air_back(&m);
            for (i = 0; i < 4u; i++)
                on += m.keep[(from + STEP[i]) % MUS_STEPS] == MUS_KEEP && m.drop[(from + STEP[i]) % MUS_STEPS] == KEY[i];
            NEED(on == 4u, "seed %u tick %u: HOME twice, and %u of 4 are as they were", s, at, on);
            while (m.step <= from + STEP[3] + MUS_STEPS)
                run(&m, 1, -1);
            for (on = i = 0; i < 4u; i++)
                on += m.keep[(from + STEP[i]) % MUS_STEPS] == MUS_KEEP - 1u;
            NEED(on == 4u, "seed %u tick %u: put back, and %u of 4 came round", s, at, on);
        }
}

static void long_evenings(void)          /* the same where the ticks have gone past what an int holds: 125 days in, at 124 */
{
    uint32_t at;
    for (at = 0; at < MUS_TICKS * 40u; at++) {
        static music_t m;
        uint32_t step;
        start(&m, 7, 0, 50);
        to_bar(&m, 4);
        m.step += 89478464u - 64u;       /* x 24 is 0x80000000 and a little less */
        m.now += (89478464u - 64u) * MUS_TICKS;
        run(&m, at, -1);
        step = (m.now + MUS_TICKS / 2u) / MUS_TICKS;
        music_drop(&m, 6, 100);
        while (m.step <= step)
            run(&m, 1, -1);
        NEED(m.keep[step % MUS_STEPS] == MUS_KEEP, "%u ticks in: %u to go", m.now, m.keep[step % MUS_STEPS]);
    }
}

static void learns(void)                 /* shown once he answers and forgets; shown twice it is the tune, one wrong note or not. And that one stays */
{
    static const uint8_t KEY[4] = {3, 7, 5, 10}, WRONG[4] = {3, 7, 6, 10}, OTHER[4] = {9, 2, 12, 0}, STEP[4] = {0, 3, 6, 10};
    uint32_t w, s, how;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 10u; s++)
            for (how = 0; how < 5u; how++) {         /* the same twice; one wrong; another; once; with Pancake in bed */
                static music_t m;
                uint32_t i, there = 0, want = how == 0u || how == 1u || how == 4u;
                start(&m, s, w, 50);
                to_bar(&m, 3);
                m.out = 0;
                m.bed = how == 4u;
                throw_it(&m, KEY, STEP, 4);
                NEED(!m.mine, "world %u seed %u: once is enough, and shouldn't be", w, s);
                NEED(how == 4u ? !m.reply : m.reply != 0u || !music_awake(&m, WHO_PANCAKE), "world %u seed %u: %s", w, s, how == 4u ? "asleep, and he answers" : "he doesn't answer");
                if (how != 3u)
                    throw_it(&m, how == 1u ? WRONG : how == 2u ? OTHER : KEY, STEP, 4);
                NEED(m.mine == want, "world %u seed %u, way %u: %s", w, s, how, want ? "twice, and it isn't learnt" : "learnt, and it shouldn't be");
                NEED(music_good(&m.ph), "world %u seed %u: learnt, and no good", w, s);
                if (!want)
                    continue;
                for (i = 0; i < 4u; i++)
                    there += cell_on(m.home[STEP[i]]) && cell_val(m.home[STEP[i]]) == (how == 1u ? WRONG : KEY)[i];
                NEED(there == 4u, "world %u seed %u: learnt, and %u of 4 are where they were thrown", w, s, there);
                music_tangle(&m, NPATS, 60);
                to_bar(&m, 300);
                for (i = there = 0; i < 4u; i++)
                    there += cell_on(m.home[STEP[i]]) && cell_val(m.home[STEP[i]]) == (how == 1u ? WRONG : KEY)[i];
                NEED(there == 4u && m.mine && m.chapter > 2u, "world %u seed %u: %u nights, and yours is gone", w, s, m.chapter);
            }
}

static void caught_and_yarn(void)        /* in what you caught a white key goes in for good. A visitor's note, and a nap, change nothing */
{
    static music_t m;
    phrase_t was;
    uint32_t n;
    start(&m, 4, 0, 50);
    to_bar(&m, 4);
    music_catch(&m, 1);
    music_take(&m, &was);
    m.nev = 0;
    music_visit(&m, 3, 100);
    n = m.nev;
    NEED(n == 1u && !memcmp(&was, &m.ph, sizeof was) && !m.keep[m.step % 32u], "a visitor changed what was caught");
    music_drop(&m, 3, 100);
    NEED(memcmp(was.cur, m.cur, sizeof was.cur) && !memcmp(m.cur, m.home, sizeof m.cur), "a key in what is caught did nothing");
    music_catch(&m, 0);
    m.playing = 0;
    music_take(&m, &was);
    music_drop(&m, 5, 100);
    NEED(!memcmp(&was, &m.ph, sizeof was) && !m.nheard, "napping, and it was listening");
}

static void yours_out(void)              /* what you put into a caught tune comes out a handful at a time, and what was there is back to the bit; and in again. Yarn in the air, too */
{
    uint32_t s, i, r;
    for (s = 1; s <= 40u; s++) {
        static music_t m;
        phrase_t was, with;
        uint32_t many, hands = 0, total;
        start(&m, s, s % WORLDS, 50);
        to_bar(&m, 4);
        music_catch(&m, 1);
        run(&m, s * 7u, -1);
        music_take(&m, &was);
        for (r = s, i = 0; i < 4u; i++) {
            for (many = 1u + (s + i) % 5u; many--; run(&m, 30, -1)) {
                r = r * 1664525u + 1013904223u;
                music_drop(&m, r >> 28, 100);
            }
            run(&m, 24u * 18u, -1);
        }
        total = m.puts.in;
        music_take(&m, &with);
        for (; m.puts.in; hands++) {
            many = music_handful(&m), i = m.puts.in;
            music_take_out(&m);
            NEED(many && m.puts.in == i - many, "yours, seed %u: a handful of %u, and %u of %u left", s, many, m.puts.in, i);
        }
        NEED(hands == 4u && m.puts.out == total, "yours, seed %u: %u handfuls of 4, %u of %u out", s, hands, m.puts.out, total);
        NEED(!memcmp(was.cur, m.cur, sizeof was.cur) && !memcmp(was.home, m.home, sizeof was.home), "yours, seed %u: out, and it isn't as it was caught", s);
        music_put_back(&m);
        NEED(!memcmp(with.cur, m.cur, sizeof with.cur) && !memcmp(with.home, m.home, sizeof with.home) && m.puts.in == total, "yours, seed %u: in again, and not as it was", s);
        /* the air: as if never thrown, whoever else is waiting to play */
        start(&m, s, s % WORLDS, 60);
        to_bar(&m, 3);
        music_drop(&m, s % 16u, 100);
        run(&m, 24u * 3u + s, -1);
        i = music_aloft(&m, 0);
        music_clear_air(&m);
        NEED(i == 1u && !music_aloft(&m, 0) && !music_aloft(&m, 1) && !m.nheard, "yours, seed %u: still in the air", s);
        run(&m, 24u * 40u, -1);
        NEED(!m.reply, "yours, seed %u: he answered what was taken back", s);
        music_drop(&m, 4, 100);
        run(&m, 24u * 5u, -1);
        music_clear_air(&m);
        music_air_back(&m);
        NEED(music_aloft(&m, 0) == 1u, "yours, seed %u: it didn't come back", s);
        run(&m, 24u * 32u * 24u, -1);
        NEED(!music_aloft(&m, 0), "yours, seed %u: back, and it never fades", s);
        /* his answer, still going round as it is caught: his, for as long as it hangs. And two into one step are one ring */
        start(&m, s, s % WORLDS, 60);
        m.held = 1;
        m.out = 0;
        to_bar(&m, 3);
        music_drop(&m, 3, 100);
        run(&m, 24u * 1u, -1);
        music_drop(&m, 6, 100);
        for (i = 0; i < 40u && !music_aloft(&m, 1); i++)
            run(&m, 24u, -1);
        i = music_aloft(&m, 0);
        many = music_aloft(&m, 1);
        music_catch(&m, 1);
        NEED(many && music_aloft(&m, 0) == i && music_aloft(&m, 1) == many, "yours, seed %u: caught, and %u of his are yours", s, many - music_aloft(&m, 1));
        music_drop(&m, 2, 100);
        music_drop(&m, 9, 100);
        NEED(m.puts.in == 2u && music_rings(&m, 2) == 1u, "yours, seed %u: two in one step, and %u rings", s, music_rings(&m, 2));
    }
}

static void keys_and_notes(void)         /* a note from outside lands on the nearest key, whatever the mood and the key */
{
    static music_t m;
    uint32_t mood, root, note, k;
    for (mood = 0; mood < NMOODS; mood++)
        for (root = 43; root < 55u; root++) {
            start(&m, 1, 0, 50);
            m.mood = (uint8_t)mood;
            m.root = (uint8_t)root;
            for (k = 0; k < 16u; k++)
                NEED(music_key(&m, music_note(&m, (int32_t)k)) == k, "key %u's own note is not key %u", k, k);
            for (note = 0; note < 128u; note++) {
                int32_t far;
                k = music_key(&m, note);
                NEED(k < 16u, "note %u: no key", note);
                far = ((int32_t)music_note(&m, (int32_t)k) - (int32_t)note + 1200) % 12;
                NEED(far <= 3 || far >= 9, "note %u lands %d semitones away", note, far);
            }
        }
}

static void different_ideas(void)        /* fresh tunes in one world: how many rhythms, lengths and ways of going together there are in 100 of them */
{
    uint32_t w, s, i;
    for (w = 0; w < WORLDS; w++) {
        static uint32_t rhythm[100], going[100];
        uint32_t nr = 0, ng = 0;
        for (s = 0; s < 100u; s++) {
            static music_t m;
            uint32_t r = 0, g;
            start(&m, 5000u + s, w, 60);
            for (i = 0; i < 16u; i++)
                r |= (uint32_t)(cell_on(m.home[i]) && cell_acc(m.home[i])) << i;
            r |= (uint32_t)m.len[0] << 16;
            g = m.len[0] | (uint32_t)m.len[1] << 6 | (uint32_t)m.len[2] << 12 | (uint32_t)m.len[3] << 18 | (uint32_t)m.g << 22 | (uint32_t)m.zed << 25 | (uint32_t)m.dog << 28;
            for (i = 0; i < nr && rhythm[i] != r; i++)
                ;
            if (i == nr)
                rhythm[nr++] = r;
            for (i = 0; i < ng && going[i] != g; i++)
                ;
            if (i == ng)
                going[ng++] = g;
        }
        printf("  world %u, 100 fresh tunes: %u rhythms, %u ways of going together\n", w, nr, ng);
        NEED(nr >= 55u && ng >= 60u, "world %u is one idea over and over", w);
    }
}

static void rough_hands(void)            /* anything, at any moment, for hours */
{
    uint32_t s, i, r;
    for (s = 1; s <= 24u; s++) {
        static music_t m;
        static passes_t log;
        creation_t c;
        memset(&c, 0, sizeof c);
        memset(&log, 0, sizeof log);
        start(&m, s, s % WORLDS, 50);
        m.log = &log;
        r = s;
        for (i = 0; i < 200000u; i++) {
            r = r * 1664525u + 1013904223u;
            if (r >> 26 == 0u) {
                uint32_t v = r >> 8 & 0xFFu;
                if ((r >> 16 & 15u) < 2u)
                    switch (v & 3u) {
                    case 0: music_take_out(&m); break;
                    case 1: music_put_back(&m); break;
                    case 2: music_clear_air(&m); break;
                    default: music_air_back(&m);
                    }
                NEED(m.puts.in + m.puts.out <= MUS_PUTS, "rough hands %u: %u and %u of yours", s, m.puts.in, m.puts.out);
                switch (r >> 20 & 15u) {
                case 0: music_drop(&m, v, v / 2u); break;
                case 1: music_visit(&m, v, v / 2u); break;
                case 2: music_catch(&m, v & 1u); break;
                case 3: music_song(&m, v & 1u); break;
                case 4: music_tangle(&m, v % 5u, v / 2u); break;
                case 5: music_leash(&m, v % 5u, v >> 3); break;
                case 6: music_charge(&m); break;
                case 7: music_call(&m, v); break;
                case 8: music_toy(&m, v & 15u); break;
                case 9: m.zoom = (uint8_t)(v % 101u); break;
                case 10: m.octave = (int8_t)((int32_t)(v % 5u) - 2); break;
                case 11: m.swing = (uint8_t)(v % 101u); m.chaos[v % NCHAOS] = (uint8_t)(v % 101u); break;
                case 12: music_take(&m, &c.ph); break;
                case 13: if (c.ph.pace) music_put(&m, &c.ph); break;
                case 14: m.feel = (uint8_t)(v % WORLDS); music_seed(&m, r); break;
                default: m.mood = (uint8_t)(v % NMOODS); m.root = (uint8_t)(43u + v % 12u); m.cheer_next = (uint8_t)v; break;
                }
            }
            m.nev = 0;
            music_tick(&m);
            NEED(m.nev < MUS_EVENTS, "rough hands %u: too much at once", s);
            if (i % 1000u == 0u)
                NEED(music_good(&m.ph), "rough hands %u: no good after %u ticks", s, i);
        }
        m.now = 0u - 5000u;              /* and the counter of ticks goes round */
        m.step = m.now / MUS_TICKS + 1u;
        run(&m, 20000, -1);
        NEED(music_good(&m.ph), "rough hands %u: no good after the counter went round", s);
    }
}

static void nobody_there(void)           /* all four in bed: nothing; up again: at once */
{
    static music_t m;
    uint32_t i, k, n = 0;
    start(&m, 8, 0, 80);
    to_bar(&m, 2);
    m.bed = 15;
    run(&m, 24, -1);
    for (i = 0; i < 384u * 8u; i++) {
        m.nev = 0;
        music_tick(&m);
        for (k = 0; k < m.nev; k++)
            n += m.ev[k].kind <= EV_CHORD;
    }
    NEED(!n, "all in bed, and %u notes", n);
}

static void more_nights(void)            /* what is called new is new: an idea that was played before comes back only on the night that is for coming back */
{
    uint32_t w, s, news = 0, stale = 0, returns = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 12u; s++) {
            static music_t m;
            static uint8_t had[NPATS][256];
            uint8_t was[NPATS];
            uint32_t night = 0, k;
            start(&m, s, w, 50);
            memset(had, 0, sizeof had);
            for (k = 0; k < NPATS; k++)
                had[k][was[k] = m.gen[k]] = 1;
            while (m.chapter < 24u) {
                to_bar(&m, 1);
                if (m.chapter == night)
                    continue;
                night = m.chapter;
                for (k = 0; k < NPATS; k++)
                    if (m.gen[k] != was[k]) {
                        if (!m.gen[k])
                            returns++;
                        else
                            news++, stale += had[k][m.gen[k]];
                        had[k][was[k] = m.gen[k]] = 1;
                    }
                NEED(music_good(&m.ph), "world %u seed %u: night %u is no good", w, s, night);
            }
        }
    printf("  24 nights, %u tunes: %u new ideas, %u of them heard before; %u times back to the first\n", WORLDS * 12u, news, stale, returns);
    NEED(!stale, "%u of %u new ideas had been played before", stale, news);
    NEED(returns > WORLDS * 12u, "nothing ever comes back (%u)", returns);
}

static void not_by_accident(void)        /* the same keys are not yet the same phrase. Another rhythm, one key hammered, or a scrap of it: he goes on as he was */
{
    static const uint8_t KEY[4] = {3, 7, 5, 10}, ONE[4] = {6, 6, 6, 6}, STEP[4] = {0, 3, 6, 10}, OTHER[4] = {0, 1, 9, 10}, LOOSE[4] = {0, 3, 7, 11}, LATE[4] = {2, 5, 8, 12};
    uint32_t w, s, how;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 6u; s++)
            for (how = 0; how < 5u; how++) {
                static music_t m;
                static const char *const WHAT[5] = {"another rhythm", "one key, hammered", "two notes of it", "played a little loosely", "from another place in the bar"};
                start(&m, s, w, 50);
                to_bar(&m, 3);
                m.out = 0;
                throw_it(&m, how == 1u ? ONE : KEY, STEP, 4);
                throw_it(&m, how == 1u ? ONE : KEY, how == 0u ? OTHER : how == 3u ? LOOSE : how == 4u ? LATE : STEP, how == 2u ? 2 : 4);
                NEED(m.mine == (how > 2u), "world %u seed %u: %s: %s", w, s, WHAT[how], m.mine ? "learnt" : "not learnt");
            }
}

static uint32_t coming_round(uint32_t a, uint32_t b)
{
    uint32_t x = a, y = b;
    while (y) {
        uint32_t t = x % y;
        x = y;
        y = t;
    }
    return a / x * b;
}
static void together_again(void)         /* two lengths make one long pattern, as long as it takes for them to meet, and nothing shorter. The drop has them meet at once */
{
    static const uint8_t PAIR[5][2] = {{15, 16}, {12, 16}, {7, 10}, {31, 16}, {5, 13}};
    uint32_t i, k, s;
    for (i = 0; i < 5u; i++)
        for (s = 1; s <= 8u; s++) {
            static music_t m;
            static uint32_t both[1100];
            uint32_t round = coming_round(PAIR[i][0], PAIR[i][1]), least = 0;
            start(&m, s, s, 60);
            m.song = 0;
            m.out = 0;
            music_tangle(&m, NPATS, 0);
            music_leash(&m, PAT_TUNE, PAIR[i][0]);
            music_leash(&m, PAT_BASS, PAIR[i][1]);
            for (k = 0; k < 1100u; k++) {
                uint32_t at = m.step;
                both[k] = m.at[PAT_TUNE] << 8 | m.at[PAT_BASS];
                while (m.step == at)
                    run(&m, 1, -1);
            }
            for (k = 1; k <= 520u && !least; k++) {
                uint32_t j;
                for (j = 0; j + k < 1100u && both[j] == both[j + k]; j++)
                    ;
                least = j + k == 1100u ? k : 0u;
            }
            NEED(least == round, "%u against %u: together again after %u steps, not %u", PAIR[i][0], PAIR[i][1], least, round);
            music_charge(&m);
            for (k = 0; k < 40u * 24u && m.charge != CHARGE_RUN; k++)
                run(&m, 1, -1);
            NEED(m.charge == CHARGE_RUN && m.at[PAT_TUNE] == 1u % m.len[PAT_TUNE] && m.at[PAT_BASS] == 1u % m.len[PAT_BASS], "he landed, and they aren't together: %u and %u", m.at[PAT_TUNE], m.at[PAT_BASS]);
        }
}

static void one_edit(void)               /* a hand on one of them touches nothing else that is kept; and a time round with an edit in it doesn't say it is whole */
{
    uint32_t p, s, how;
    for (s = 1; s <= 20u; s++)
        for (p = 0; p < NPATS; p++)
            for (how = 0; how < 2u; how++) {
                static music_t m;
                static passes_t log;
                phrase_t was, is;
                start(&m, s, s % WORLDS, 50);
                memset(&log, 0, sizeof log);
                m.log = &log;
                to_bar(&m, 5);
                run(&m, 60, -1);
                music_take(&m, &was);
                if (how)
                    music_leash(&m, p, m.len[p] > 1u ? m.len[p] - 1u : 2u);
                else
                    music_tangle(&m, p, 77);
                music_take(&m, &is);
                NEED(is.bed == was.bed && is.out == was.out && music_good(&is), "an edit woke somebody, or sent them to bed");
                was.tan[p] = is.tan[p];
                was.len[p] = is.len[p];
                was.pos[p] = is.pos[p];
                was.cbar = p == PAT_CHORD ? is.cbar : was.cbar;
                NEED(!memcmp(&was, &is, sizeof is), "%s of pattern %u changed something else", how ? "LEASH" : "TANGLE", p);
                NEED(!how || !log.pass[log.at].whole, "another length for pattern %u, and this time round is still called whole", p);
            }
}

static void never_too_many(void)         /* the queues, as full as hands can make them: nothing is ever dropped that a note's end needs */
{
    uint32_t w, s, i, wait = 0, now = 0;
    for (w = 0; w < WORLDS; w++)
        for (s = 1; s <= 12u; s++) {
            static music_t m;
            uint32_t r = s;
            start(&m, s, w, 100);
            m.swing = 100;
            m.song = 0;
            m.out = 0;
            m.chaos[CH_LEAP] = m.chaos[CH_TRIP] = 100;
            music_tangle(&m, NPATS, 100);
            for (i = 0; i < 64u * 384u; i++) {
                uint32_t k, n = 0;
                r = r * 1664525u + 1013904223u;
                if (i % 12u == 0u)
                    music_drop(&m, r >> 28, 127);
                if (i % 3000u == 0u)
                    music_toy(&m, r >> 20 & 15u);
                if (i % 7000u == 0u)
                    music_charge(&m);
                m.nev = i % 12u ? 0 : m.nev;
                music_tick(&m);
                now = m.nev > now ? m.nev : now;
                for (k = 0; k < MUS_WAITS; k++)
                    n += m.wait[k].live;
                wait = n > wait ? n : wait;
            }
        }
    printf("  the busiest it gets: %u of %u events in a tick, %u of %u waiting\n", now, MUS_EVENTS, wait, MUS_WAITS);
    NEED(now < MUS_EVENTS && wait < MUS_WAITS, "a queue was full: %u events, %u waiting", now, wait);
}

int main(void)
{
    NEED(music_worlds_wrong() < 0, "worlds.h: row %d makes no sense", music_worlds_wrong());
    in_the_mood();
    locks();
    as_big_as_its_knob();
    apart();
    lengths_whenever();
    comes_back();
    a_time_round();
    comes_round();
    he_comes();
    two_at_once();
    whose_again();
    throws_again();
    long_evenings();
    learns();
    caught_and_yarn();
    yours_out();
    keys_and_notes();
    different_ideas();
    nobody_there();
    rough_hands();
    more_nights();
    not_by_accident();
    together_again();
    one_edit();
    never_too_many();
    printf("music: %s\n", fails ? "FAILED" : "passed");
    return fails != 0;
}

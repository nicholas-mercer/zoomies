/* SPDX-License-Identifier: GPL-3.0-only */
#include "music.h"

const uint8_t MUS_MOOD[NMOODS][5] = {{0, 3, 5, 7, 10}, {0, 2, 3, 7, 8}, {0, 1, 5, 7, 8}, {0, 2, 4, 7, 9}, {0, 2, 4, 7, 11}};
static const int8_t ROOTS[NMOODS][4] = {{0, -4, 3, -2}, {0, -4, -5, 3}, {0, 1, 0, -4}, {0, -3, -7, -5}, {0, -7, -3, -5}};   /* semitones */
static const int8_t OTHER[NMOODS] = {-7, -7, -2, 2, 4};  /* WAY_CHORDS: what the third may be instead */

/* a bar of sixteenths each, the first on the left */
#define R(a, b, c, d) ((uint16_t)(0x##a << 12 | 0x##b << 8 | 0x##c << 4 | 0x##d))
static const uint16_t RHYTHM[NFEELS][6] = {
    {R(9, 2, 4, 9), R(9, 2, A, 2), R(A, 2, 9, 2), R(9, 9, 2, 4), R(B, 2, 2, A), R(9, 4, 9, 4)},     /* drive: threes */
    {R(8, 2, 0, 8), R(8, 0, A, 0), R(8, 0, 2, 8), R(A, 0, 8, 0), R(8, 2, 2, 0), R(9, 0, 8, 0)},     /* slow */
    {R(9, 8, 5, 2), R(C, 9, 4, A), R(B, 0, 9, 6), R(9, 6, 0, B), R(D, 2, 5, 8), R(A, 9, 1, 8)},     /* jagged */
    {R(8, A, 8, 2), R(A, 8, 2, 8), R(8, 8, A, 0), R(A, 2, 8, 8), R(8, 2, A, 0), R(A, A, 8, 0)},     /* gentle */
};
static const uint8_t HOPS[6] = {4, 3, 2, 2, 1, 1};       /* a dropped ball, coming to rest */

/* the song: seven parts of a night, round and round. Who rests, how much livelier, and whether it ends in the drop */
#define REST(who) (1u << (who))
static const struct { uint8_t bars, out; int8_t lift; uint8_t drop; } PART[MUS_SECTIONS] = {
    {4, REST(WHO_ZED) | REST(WHO_G), -6, 0},             /* waking up */
    {8, REST(WHO_ZED), 0, 0},                            /* finding their feet */
    {8, 0, 8, 0},                                        /* everybody */
    {4, REST(WHO_PANCAKE) | REST(WHO_G), 30, 1},         /* a breather, and then .. */
    {8, 0, 16, 0},                                       /* zoomies */
    {8, REST(WHO_PICKLES), 6, 0},                        /* just the cats */
    {4, REST(WHO_G) | REST(WHO_ZED), -10, 0},            /* settling down */
};

/* WAY_NIGHT: settling down takes eight bars, not four, so a night is 48 and each starts on the first chord. Its last bar is an ending: the tune
 * lands on home and rests, and there is only Mr. Pickles, dreaming. Then they wake up as they did at first, not half way in */
#define LAST_PART (MUS_SECTIONS - 1u)
static uint32_t part_bars(const music_t *m) { return m->section == LAST_PART && (m->ways & WAY_NIGHT) ? 8u : PART[m->section].bars; }

static uint32_t rnd(music_t *m)
{
    m->rng ^= m->rng << 13;
    m->rng ^= m->rng >> 17;
    m->rng ^= m->rng << 5;
    return m->rng >> 3;
}

/* a choice that is the same every time round */
static uint32_t pick(const music_t *m, uint32_t step, uint32_t who)
{
    uint32_t h = m->seed ^ (step % MUS_STEPS * 0x9E3779B1u) ^ (who * 0x85EBCA6Bu);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

static void emit(music_t *m, uint32_t kind, uint32_t note, uint32_t vel, uint32_t arg)
{
    mevent_t *e;
    if (m->nev >= MUS_EVENTS)
        return;
    e = &m->ev[m->nev++];
    e->kind = (uint8_t)kind;
    e->note = (uint8_t)note;
    e->vel = (uint8_t)vel;
    e->arg = (uint8_t)arg;
    m->ev_len[m->nev - 1u] = 0;
}

static uint32_t fold_note(int32_t n)
{
    while (n > 103)
        n -= 12;
    while (n < 28)
        n += 12;
    return (uint32_t)n;
}

uint32_t music_note(const music_t *m, int32_t degree)
{
    if (degree < 0)
        degree = 0;
    if (degree > 24)
        degree = 24;
    return fold_note(m->root + 12 * (degree / 5) + MUS_MOOD[m->mood][degree % 5] + 12 * m->octave);
}

int music_in_mood(const music_t *m, uint32_t note)
{
    uint32_t k, pc = (note + 120u - m->root) % 12u;
    for (k = 0; k < 5u; k++)
        if (MUS_MOOD[m->mood][k] == pc)
            return 1;
    return 0;
}

/* WAY_CHORDS: every other time round the four chords, the third is another. It goes by round, like the leaps and trips: so a caught loop has
 * the one it had, each time */
static uint32_t root_of(const music_t *m, uint32_t chord, uint32_t round)
{
    int32_t r = (m->ways & WAY_CHORDS) && chord == 2u && (round >> 2 & 1u) ? OTHER[m->mood] : ROOTS[m->mood][chord];
    return (uint32_t)(m->root - 12 + r);
}

uint32_t music_bass(const music_t *m)
{
    return m->engine == ENGINE_BAND ? (uint32_t)(m->root - 12 + band_root(m->mood, m->chord)) : root_of(m, m->chord, m->round);
}

int music_plays(const music_t *m, const stitch_t *s) { return s->rank < m->stir + 6u; }

int music_awake(const music_t *m, uint32_t who) { return !((m->out | m->bed) >> who & 1u); }

uint32_t music_cheer(const music_t *m, uint32_t who) { return m->cheer >> (2u * who) & 3u; }

uint32_t music_length(const music_t *m)
{
    static const uint8_t LEN[14] = {3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 20, 24, 28, 32};
    return LEN[m->chaos[CH_LEASH] * 1399u / 10000u];
}

uint32_t music_at(const music_t *m, uint32_t step)
{
    uint32_t len = music_length(m), from, on = step - m->toy_step;
    step -= m->from;                     /* (the loop's is always 0: it goes by the bars since the start) */
    from = m->toy_step - m->from;
    if (on > 0x7FFFFFFFu)
        on = 0;
    if (m->toy & TOY_STUTTER)
        return (from + on % 2u) % len;
    if (m->toy & TOY_REVERSE)
        return (from % len + len - on % len) % len;
    if (m->toy & TOY_FAST)
        return (from + 2u * on) % len;
    return step % len;
}

/* the mischief grows with ZOOMIES, but there is some even low down. Not at the very bottom: there the loop stands still */
static uint32_t odds(const music_t *m, uint32_t which) { return m->stir < 10u ? 0u : m->chaos[which] * (20u + m->stir) / 200u; }

/* which time round it is, for what is left to chance each time: the same again for a loop that is caught */
static uint32_t time_round(const music_t *m) { return m->engine == ENGINE_BAND ? m->round * 4u + m->shown : m->round; }

static int32_t within(int32_t d, int32_t lo, int32_t hi)        /* turned back at the edges */
{
    if (d < lo)
        d = 2 * lo - d;
    if (d > hi)
        d = 2 * hi - d;
    return d < lo ? lo : d;
}

static uint32_t bar_now(const music_t *m) { return m->now / (16u * MUS_TICKS); }

/* WAY_THEME: in two parts of the song the tune goes somewhere, and comes back. The hook itself is left alone, so the boys, Zed and the
 * next part have it as it was; and it is all there in the part's last time round. A caught loop stays as you caught it
 *   zoomies        every other time round it ends on the fifth, up in the air, and the next one answers: home
 *   just the cats  as it is; then its opening again, a step along; then two steps along; then all of it, home */
stitch_t music_stitch(const music_t *m, uint32_t s)
{
    stitch_t t = m->hook[s];
    uint32_t turn, last;
    int32_t way = pick(m, 0, 71) & 1u ? 1 : -1;
    if (!m->song || m->caught || m->engine == ENGINE_BAND)
        return t;
    if ((m->ways & WAY_NIGHT) && s == 16u && m->section == LAST_PART && bar_now(m) - m->part_bar >= part_bars(m) - 2u)
        t.deg = 5;                       /* the last note of the night */
    if (!(m->ways & WAY_THEME))
        return t;
    turn = bar_now(m) / 2u - m->part_bar / 2u;
    if (m->section == 4u && turn % 2u == 0u && s >= 24u) {
        for (last = MUS_STEPS - 1u; last > 24u && m->hook[last].rank >= 48u; last--)
            ;
        if (s == last)
            t.deg = way > 0 ? 8 : 3;
    } else if (m->section == 5u && (turn == 1u || turn == 2u) && s >= 8u && s < 16u) {
        t = m->hook[s - 8u];
        t.deg = (int8_t)within(t.deg + way * (int32_t)turn, 2, 12);
    }
    return t;
}

int32_t music_degree(const music_t *m, uint32_t step)
{
    int32_t d = music_stitch(m, step).deg, k;
    uint32_t h = pick(m, step, 31u + time_round(m) * 64u);
    if (step && h % 100u < odds(m, CH_LEAP))             /* an octave away: down if it can, up more often */
        d += (h >> 8) % 3u == 0u && d >= 7 ? -5 : 5;
    if (m->toy & TOY_UP)
        d += 5;
    if (step % 4u || m->engine == ENGINE_BAND)           /* (the band's own have been seen to: band.c, fit) */
        return d;
    for (k = 0; k < 4; k++) {                    /* on a beat, not a semitone or a tritone from the bass */
        uint32_t gap = (music_note(m, d) + 120u - music_bass(m)) % 12u;
        if (gap != 1u && gap != 6u)
            break;
        d--;
    }
    return d;
}

/* WAY_BREATH: nothing in the last beat or so of the loop, until it is lively. Stitches only change places, each with its loudness: those that
 * end up there come in late as ZOOMIES goes up, and what was there sounds somewhere earlier. So at any ZOOMIES there are as many notes as
 * there would have been. -> the last stitch before it that is a note */
static uint32_t breathe(music_t *m)
{
    static const uint8_t FROM[NFEELS] = {28, 28, 27, 26};        /* drive hardly stops, and slow has rests enough */
    uint32_t from = FROM[m->feel % NFEELS], s, g, last = 0;
    for (s = from; s < MUS_STEPS; s++) {
        uint32_t best = 0, most = 0;
        if (m->hook[s].rank >= 70u)
            continue;                    /* (quiet enough there) */
        for (g = 1; g < from; g++) {
            uint32_t rank = m->hook[g].rank, good = (rank > 100u ? 1u : rank) + (g % 2u ? 0u : 24u) + (g < 24u ? 0u : 200u);  /* near the end, for something to stop on; on an eighth, if there is a choice */
            if (rank >= 70u && good > most) {
                best = g;
                most = good;
            }
        }
        if (best) {
            uint8_t rank = m->hook[s].rank, vel = m->hook[s].vel;
            m->hook[s].rank = m->hook[best].rank;
            m->hook[s].vel = m->hook[best].vel;
            m->hook[best].rank = rank;
            m->hook[best].vel = vel;
        }
    }
    for (s = 0; s < MUS_STEPS; s++)
        if (m->hook[s].rank < 48u)
            last = s;
    return last;
}

static void knit(music_t *m)
{
    static const int8_t MOVE[8] = {-1, 1, -2, 2, 1, -1, 0, 3}, NEAR[4] = {-1, 1, 0, 2};
    uint32_t a = RHYTHM[m->feel % NFEELS][rnd(m) % 6u], b = RHYTHM[m->feel % NFEELS][rnd(m) % 6u], s, last = 0;
    int32_t d = 5 + (int32_t)(rnd(m) % 4u), leap = 0, shift = (rnd(m) & 1u) ? -1 : 1;
    for (s = 0; s < MUS_STEPS; s++) {
        stitch_t *t = &m->hook[s];
        uint32_t bar = s < 24u ? a : b, on = bar >> (15u - s % 16u) & 1u, h = rnd(m);
        if (s % 16u == 0u)
            on = 1;
        if (s >= 16u && s < 24u) {               /* the second bar starts as the first did .. */
            t->deg = m->hook[s - 16u].deg;
            d = on ? t->deg : d;
        } else if (s >= 24u && on && m->hook[s - 16u].rank < 48u && (h & 3u)) {
            t->deg = (int8_t)within(m->hook[s - 16u].deg + shift, 2, 12);      /* .. and answers it */
            d = t->deg;
        } else if (on) {
            int32_t mv = MOVE[h & 7u];
            if (s && (leap > 1 || leap < -1))    /* after a leap, a step back */
                mv = leap > 0 ? -1 : 1;
            if (s)
                d = within(d + mv, 2, 12);
            leap = mv;
            t->deg = (int8_t)d;
        } else {
            t->deg = (int8_t)within(d + NEAR[h & 3u], 2, 12);
        }
        h >>= 4;
        if (on) {
            t->rank = (uint8_t)(s % 16u == 0u ? 0u : s % 4u == 0u ? 4u + h % 8u : s % 2u == 0u ? 8u + h % 18u : 14u + h % 22u);
            t->vel = (uint8_t)((s % 8u == 0u ? 104u : s % 2u == 0u ? 90u : 78u) + h / 32u % 12u);
            last = s;
        } else {
            t->rank = (uint8_t)(48u + h % 100u);
            t->vel = (uint8_t)(48u + h / 128u % 14u);
        }
        h = pick(m, s, 9);
        m->spark[s].rank = (uint8_t)(s % 4u != 0u && h % 100u < 45u ? 26u + (h >> 8) % 90u : 255u);
        m->spark[s].deg = (int8_t)(11 + (h >> 16) % 6u);
        m->spark[s].vel = (uint8_t)(50u + (h >> 20) % 30u);
        m->hit_t[s] = 0u - 100000u;
        m->keep[s] = 0;
    }
    if (m->ways & WAY_BREATH)
        last = breathe(m);
    m->hook[last].deg = 5;          /* and comes home */
    for (s = 0; s < MUS_STEPS; s++)
        m->home[s] = m->hook[s];
}

static void unlog(music_t *m, uint32_t other)            /* this time round is not all one thing. other: nor are those before it */
{
    if (!m->log)
        return;
    m->log->pass[m->log->at].whole = 0;
    m->log->since += other;
}

/* ------------------------------------------------------------ the band --- */
static asked_t asked(const music_t *m)
{
    asked_t a = {m->zoom, m->chaos[CH_TANGLE], m->cheer_next, m->bed, m->song, (uint8_t)(m->feel % MANNERS)};
    return a;
}

static uint32_t rests(const music_t *m)  /* who has this phrase off, but for those still to come in */
{
    return m->held ? m->held_out : band_out(&m->mind, m->bed);
}

static void show(music_t *m, uint32_t page)              /* two bars, to where the player and the screen look for them */
{
    uint32_t s, i;
    for (s = 0; s < MUS_STEPS; s++) {
        m->hook[s] = m->home[s] = m->page.tune[s];
        m->spark[s] = m->page.spark[s];
    }
    m->shown = (uint8_t)page;
    if (m->charge == CHARGE_RUN)
        return;                          /* (everybody is up for that) */
    m->out = (uint8_t)rests(m);
    for (i = 0; i < 4u && !(m->bed >> WHO_PANCAKE & 1u); i++)
        if (page < m->plan.in[i])
            m->out |= REST(i);
}

static void work_out(music_t *m, uint32_t page)          /* the phrase from the mind, and two bars of it. All in one go: a new tune, a changed mood */
{
    band_plan(&m->mind, m->seed, m->round, m->mood, &m->plan);
    band_page(&m->mind, &m->plan, m->seed, m->round, page, m->mood, m->bass, &m->page);
    m->section = m->mind.scene;
    m->nx.ready = 0;
    show(m, page);
}

static void from_here(music_t *m)        /* a phrase begins, on the two bars we are in */
{
    uint32_t step = (m->now + MUS_TICKS - 1u) / MUS_TICKS;               /* (the next one to sound) */
    m->from = step - step % MUS_STEPS;
}

static void ahead(music_t *m, uint32_t at)               /* a piece of what comes next, on steps where little else happens */
{
    uint32_t k = at % MUS_STEPS, page = at / MUS_STEPS, last = page == BAND_PHRASE / MUS_STEPS - 1u;
    asked_t a;
    if (last && m->caught)
        return;
    if (k == 17u && last) {
        a = asked(m);
        m->nx.mind = m->mind;
        for (k = 0; k < 3u; k++)
            m->nx.mind.voice[k] = m->plan.voice[BAND_BARS - 1u][k];
        if (m->yours.n) {
            m->nx.mind.subj[SUBJ_YOURS] = m->yours;
            m->nx.mind.fresh = 4;
        }
        band_next(&m->nx.mind, m->seed, m->round + 1u, &a);
        m->nx.ready = 1;
    } else if (k == 19u && last && m->nx.ready == 1u) {
        band_plan(&m->nx.mind, m->seed, m->round + 1u, m->mood, &m->nx.plan);
        m->nx.ready = 2;
    } else if (k == 21u && (!last || m->nx.ready == 2u)) {
        band_page(last ? &m->nx.mind : &m->mind, last ? &m->nx.plan : &m->plan, m->seed, m->round + last, last ? 0u : page + 1u, m->mood, m->bass, &m->nx.page);
        m->nx.ready = 3;
    }
}

static void next_phrase(music_t *m, uint32_t step)
{
    uint32_t k;
    m->from = step;
    m->turns++;
    if (!m->caught) {
        for (k = m->nx.ready; k < 2u; k++)               /* (something changed since: again, now) */
            ahead(m, BAND_PHRASE - MUS_STEPS + 17u + 2u * k);
        m->mind = m->nx.mind;
        m->plan = m->nx.plan;
        m->round++;
        m->yours.n = 0;
        m->cheer = m->mind.cheer;
    } else {
        m->nx.ready = 0;
        if (!m->held && m->song) {       /* a loop you caught, given to the song: it says who plays and how lively, and leaves the notes alone */
            asked_t a = asked(m);
            band_part(&m->mind, m->seed, &a);
        }
    }
    m->section = m->mind.scene;
}

void music_seed(music_t *m, uint32_t seed)
{
    uint32_t i;
    unlog(m, 1);
    m->seed = seed;
    m->rng = seed * 2654435761u | 1u;
    for (i = 0; i < 8u; i++)
        rnd(m);
    for (i = 0; i < MUS_BOUNCES; i++)
        m->bounce[i].live = 0;
    m->caught = m->held = 0;
    m->nheard = 0;
    m->reply = 0;
    if (m->engine == ENGINE_BAND) {
        asked_t a = asked(m);
        for (i = 0; i < MUS_STEPS; i++) {
            m->keep[i] = 0;
            m->hit_t[i] = 0u - 100000u;
        }
        m->yours.n = 0;
        m->round = 0;
        m->cheer = m->cheer_next;
        band_new(&m->mind, seed, &a);
        from_here(m);
        work_out(m, 0);
        return;
    }
    m->from = 0;
    knit(m);
}

void music_init(music_t *m, uint32_t seed)
{
    uint8_t *p = (uint8_t *)m;
    uint32_t i;
    for (i = 0; i < sizeof *m; i++)
        p[i] = 0;
    m->root = 48;
    m->zoom = m->stir = 40;
    m->chaos[CH_TANGLE] = 50;
    m->chaos[CH_LEASH] = 100;
    m->playing = 1;
    m->bat_t = m->fix_t = m->treat_t = m->chord_t = m->lit_t = m->slam_t = 0u - 100000u;
    m->reply_step = 0u - 1000u;
    music_seed(m, seed);
}

static void lasting(music_t *m, uint32_t was, uint32_t ticks)    /* how long what was just listed is meant to last */
{
    for (; was < m->nev; was++)
        m->ev_len[was] = (uint16_t)ticks;
}

static void sound(music_t *m, uint32_t kind, int32_t deg, uint32_t vel, uint32_t step)
{
    uint32_t was = m->nev;
    emit(m, kind, music_note(m, deg), vel > 127u ? 127u : vel, 24u + step % MUS_STEPS * 80u / MUS_STEPS);
    if (m->engine == ENGINE_BAND && m->bass >= NBASSES)  /* (yours, and what trips: two steps, in the manner of the vibe) */
        lasting(m, was, band_ticks(m->bass, kind == EV_SPARK ? WHO_ZED : WHO_PANCAKE, 2));
    m->lit = (uint8_t)deg;
    m->lit_t = m->now;
}

/* Pancake listens: one key for each step, the last bar of it, and the latest of those */
static void hear(music_t *m, uint32_t step, uint32_t key)
{
    uint32_t i, n = 0;
    if (m->caught)
        return;                          /* caught is caught: nobody adds to it but you */
    for (i = 0; i < m->nheard; i++)
        if (m->heard[i].step != step && step - m->heard[i].step < 16u)
            m->heard[n++] = m->heard[i];
    if (n == MUS_HEARD)
        for (n = 0; n < MUS_HEARD - 1u; n++)
            m->heard[n] = m->heard[n + 1u];
    m->heard[n].step = step;
    m->heard[n].key = (uint8_t)key;
    m->nheard = (uint8_t)(n + 1u);
}

/* .. and when you pause, throws it back: your rhythm, a little further the way you were going, and home at the end. It is yarn, hung
 * on the loop where there is none, so what follows (how long it stays, catching, saving) is as for yours. No chance in it, and
 * the music's own luck (rng) is left alone: a tune nobody plays into goes as it always did */
static void answer(music_t *m, uint32_t step)
{
    static const uint8_t LATER[4] = {16, 24, 20, 28};    /* where in the loop: on the same beats, or nearly */
    uint32_t n = m->nheard, i, k, best = 4, least = 99, hung = 0, by;
    int32_t way, d;
    if (m->engine == ENGINE_BAND && !m->caught && music_awake(m, WHO_PANCAKE)) {         /* and he remembers it: it is a tune of theirs from the next phrase on */
        uint32_t at[MUS_HEARD];
        uint8_t key[MUS_HEARD];
        tune_t t = {0};
        for (i = 0; i < n; i++) {
            at[i] = m->heard[i].step - m->from;
            key[i] = m->heard[i].key;
        }
        if (band_yours(&t, at, key, n)) {
            m->yours = t;
            if (step - m->from >= BAND_PHRASE - MUS_STEPS)
                m->nx.ready = 0;
        }
    }
    m->nheard = 0;
    if (n < 2u || m->caught || !music_awake(m, WHO_PANCAKE) || m->charge == CHARGE_BUILD)
        return;
    for (i = 0; i < MUS_STEPS; i++)      /* what there is, but his last answer: this one takes its place */
        hung |= (uint32_t)(m->keep[i] && !(m->reply >> i & 1u)) << i;
    for (k = 0; k < 4u; k++) {
        uint32_t full = 0;
        for (i = 0; i < n; i++)
            full += hung >> (m->heard[i].step + LATER[k]) % MUS_STEPS & 1u;
        if (m->heard[0].step + LATER[k] > step && !(hung >> (m->heard[n - 1u].step + LATER[k]) % MUS_STEPS & 1u) && full < least) {
            best = k;
            least = full;
        }
    }
    if (best == 4u)
        return;                          /* no room for the end of it: better no answer */
    for (i = 0; i < MUS_STEPS; i++)
        if (m->reply >> i & 1u)
            m->keep[i] = 0;
    m->reply = 0;
    way = m->heard[n - 1u].key < m->heard[0].key ? -1 : 1;
    by = m->heard[n - 1u].key == m->heard[0].key ? 2u : 1u;
    for (i = 0; i < n; i++) {
        uint32_t at = (m->heard[i].step + LATER[best]) % MUS_STEPS;
        if (hung >> at & 1u)
            continue;                    /* there is one of yours there: it will do */
        d = within(m->heard[i].key + way * (int32_t)by, 0, 15);
        if (i == n - 1u)
            d = (d + 2) / 5 * 5;         /* home, the nearest one */
        m->drop[at] = (uint8_t)d;
        m->keep[at] = MUS_KEEP - 1u;
        m->reply |= 1u << at;
    }
    m->reply_step = m->heard[0].step + LATER[best];
}

void music_drop(music_t *m, uint32_t key)
{
    uint32_t step = (m->now + MUS_TICKS / 2) / MUS_TICKS, i;
    bounce_t *b = 0;
    if (key > 15u)
        key = 15u;
    for (i = 0; i < MUS_BOUNCES && !b; i++)
        if (!m->bounce[i].live)
            b = &m->bounce[i];
    if (!b) {                                    /* all in the air: the oldest is taken over */
        b = &m->bounce[m->next % MUS_BOUNCES];
        m->next++;
    }
    b->live = 1;
    b->deg = (uint8_t)key;
    b->vel = 100;
    b->hop = 0;
    b->from = step;
    b->to = step + HOPS[0];
    sound(m, EV_NOTE, (int32_t)key, 112, step);
    m->drop[step % MUS_STEPS] = (uint8_t)key;
    m->reply &= ~(1u << step % MUS_STEPS);       /* (yours goes over his) */
    hear(m, step, key);
    m->treat_t = m->now;
    m->keep[step % MUS_STEPS] = MUS_KEEP + 1u;   /* the first time round is this one */
    m->hit_t[step % MUS_STEPS] = m->now;
}

static uint32_t stack(const music_t *m, uint32_t root, uint32_t *to)     /* a root, and the two notes of the mood that sit best on it. -> how many */
{
    static const uint8_t BEST[8] = {7, 3, 4, 10, 9, 5, 2, 11};
    uint32_t i, n = 0;
    root += 12u;
    while (root > 57u)
        root -= 12u;
    to[n++] = root;
    for (i = 0; i < 8u && n < 3u; i++)
        if (music_in_mood(m, root + BEST[i]))
            to[n++] = root + BEST[i];
    return n;
}

static uint32_t apart(uint32_t a, uint32_t b) { return a > b ? a - b : b - a; }

static void band_chord(music_t *m, uint32_t bar)
{
    uint32_t i;
    for (i = 0; i < 3u; i++)
        emit(m, EV_CHORD, (uint32_t)(m->root + m->plan.voice[bar][i]), 90, i);
    m->pad = 1;
}

static void chord(music_t *m)
{
    static const uint8_t WHICH[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    uint32_t v[3], n = stack(m, music_bass(m), v), c, k, i;
    if ((m->ways & WAY_CHORDS) && m->chord && n == 3u) {         /* the same notes, but each voice goes to the nearest. Counted from the first chord, */
        n = stack(m, root_of(m, 0, 0), v);                       /* past the usual third one, so it is the same every time */
        for (c = 1; c <= m->chord; c++) {
            uint32_t to[3], best[3] = {0}, least = 999;
            if (stack(m, root_of(m, c, c == m->chord ? m->round : 0u), to) < 3u)
                continue;
            for (k = 0; k < 6u; k++) {
                uint32_t go[3], far = 0;
                for (i = 0; i < 3u; i++) {
                    for (go[i] = to[WHICH[k][i]]; go[i] > v[i] + 6u || go[i] > 69u; )
                        go[i] -= 12u;
                    while (go[i] + 6u < v[i] || go[i] < 38u)
                        go[i] += 12u;
                    far += apart(go[i], v[i]);
                }
                if (far < least && go[0] != go[1] && go[0] != go[2] && go[1] != go[2]) {
                    least = far;
                    best[0] = go[0], best[1] = go[1], best[2] = go[2];
                }
            }
            if (least < 999u)
                v[0] = best[0], v[1] = best[1], v[2] = best[2];
        }
    }
    for (i = 0; i < n; i++)
        emit(m, EV_CHORD, v[i], 90, i);
}

static uint32_t low(uint32_t note)       /* where G plays it */
{
    while (note < 33u)
        note += 12u;
    return note;
}

/* A bass note, semi from the key's low root. low() looks at one note at a time, so a tune around that root had some of its notes an octave up and the
 * others not, and in G and G# most of all. Where the tune is his he goes where it goes: 19 (its lowest, in G) .. 61. The root is 43 .. 54, play.h */
static uint32_t g_note(const music_t *m, int32_t semi)
{
    int32_t note = (int32_t)m->root - 12 + semi;
    return m->page.led && band_whole(m->bass) && note >= 0 ? (uint32_t)note : low((uint32_t)note);
}

/* WAY_LEAD: the last eighth before the chord moves is a note on the way to it: one of the mood's, next to where he is going, from the side
 * he comes from if he can. Not one that rubs against what the tune has there (a semitone, or a tritone). 0: he stays where he is */
static uint32_t on_the_way(const music_t *m, uint32_t step)
{
    uint32_t here = low(music_bass(m)), there = low(root_of(m, (m->chord + 1u) % 4u, m->round + !m->caught)), k, d, i, tune[4], n = 0;
    for (i = 0; i < 2u; i++) {           /* the tune in that eighth, and your yarn */
        uint32_t s = music_at(m, step + i), at = (step + i) % MUS_STEPS;
        stitch_t it = music_stitch(m, s);
        if (music_awake(m, WHO_PANCAKE) && music_plays(m, &it))
            tune[n++] = music_note(m, music_degree(m, s));
        if (m->keep[at])
            tune[n++] = music_note(m, m->drop[at]);
    }
    for (k = 0; k < 2u; k++)
        for (d = 1; d <= 4u; d++) {
            uint32_t note = (here < there) == (k == 0u) ? there - d : there + d, rubs = 0;
            if (note % 12u == here % 12u || !music_in_mood(m, note))
                continue;
            for (i = 0; i < n; i++) {
                uint32_t gap = (note + 120u - tune[i]) % 12u;
                rubs |= gap == 1u || gap == 6u || gap == 11u;
            }
            if (!rubs)
                return note;
        }
    return 0;
}

static void bass(music_t *m, uint32_t step)
{
    uint32_t note = low(music_bass(m)), s16 = step % 16u;
    if (m->charge == CHARGE_RUN) {       /* the dog has had his moment. G will not be outdone by a dog */
        int slow = m->bass != BASS_OFFBEAT && m->bass != BASS_PULSE && m->bass != BASS_LOPE;
        if (slow ? s16 == 8u : s16 == 3u || s16 == 11u || s16 == 14u) {
            emit(m, EV_BASS, note + 12u, 98, slow ? 7 : 1);
            return;
        }
    }
    if (music_cheer(m, WHO_G) >= 2u && m->now / (16u * MUS_TICKS) % 8u == 7u && s16 == 14u) {
        emit(m, EV_BASS, note + 12u, 88, 2);             /* in a good mood he sees the four chords out with a step up */
        return;
    }
    if ((m->ways & WAY_LEAD) && step % 32u == 30u && (m->bass == BASS_OFFBEAT || m->bass == BASS_PULSE || m->bass == BASS_LOPE)) {
        uint32_t to = on_the_way(m, step);               /* (his long notes stay long) */
        if (to) {
            emit(m, EV_BASS, to, 96, 2);
            return;
        }
    }
    switch (m->bass) {
    case BASS_OFFBEAT:
        if (s16 % 4u == 2u)
            emit(m, EV_BASS, note, 104, 2);
        break;
    case BASS_PULSE:
        if (s16 % 2u == 0u)
            emit(m, EV_BASS, note, s16 % 4u ? 84 : 108, 1);
        break;
    case BASS_LOPE:
        if (s16 == 0u || s16 == 7u || s16 == 10u)
            emit(m, EV_BASS, note, s16 ? 92 : 110, s16 == 0u ? 5 : 3);
        break;
    default:
        if (s16 == 0u)
            emit(m, EV_BASS, note, 100, 15);
    }
}

/* the boys: a stitch that plays goes up or down; tangled further, it changes places with the one beside it, so the rhythm
 * goes too */
static void knock(music_t *m)
{
    uint32_t s = rnd(m) % MUS_STEPS, i, h = rnd(m), tangle = m->chaos[CH_TANGLE];
    for (i = 0; i < MUS_STEPS && !music_plays(m, &m->hook[s]); i++)
        s = (s + 1u) % MUS_STEPS;
    m->bat = (uint8_t)s;
    m->bat_t = m->now;
    if ((h >> 12) % 100u < tangle / 2u && s % 16u > 1u) {
        stitch_t t = m->hook[s];
        m->hook[s] = m->hook[s ^ 1u];
        m->hook[s ^ 1u] = t;
        return;
    }
    m->hook[s].deg = (int8_t)within(m->hook[s].deg + ((h >> 8 & 1u) ? 1 : -1) * (1 + (int32_t)((h >> 9) % (1u + tangle / 25u))), 2, 13);
}

static int astray(const music_t *m, uint32_t s) { return m->hook[s].deg != m->home[s].deg || m->hook[s].rank != m->home[s].rank; }

/* Zed: puts one back exactly where it was. 0: there is nothing to put back */
static int tidy(music_t *m)
{
    uint32_t s = rnd(m) % MUS_STEPS, i;
    for (i = 0; i < MUS_STEPS && !astray(m, s); i++)
        s = (s + 1u) % MUS_STEPS;
    if (i == MUS_STEPS)
        return 0;
    m->hook[s] = m->home[s];
    m->hook[s ^ 1u] = m->home[s ^ 1u];   /* (they may have changed places) */
    m->fix = (uint8_t)s;
    m->fix_t = m->now;
    return 1;
}

/* one of them does something. While she is up she keeps the tune together, but the livelier it is the less they listen;
 * in bed, nobody does, and it drifts */
static void swat(music_t *m)
{
    uint32_t s, n = 0, order;
    for (s = 0; s < MUS_STEPS; s++)
        n += (uint32_t)astray(m, s);
    order = 66u - m->stir / 2u + n * 3u + 5u * music_cheer(m, WHO_ZED);          /* (content, she tries harder) */
    if (music_awake(m, WHO_ZED) && rnd(m) % 100u < (order > 85u ? 85u : order) && tidy(m))
        return;
    knock(m);
}

static void settle(music_t *m)           /* the hook as it goes now is how it should be, from here on */
{
    uint32_t s;
    for (s = 0; s < MUS_STEPS; s++)
        m->home[s] = m->hook[s];
}

void music_catch(music_t *m, uint32_t on)
{
    uint32_t s;
    if (m->engine == ENGINE_BAND) {      /* the whole phrase it is in, everyone's part of it: from its first bar to its last, and round */
        if (on && !m->held)
            m->held_out = (uint8_t)band_out(&m->mind, m->bed);
        m->caught = m->held = (uint8_t)(on != 0u);
        m->nheard = 0;
        m->reply = 0;
        m->yours.n = 0;
        if (m->shown == BAND_PHRASE / MUS_STEPS - 1u)
            m->nx.ready = 0;
        return;
    }
    if (on && !m->caught) {              /* as it goes this time round */
        stitch_t as[MUS_STEPS];
        for (s = 0; s < MUS_STEPS; s++)
            as[s] = music_stitch(m, s);
        for (s = 0; s < MUS_STEPS; s++)
            m->hook[s] = as[s];
    }
    m->caught = m->held = (uint8_t)(on != 0u);
    m->nheard = 0;
    m->reply = 0;                        /* (his answer is caught with the rest) */
    if (on) {
        if ((m->ways & WAY_NIGHT) && m->section == LAST_PART)
            m->out &= (uint8_t)~REST(WHO_PANCAKE);       /* in the very last bar: it is his tune you want, not his rest */
        m->held_out = m->out;
        settle(m);                       /* what you caught is what Zed keeps them to, once it is let go */
    } else {
        m->part_bar = bar_now(m);        /* the part it held starts over, so it does not jump at the next bar */
    }
}

void music_song(music_t *m, uint32_t on)
{
    m->song = (uint8_t)(on != 0u);
    if (m->engine == ENGINE_BAND) {
        m->held = 0;
        m->mind.song = m->song;
        m->nx.ready = 0;
        if (m->charge != CHARGE_RUN)
            m->out = (uint8_t)band_out(&m->mind, m->bed);
        return;
    }
    m->section = on ? 1 : 0;
    m->part_bar = bar_now(m);
    m->out = m->held = 0;
}

void music_take(const music_t *m, phrase_t *to)
{
    uint32_t s;
    to->seed = m->seed;
    to->round = m->round;
    if (m->engine == ENGINE_BAND)
        band_pack(&m->mind, to->mind);
    for (s = 0; s < MUS_STEPS; s++) {
        if (m->engine != ENGINE_BAND)
            to->hook[s] = m->hook[s];
        to->keep[s] = m->keep[s] > MUS_KEEP ? MUS_KEEP : m->keep[s];     /* (just dropped: from the next time round) */
        to->drop[s] = m->keep[s] ? m->drop[s] : 0;
    }
    to->caught = m->caught;
    to->held = m->held;
    to->song = m->song;
    to->bed = m->bed;
    to->out = m->held ? m->held_out : 0;
    to->section = m->held ? m->section : 0;
    to->cheer = m->cheer;
    to->ways = m->ways;
    to->engine = m->engine;
    if (m->engine == ENGINE_BAND) {
        to->out = (uint8_t)rests(m);
        to->section = m->mind.scene;
    }
}

void music_pass(const music_t *m, const pass_t *p, phrase_t *to)
{
    uint32_t s;
    music_take(m, to);
    for (s = 0; s < MUS_STEPS; s++) {    /* (a mind takes the same room, whatever is in it) */
        to->hook[s] = p->hook[s];
        to->keep[s] = p->keep[s] > MUS_KEEP ? MUS_KEEP : p->keep[s];
        to->drop[s] = p->keep[s] ? p->drop[s] : 0;
    }
    to->round = p->round;
    to->caught = to->held = 1;
    to->out = p->out;
    to->section = p->section;
    to->cheer = p->cheer;
}

/* once a step, before it sounds: the stitch it plays goes down as it is now */
static void write_down(music_t *m, uint32_t step, uint32_t s)
{
    uint32_t k = step % MUS_STEPS, i;
    pass_t *p = &m->log->pass[m->log->at];
    if (k == 0u) {
        if (p->whole)
            m->log->done++;              /* (that one has ended: it stays as it is until the one after this begins) */
        if (p->whole)
            m->log->at ^= 1u;
        p = &m->log->pass[m->log->at];
        for (i = 0; i < MUS_STEPS; i++) {
            p->hook[i] = music_stitch(m, i);
            p->keep[i] = 0;
        }
        p->round = m->round;
        p->turn = step / MUS_STEPS;
        p->out = m->out;
        p->section = m->section;
        p->cheer = m->cheer;
        p->whole = 1;
    }
    p->hook[s] = music_stitch(m, s);
    p->drop[k] = m->drop[k];
    p->keep[k] = m->keep[k];
    if (m->charge != CHARGE_NO || m->surge || m->caught || p->out != m->out || p->section != m->section)
        p->whole = 0;
}

void music_put(music_t *m, const phrase_t *from)
{
    uint32_t s, held = m->held, song = m->song;
    m->ways = from->ways;
    m->engine = from->engine;
    if (m->engine == ENGINE_BAND) {      /* the phrase it was in, from its first bar */
        uint8_t mind[MIND_BYTES];
        for (s = 0; s < MIND_BYTES; s++)
            mind[s] = from->mind[s];
        unlog(m, 1);
        for (s = 0; s < MUS_BOUNCES; s++)
            m->bounce[s].live = 0;
        for (s = 0; s < MUS_STEPS; s++) {
            m->drop[s] = from->drop[s];
            m->keep[s] = from->keep[s];
            m->hit_t[s] = 0u - 100000u;
        }
        m->seed = from->seed;
        m->round = from->round;
        m->nheard = 0;
        m->reply = 0;
        m->yours.n = 0;
        m->cheer = from->cheer;
        m->bed = from->bed;
        m->song = from->song;
        m->caught = from->caught;
        m->held = from->held;
        m->held_out = from->out;
        if (!band_unpack(mind, &m->mind)) {              /* (what is read is checked before it gets here: never silence, all the same) */
            asked_t a = asked(m);
            band_new(&m->mind, m->seed, &a);
        }
        m->mind.song = m->song;
        from_here(m);
        work_out(m, 0);
        return;
    }
    m->from = 0;
    music_seed(m, from->seed);           /* its sparkles */
    m->round = from->round;
    for (s = 0; s < MUS_STEPS; s++) {
        m->hook[s] = from->hook[s];
        m->drop[s] = from->drop[s];
        m->keep[s] = from->keep[s];
    }
    settle(m);
    m->cheer = from->cheer;
    if (from->song != song || held)
        music_song(m, from->song);
    m->bed = from->bed;
    m->caught = from->caught;
    m->held = from->held;
    if (m->held) {
        m->section = from->section;
        m->out = m->held_out = from->out;
    }
}

void music_toy(music_t *m, uint32_t toys)
{
    if (toys & ~m->toy & (TOY_STUTTER | TOY_REVERSE | TOY_FAST))
        m->toy_step = ((m->now + MUS_TICKS / 2) / MUS_TICKS) & ~1u;
    m->toy = (uint8_t)toys;
}

void music_chord(music_t *m)
{
    if (m->engine == ENGINE_BAND)
        band_chord(m, (m->now / MUS_TICKS - m->from) % BAND_PHRASE / 16u);
    else
        chord(m);
}

void music_top(music_t *m)
{
    uint32_t i;
    m->now = 0;
    m->part_bar = 0;
    m->charge = CHARGE_NO;
    m->surge = 0;
    if (m->engine == ENGINE_BAND) {      /* the phrase it is in, from its first bar */
        from_here(m);
        work_out(m, 0);
    } else if (!m->held) {
        m->section = 0;
        m->out = m->song ? PART[0].out : 0;
    } else {
        m->out = m->held_out;
    }
    m->toy_step = 0;
    unlog(m, 1);
    m->nheard = 0;
    m->reply_step = 0u - 1000u;
    for (i = 0; i < MUS_BOUNCES; i++)
        m->bounce[i].live = 0;
    for (i = 0; i < MUS_STEPS; i++)
        m->hit_t[i] = 0u - 100000u;
    m->bat_t = m->fix_t = m->treat_t = m->chord_t = m->lit_t = m->slam_t = 0u - 100000u;
}

void music_charge(music_t *m)
{
    if (m->charge == CHARGE_NO)
        m->charge = CHARGE_ASKED;
}

void music_call(music_t *m, uint32_t who)
{
    if (music_awake(m, who)) {
        m->bed |= (uint8_t)(1u << who);
    } else {
        m->bed &= (uint8_t)~(1u << who);
        m->held_out &= (uint8_t)~(1u << who);
        m->out &= (uint8_t)~(1u << who);         /* called while the song has them resting: up at once */
        m->plan.in[who] = 0;
    }
}

static void stirred(music_t *m)          /* ZOOMIES, the part of the song, and what Mr. Pickles did to everyone */
{
    int32_t z = m->zoom + m->surge + (m->engine == ENGINE_BAND ? band_lift(&m->mind) : m->song ? PART[m->section].lift : 0);
    m->stir = (uint8_t)(z < 0 ? 0 : z > 100 ? 100 : z);
}

static void dog_runs(music_t *m, uint32_t step)          /* at a bar: he comes through, runs, and has been */
{
    uint32_t i, loop = !m->caught && m->engine == ENGINE_LOOP;           /* (the band's notes stay where they are: it is what they do next that he changes) */
    if (m->charge == CHARGE_BUILD) {                     /* through! */
        m->charge = CHARGE_RUN;
        m->charge_step = step;
        m->slam_t = m->now;
        m->out = 0;
        m->surge = (uint8_t)(32u + 6u * music_cheer(m, WHO_PICKLES));    /* (happy, he stirs them up a little more) */
        emit(m, EV_SLAM, music_bass(m), 120, 0);
        for (i = 0; i < 4u && loop; i++)
            knock(m);
        m->mind.boost = m->engine == ENGINE_BAND && !m->caught && m->song && m->section != 4u;
    } else if (m->charge == CHARGE_RUN && step - m->charge_step == 16u) {        /* and round again */
        for (i = 0; i < 2u && loop; i++)
            knock(m);
    } else if (m->charge == CHARGE_RUN && step - m->charge_step >= 32u) {
        m->charge = CHARGE_NO;
        if (m->held)
            m->out = m->held_out;                        /* he has been. The loop you caught goes on as it was */
        else if (m->engine == ENGINE_BAND)
            m->out = (uint8_t)rests(m);
    }
}

static void dog_hears(music_t *m, uint32_t step)
{
    if (m->charge == CHARGE_ASKED) {
        m->charge = CHARGE_BUILD;
        m->charge_step = step;
        emit(m, EV_RISE, 0, 0, 14);
    }
}

static void new_bar(music_t *m, uint32_t step)
{
    uint32_t bar = step / 16u, i;
    dog_runs(m, step);
    if (m->song && !m->held && bar - m->part_bar >= part_bars(m)) {
        uint32_t over = m->section == LAST_PART;
        m->section = (uint8_t)(!over ? m->section + 1u : m->ways & WAY_NIGHT ? 0u : 1u);
        if (over && (m->ways & WAY_NIGHT) && !m->caught && !(m->bed >> WHO_ZED & 1u))
            for (i = 0; i < MUS_STEPS; i++)      /* Zed was up first */
                m->hook[i] = m->home[i];
        m->part_bar = bar;
        m->out = PART[m->section].out;
        if (m->charge == CHARGE_RUN)
            m->out = 0;
    }
    if (m->song && !m->held && PART[m->section].drop && bar - m->part_bar == PART[m->section].bars - 1u)
        music_charge(m);
    dog_hears(m, step);
}

static void build(music_t *m, uint32_t k, uint32_t half)         /* he is coming: faster and higher, then nothing at all */
{
    if (k == 14u && !half)
        emit(m, EV_HUSH, 0, 0, 0);
    if (k >= 14u || (k < 8u && (k & 1u)) || (half && k < 11u))
        return;
    sound(m, EV_NOTE, 4 + (int32_t)k * 3 / 4, 58u + k * 4u, k * 2u);
}

/* what a step may do besides play: 0 nothing, 2 or 3 that many times, 9 it is missed */
static uint32_t trips(const music_t *m, uint32_t s)
{
    uint32_t h = pick(m, s, 32u + time_round(m) * 64u);
    if (h % 100u >= odds(m, CH_TRIP) * 3u / 2u)
        return 0;
    h = (h >> 8) % 10u;
    return h < 4u ? 2u : h < 6u ? 3u : s % 16u ? 9u : 2u;     /* (never the first beat of a bar) */
}

/* what you threw, his answer to it, and what still bounces. used: the keys that sound already; -> how many notes there are now */
static uint32_t yarn(music_t *m, uint32_t step, uint32_t s, uint32_t used, uint32_t notes, uint32_t building, uint32_t round)
{
    uint32_t k = step % MUS_STEPS, i;
    if (m->reply >> k & 1u && step - m->reply_step < MUS_STEPS && m->keep[k] && !building && !(used >> m->drop[k] & 1u)) {
        sound(m, EV_NOTE, m->drop[k], 100, k);   /* his answer, the first time: heard over what still bounces */
        used |= 1u << m->drop[k];
        notes++;
        m->treat_t = m->now;             /* (he hops as he throws) */
    }
    for (i = 0; i < MUS_BOUNCES; i++) {          /* yarn landing */
        bounce_t *b = &m->bounce[i];
        if (!b->live || step < b->to)
            continue;
        if (!(used >> b->deg & 1u) && notes < 3u && !(building && step - m->charge_step >= 14u)) {
            sound(m, EV_NOTE, b->deg, b->vel, s);
            used |= 1u << b->deg;
            notes++;
        }
        b->vel = (uint8_t)(b->vel * 3u / 4u);
        b->from = step;
        if (++b->hop >= 6u)
            b->live = 0;
        else
            b->to = step + HOPS[b->hop];
    }
    if (m->keep[k]) {                            /* what you dropped keeps the bar's time, whatever the hook does */
        if (m->keep[k] <= MUS_KEEP && !building && !(used >> m->drop[k] & 1u) && notes < 3u) {
            sound(m, EV_NOTE, m->drop[k], 64u + m->keep[k] * 8u, k);
            notes++;
        }
        /* with Pancake up it goes twice as many rounds: he brings it back, and happier, more often still */
        if (m->keep[k] > MUS_KEEP || (!m->caught && (round % (2u + music_cheer(m, WHO_PANCAKE)) == 1u || !music_awake(m, WHO_PANCAKE))))
            m->keep[k]--;
        if (!m->keep[k])
            m->reply &= ~(1u << k);
    }
    return notes;
}

static void band_down(music_t *m, uint32_t step, uint32_t at)            /* write_down(), a phrase at a time */
{
    uint32_t k = step % MUS_STEPS, i;
    pass_t *p = &m->log->pass[m->log->at];
    if (at == 0u) {
        if (p->whole) {
            m->log->done++;
            m->log->at ^= 1u;
        }
        p = &m->log->pass[m->log->at];
        band_pack(&m->mind, p->mind);
        for (i = 0; i < MUS_STEPS; i++)
            p->keep[i] = 0;
        p->round = m->round;
        p->turn = m->turns;
        p->out = (uint8_t)rests(m);
        p->section = m->section;
        p->cheer = m->cheer;
        p->whole = 1;
    }
    p->drop[k] = m->drop[k];
    p->keep[k] = m->keep[k];
    if (m->charge != CHARGE_NO || m->surge || m->caught || m->song != m->mind.song)
        p->whole = 0;
}

static void band_step(music_t *m, uint32_t step)
{
    uint32_t at = step - m->from, bar, k, s, building, used = 0, notes = 0, was, trip, comp, comp_len;
    stitch_t it;
    int32_t deg;
    if (at >= BAND_PHRASE) {
        next_phrase(m, step);
        at = 0;
        m->shown = 255;
    }
    bar = at / 16u;
    k = at % MUS_STEPS;
    if (m->page.mood != m->mood || m->page.style != m->bass) {           /* the knob for MOOD: the same phrase, in that one */
        work_out(m, at / MUS_STEPS);
    } else if (m->shown != at / MUS_STEPS) {
        if (m->nx.ready == 3u && m->nx.page.mood == m->mood && m->nx.page.style == m->bass)
            m->page = m->nx.page;
        else
            band_page(&m->mind, &m->plan, m->seed, m->round, at / MUS_STEPS, m->mood, m->bass, &m->page);
        m->nx.ready = 0;
        show(m, at / MUS_STEPS);
    }
    comp = band_comp(m->bass, m->mind.now[DIM_DOG], &comp_len);
    if (at % 16u == 0u) {
        dog_runs(m, step);
        if (m->mind.drop && !m->caught && bar == BAND_BARS - 1u && m->song)
            music_charge(m);
        dog_hears(m, step);
        if (m->plan.chord[bar] != m->chord)
            m->chord_t = m->now;
        m->chord = m->plan.chord[bar];
        if (!music_awake(m, WHO_PICKLES)) {
            if (m->pad)
                emit(m, EV_LIFT, 0, 0, 0);
            m->pad = 0;
        } else if (comp) {
            m->stab = m->stab ? m->stab : 1; /* (one from before, held or not, is let go now) */
        } else if (k == 0u || !m->pad || m->plan.chord[bar] != m->plan.chord[bar - 1u] || (m->charge == CHARGE_RUN && step == m->charge_step)) {
            band_chord(m, bar);
        }
    }
    if (m->surge && step % 2u == 0u)
        m->surge--;
    stirred(m);
    building = m->charge == CHARGE_BUILD;
    if (comp && m->stab && !--m->stab && m->pad) {
        emit(m, EV_LIFT, 0, 0, 0);
        m->pad = 0;
    }
    if (comp >> (15u - at % 16u) & 1u && music_awake(m, WHO_PICKLES) && !building && !(m->plan.fin && bar == BAND_BARS - 1u && at % 16u)) {
        band_chord(m, bar);
        m->stab = (uint8_t)comp_len;
    }
    if (m->page.lift == k && m->pad && !building) {
        emit(m, EV_LIFT, 0, 0, 0);
        m->pad = 0;
    }
    if (m->nheard && (int32_t)(step - m->heard[m->nheard - 1u].step) >= MUS_PAUSE)
        answer(m, step);
    s = music_at(m, step);
    if (m->log)
        band_down(m, step, at);
    it = music_stitch(m, s);
    deg = music_degree(m, s);
    if (music_awake(m, WHO_G) && !building) {
        const low_t *b = &m->page.bass[k];
        uint32_t s16 = k % 16u;
        if (b->len) {
            was = m->nev;
            emit(m, EV_BASS, g_note(m, b->semi), b->vel, b->len);
            lasting(m, was, band_ticks(m->bass, WHO_G, b->len));
        } else if (m->charge == CHARGE_RUN && (band_held(m->bass) ? s16 == 8u : s16 == 3u || s16 == 11u || s16 == 14u))
            emit(m, EV_BASS, g_note(m, band_root(m->mood, m->chord)) + 12u, 98, band_held(m->bass) ? 7 : 1);
    } else if (m->page.led && m->page.bass[k].len && (m->bed >> WHO_G & 1u) && music_awake(m, WHO_PANCAKE) && !building) {
        const low_t *b = &m->page.bass[k];       /* you put G to bed in the middle of his tune: Pancake knows how it goes, until the next phrase is made without him */
        was = m->nev;
        emit(m, EV_NOTE, (uint32_t)(m->root + b->semi), b->vel, 64);
        lasting(m, was, band_ticks(m->bass, WHO_PANCAKE, b->len));
        notes++;
    }
    trip = trips(m, s);
    if (building) {
        build(m, step - m->charge_step, 0);
        notes++;
    } else if (music_awake(m, WHO_PANCAKE) && music_plays(m, &it) && (trip != 9u || it.rank < 12u)) {    /* (what holds the tune together is never missed) */
        was = m->nev;
        sound(m, EV_NOTE, deg, it.vel, s);
        lasting(m, was, band_ticks(m->bass, WHO_PANCAKE, m->page.len[s]));
        m->hit_t[s] = m->now;
        used |= 1u << deg;
        notes++;
        if (s == m->page.bat) {
            m->bat = (uint8_t)s;
            m->bat_t = m->now;
        } else if (s == m->page.fix && music_awake(m, WHO_ZED)) {
            m->fix = (uint8_t)s;
            m->fix_t = m->now;
        }
    }
    notes = yarn(m, step, s, used, notes, building, time_round(m));
    if (music_awake(m, WHO_ZED) && !building && music_plays(m, &m->spark[s]) && notes < 3u)
        sound(m, EV_SPARK, m->spark[s].deg, m->spark[s].vel, 31u - s);
    ahead(m, at);
}

static void play_step(music_t *m, uint32_t step)
{
    uint32_t s, k = step % MUS_STEPS, i, used = 0, notes = 0, bar = step / 16u, building;
    int32_t deg;
    stitch_t it;
    if (step % 16u == 0u)
        new_bar(m, step);
    else if (step % 16u == 1u && (m->ways & WAY_NIGHT) && m->song && !m->held && m->section == LAST_PART && m->charge == CHARGE_NO
             && bar - m->part_bar == part_bars(m) - 1u)
        m->out |= REST(WHO_PANCAKE);
    if (m->surge && step % 2u == 0u)
        m->surge--;
    stirred(m);
    if (k == 0u) {
        uint32_t c = bar / 2u % 4u;
        if (!c && !m->caught)
            m->cheer = m->cheer_next;
        if (!m->caught)
            m->round++;
        if (c != m->chord)
            m->chord_t = m->now;
        m->chord = (uint8_t)c;
    }
    if (k == 0u || (m->charge == CHARGE_RUN && step == m->charge_step))
        if (music_awake(m, WHO_PICKLES))
            chord(m);
    building = m->charge == CHARGE_BUILD;
    if (m->nheard && (int32_t)(step - m->heard[m->nheard - 1u].step) >= MUS_PAUSE)
        answer(m, step);
    s = music_at(m, step);
    if (m->log)
        write_down(m, step, s);
    it = music_stitch(m, s);
    deg = music_degree(m, s);
    if (music_awake(m, WHO_G) && !building)
        bass(m, step);
    if (building) {
        build(m, step - m->charge_step, 0);
        notes++;
    } else if (music_awake(m, WHO_PANCAKE) && music_plays(m, &it) && trips(m, s) != 9u) {
        sound(m, EV_NOTE, deg, it.vel, s);
        m->hit_t[s] = m->now;
        used |= 1u << deg;
        notes++;
    }
    notes = yarn(m, step, s, used, notes, building, m->round);
    if (music_awake(m, WHO_ZED) && !building && music_plays(m, &m->spark[s]) && notes < 3u)
        sound(m, EV_SPARK, m->spark[s].deg, m->spark[s].vel, 31u - s);
    i = m->stir * 3u * m->chaos[CH_TANGLE] / 200u;
    if (!m->caught && step % 8u == 7u && m->stir >= 10u && rnd(m) % 100u < (i > 95u ? 95u : i))
        swat(m);
}

void music_tick(music_t *m)
{
    uint32_t in16, step, late, s;
    if (!m->playing)
        return;
    in16 = m->now % MUS_TICKS;
    step = m->now / MUS_TICKS;
    late = step & 1u ? m->swing * 9u / 100u : 0u;        /* swing: every other sixteenth comes a little late */
    if (in16 == 0u && step % 4u == 0u)
        emit(m, EV_BEAT, 0, 0, 0);
    if (in16 == late) {
        if (m->engine == ENGINE_BAND)
            band_step(m, step);
        else
            play_step(m, step);
    } else if (m->charge == CHARGE_BUILD) {
        if (in16 == late + 12u)
            build(m, step - m->charge_step, 1);
    } else if (in16 > late && music_awake(m, WHO_PANCAKE)) {     /* between the sixteenths: stutters, and double time */
        uint32_t t;
        stitch_t it;
        s = music_at(m, step);
        if (m->toy & TOY_FAST) {
            s = (s + 1u) % music_length(m);
            it = music_stitch(m, s);
            if (in16 == late + 12u && music_plays(m, &it))
                sound(m, EV_NOTE, music_degree(m, s), it.vel, s);
        } else {
            it = music_stitch(m, s);
            t = music_plays(m, &it) ? trips(m, s) : 0u;
            if ((t == 2u && in16 == late + 12u) || (t == 3u && (in16 == late + 8u || in16 == late + 16u)))
                sound(m, EV_NOTE, music_degree(m, s), it.vel * 2u / 3u, s);
        }
    }
    m->now++;
}

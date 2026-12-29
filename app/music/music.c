/* SPDX-License-Identifier: GPL-3.0-only */
#include "music.h"

static const uint8_t MOOD[NMOODS][5] = {{0, 3, 5, 7, 10}, {0, 2, 3, 7, 8}, {0, 1, 5, 7, 8}, {0, 2, 4, 7, 9}};
static const int8_t ROOTS[NMOODS][4] = {{0, -4, 3, -2}, {0, -4, -5, 3}, {0, 1, 0, -4}, {0, -3, -7, -5}};   /* semitones */

/* a bar of sixteenths each, the first on the left */
#define R(a, b, c, d) ((uint16_t)(0x##a << 12 | 0x##b << 8 | 0x##c << 4 | 0x##d))
static const uint16_t RHYTHM[NFEELS][6] = {
    {R(9, 2, 4, 9), R(9, 2, A, 2), R(A, 2, 9, 2), R(9, 9, 2, 4), R(B, 2, 2, A), R(9, 4, 9, 4)},     /* drive: threes */
    {R(8, 2, 0, 8), R(8, 0, A, 0), R(8, 0, 2, 8), R(A, 0, 8, 0), R(8, 2, 2, 0), R(9, 0, 8, 0)},     /* slow */
    {R(9, 8, 5, 2), R(C, 9, 4, A), R(B, 0, 9, 6), R(9, 6, 0, B), R(D, 2, 5, 8), R(A, 9, 1, 8)},     /* jagged */
    {R(8, A, 8, 2), R(A, 8, 2, 8), R(8, 8, A, 0), R(A, 2, 8, 8), R(8, 2, A, 0), R(A, A, 8, 0)},     /* gentle */
};
static const uint8_t HOPS[6] = {4, 3, 2, 2, 1, 1};       /* a dropped ball, coming to rest */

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
    return fold_note(m->root + 12 * (degree / 5) + MOOD[m->mood][degree % 5] + 12 * m->octave);
}

int music_in_mood(const music_t *m, uint32_t note)
{
    uint32_t k, pc = (note + 120u - m->root) % 12u;
    for (k = 0; k < 5u; k++)
        if (MOOD[m->mood][k] == pc)
            return 1;
    return 0;
}

uint32_t music_bass(const music_t *m) { return (uint32_t)(m->root - 12 + ROOTS[m->mood][m->chord]); }

int music_plays(const music_t *m, const stitch_t *s) { return s->rank < m->zoom + 6u; }

int32_t music_degree(const music_t *m, uint32_t step)
{
    int32_t d = m->hook[step].deg, k;
    if (step % 4u)
        return d;
    for (k = 0; k < 4; k++) {                    /* on a beat, not a semitone or a tritone from the bass */
        uint32_t gap = (music_note(m, d) + 120u - music_bass(m)) % 12u;
        if (gap != 1u && gap != 6u)
            break;
        d--;
    }
    return d;
}

static int32_t within(int32_t d, int32_t lo, int32_t hi)        /* turned back at the edges */
{
    if (d < lo)
        d = 2 * lo - d;
    if (d > hi)
        d = 2 * hi - d;
    return d < lo ? lo : d;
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
    m->hook[last].deg = 5;          /* and comes home */
    for (s = 0; s < MUS_STEPS; s++)
        m->home[s] = m->hook[s].deg;
}

void music_seed(music_t *m, uint32_t seed)
{
    uint32_t i;
    m->seed = seed;
    m->rng = seed * 2654435761u | 1u;
    for (i = 0; i < 8u; i++)
        rnd(m);
    for (i = 0; i < MUS_BOUNCES; i++)
        m->bounce[i].live = 0;
    m->caught = 0;
    knit(m);
}

void music_init(music_t *m, uint32_t seed)
{
    uint8_t *p = (uint8_t *)m;
    uint32_t i;
    for (i = 0; i < sizeof *m; i++)
        p[i] = 0;
    m->root = 48;
    m->zoom = 40;
    m->playing = 1;
    m->bat_t = m->chord_t = m->lit_t = 0u - 100000u;
    music_seed(m, seed);
}

static void sound(music_t *m, uint32_t kind, int32_t deg, uint32_t vel, uint32_t step)
{
    emit(m, kind, music_note(m, deg), vel > 127u ? 127u : vel, 24u + step % MUS_STEPS * 80u / MUS_STEPS);
    m->lit = (uint8_t)deg;
    m->lit_t = m->now;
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
    m->keep[step % MUS_STEPS] = MUS_KEEP + 1u;   /* the first time round is this one */
    m->hit_t[step % MUS_STEPS] = m->now;
}

static void chord(music_t *m)            /* the bass's root, and the two notes of the mood that sit best on it */
{
    static const uint8_t BEST[8] = {7, 3, 4, 10, 9, 5, 2, 11};
    int32_t root = (int32_t)music_bass(m) + 12;
    uint32_t i, n = 0;
    while (root > 57)
        root -= 12;
    emit(m, EV_CHORD, (uint32_t)root, 90, n++);
    for (i = 0; i < 8u && n < 3u; i++)
        if (music_in_mood(m, (uint32_t)root + BEST[i]))
            emit(m, EV_CHORD, (uint32_t)root + BEST[i], 90, n++);
}

static void bass(music_t *m, uint32_t s16)
{
    uint32_t note = music_bass(m);
    while (note < 33u)
        note += 12u;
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

static void swat(music_t *m)             /* Zed: a stitch that plays goes up or down a little; or back where it was */
{
    uint32_t s = rnd(m) % MUS_STEPS, i, h = rnd(m);
    for (i = 0; i < MUS_STEPS && !music_plays(m, &m->hook[s]); i++)
        s = (s + 1u) % MUS_STEPS;
    if (m->hook[s].deg != m->home[s] && h % 100u > m->zoom)
        m->hook[s].deg = m->home[s];
    else
        m->hook[s].deg = (int8_t)within(m->hook[s].deg + ((h >> 8 & 1u) ? 1 : -1) * (1 + (int32_t)((h >> 9) % 3u)), 2, 13);
    m->bat = (uint8_t)s;
    m->bat_t = m->now;
}

static void play_step(music_t *m, uint32_t step)
{
    uint32_t s = step % MUS_STEPS, i, used = 0, notes = 0, bar = step / 16u;
    int32_t deg = music_degree(m, s);
    if (s == 0u) {
        uint32_t c = bar / 2u % 4u;
        if (c != m->chord)
            m->chord_t = m->now;
        m->chord = (uint8_t)c;
        chord(m);
        deg = music_degree(m, s);
    }
    bass(m, step % 16u);
    if (music_plays(m, &m->hook[s])) {
        sound(m, EV_NOTE, deg, m->hook[s].vel, s);
        m->hit_t[s] = m->now;
        used |= 1u << deg;
        notes++;
    }
    for (i = 0; i < MUS_BOUNCES; i++) {          /* yarn landing */
        bounce_t *b = &m->bounce[i];
        if (!b->live || step < b->to)
            continue;
        if (!(used >> b->deg & 1u) && notes < 3u) {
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
    if (m->keep[s]) {
        if (m->keep[s] <= MUS_KEEP && !(used >> m->drop[s] & 1u) && notes < 3u) {
            sound(m, EV_NOTE, m->drop[s], 64u + m->keep[s] * 8u, s);
            m->hit_t[s] = m->now;
            notes++;
        }
        if (!m->caught || m->keep[s] > MUS_KEEP)
            m->keep[s]--;
    }
    if (music_plays(m, &m->spark[s]) && notes < 3u)
        sound(m, EV_SPARK, m->spark[s].deg, m->spark[s].vel, 31u - s);
    if (!m->caught && step % 8u == 7u && m->zoom >= 10u && rnd(m) % 100u < m->zoom * 3u / 4u)
        swat(m);
}

void music_tick(music_t *m)
{
    uint32_t in16, step, late;
    if (!m->playing)
        return;
    in16 = m->now % MUS_TICKS;
    step = m->now / MUS_TICKS;
    late = step & 1u ? m->swing * 9u / 100u : 0u;        /* swing: every other sixteenth comes a little late */
    if (in16 == 0u && step % 4u == 0u)
        emit(m, EV_BEAT, 0, 0, 0);
    if (in16 == late)
        play_step(m, step);
    if (in16 == late + 12u && m->zoom > 72u) {           /* going round so fast it trips: the last note again */
        uint32_t s = step % MUS_STEPS;
        if (music_plays(m, &m->hook[s]) && pick(m, s, 21) % 100u < (m->zoom - 70u))
            sound(m, EV_NOTE, music_degree(m, s), m->hook[s].vel * 2u / 3u, s);
    }
    m->now++;
}

/* SPDX-License-Identifier: GPL-3.0-only */
#include "music.h"

const surf_t MUS_SURF[NSURF] = {{14, 226, 184, 0}, {8, 62, 112, 2}, {178, 232, 100, 3}, {84, 156, 92, 4}};
#define CEILING 34                       /* yarn stays under the title */

static const uint8_t MOOD[NMOODS][5] = {{0, 3, 5, 7, 10}, {0, 2, 3, 7, 8}, {0, 1, 5, 7, 8}};
static const int8_t BASS[NMOODS][4] = {{0, -4, 3, -2}, {0, -4, -5, 3}, {0, 1, 0, -4}};   /* semitones from the root */

static uint32_t rnd(music_t *m)
{
    m->rng ^= m->rng << 13;
    m->rng ^= m->rng >> 17;
    m->rng ^= m->rng << 5;
    return m->rng;
}

/* a choice that depends only on the seed, the place in the phrase and who asks */
static uint32_t pick(const music_t *m, uint32_t step, uint32_t who)
{
    uint32_t s = step % MUS_STEPS, h = m->seed ^ (s * 0x9E3779B1u) ^ ((uint32_t)m->salt[s] << 20) ^ (who * 0x85EBCA6Bu);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

static void emit(music_t *m, uint32_t kind, uint32_t note, uint32_t vel, uint32_t pan)
{
    mevent_t *e;
    if (m->nev >= MUS_EVENTS)
        return;
    e = &m->ev[m->nev++];
    e->kind = (uint8_t)kind;
    e->note = (uint8_t)note;
    e->vel = (uint8_t)vel;
    e->pan = (uint8_t)pan;
}

uint32_t music_note(const music_t *m, int32_t degree)
{
    int32_t n;
    if (degree < 0)
        degree = 0;
    if (degree > 20)
        degree = 20;
    n = m->root + 12 * (degree / 5) + MOOD[m->mood][degree % 5] + 12 * m->octave;
    while (n > 108)
        n -= 12;
    while (n < 24)
        n += 12;
    return (uint32_t)n;
}

int music_in_mood(const music_t *m, uint32_t note)
{
    uint32_t k, pc = (note + 120u - m->root) % 12u;
    for (k = 0; k < 5u; k++)
        if (MOOD[m->mood][k] == pc)
            return 1;
    return 0;
}

static int32_t span(uint32_t h, int32_t lo, int32_t hi) { return lo + (int32_t)(h % (uint32_t)(hi - lo + 1)); }

/* the ball leaves where it is, to land on a sixteenth */
static void launch(music_t *m, uint32_t who)
{
    static const uint8_t SLOW[8] = {4, 6, 8, 4, 3, 8, 6, 4}, MID[8] = {2, 4, 3, 4, 2, 6, 3, 2},
                         FAST[8] = {1, 2, 2, 3, 1, 2, 4, 2};
    mball_t *b = &m->ball[who];
    uint32_t step = (m->now + MUS_TICKS / 2) / MUS_TICKS, h = pick(m, step, who), len, to, end;
    int32_t sixt, top, room;
    len = m->zoom < 35u ? SLOW[h & 7u] : m->zoom < 75u ? MID[h & 7u] : FAST[h & 7u];
    h >>= 3;
    to = (h & 7u) < 3u ? SURF_FLOOR : (h & 7u) < 5u ? SURF_LEFT : (h & 7u) < 7u ? SURF_RIGHT : SURF_SILL;
    if (len < 3u && b->surf != SURF_FLOOR)       /* too short to climb: hop where it is, or fall */
        to = (h & 8u) && b->energy ? b->surf : SURF_FLOOR;
    else if (len < 3u || !b->energy)             /* (or it is worn out) */
        to = SURF_FLOOR;
    h >>= 4;
    b->x0 = b->x1;
    b->y0 = b->y1;
    b->y1 = MUS_SURF[to].y;
    if (len < 3u && to == b->surf) {             /* a hop stays near */
        int32_t x = b->x0 + span(h, -22, 22);
        b->x1 = (int16_t)(x < MUS_SURF[to].x0 ? MUS_SURF[to].x0 : x > MUS_SURF[to].x1 ? MUS_SURF[to].x1 : x);
    } else {
        b->x1 = (int16_t)span(h, MUS_SURF[to].x0, MUS_SURF[to].x1);
    }
    b->surf = (uint8_t)to;
    b->t0 = m->now;
    end = (step + len) * MUS_TICKS;
    b->dur = (uint16_t)(end - m->now);
    sixt = (int32_t)len;
    b->arc = (int16_t)(8 + 3 * sixt * sixt);     /* twice as long flies four times as high */
    top = (b->y0 + b->y1) / 2 - b->arc;
    room = (b->y0 < b->y1 ? b->y0 : b->y1) - CEILING;
    if (top < CEILING)
        b->arc = (int16_t)((b->y0 + b->y1) / 2 - CEILING);
    if (b->arc > room + 40)
        b->arc = (int16_t)(room + 40);
    if (b->energy)
        b->energy--;
}

static void sound_ball(music_t *m, uint32_t who, uint32_t vel)
{
    mball_t *b = &m->ball[who];
    uint32_t step = (m->now + MUS_TICKS / 2) / MUS_TICKS, i;
    uint32_t note = music_note(m, b->degree + MUS_SURF[b->surf].lift + b->twist);
    if (step != m->step_t) {
        m->step_t = step;
        m->step_notes = 0;
    }
    b->hit_t = m->now;
    for (i = 0; i < m->step_notes; i++)
        if (m->step_note[i] == note)
            return;                              /* two balls, one note: it would only be louder */
    if (m->step_notes >= MUS_NOTES)
        return;
    m->step_note[m->step_notes++] = (uint8_t)note;
    m->quiet = 0;
    emit(m, EV_NOTE, note, vel, (uint32_t)(b->x1 * 127 / 240));
}

static void put_ball(music_t *m, uint32_t who, uint32_t degree, int32_t x, uint32_t energy)
{
    mball_t *b = &m->ball[who];
    b->live = 1;
    b->degree = (uint8_t)degree;
    b->twist = 0;
    b->energy = (uint8_t)energy;
    b->surf = SURF_FLOOR;
    b->x0 = b->x1 = (int16_t)x;
    b->y0 = b->y1 = MUS_SURF[SURF_FLOOR].y;
    b->dur = 0;
    b->t0 = m->now;
    b->hit_t = m->now;
}

void music_seed(music_t *m, uint32_t seed)
{
    static const uint8_t SPREAD[4] = {0, 3, 6, 9};
    uint32_t i;
    m->seed = seed;
    m->rng = seed ? seed : 1u;
    for (i = 0; i < 8u; i++)
        rnd(m);
    for (i = 0; i < MUS_STEPS; i++)
        m->salt[i] = 0;
    for (i = 0; i < MUS_BALLS; i++)
        m->ball[i].live = 0;
    for (i = 0; i < 4u; i++) {                   /* four balls, low to high, on the floor */
        put_ball(m, i, SPREAD[i] + rnd(m) % 3u, 30 + (int32_t)i * 58, 4u + i);
        if (i < 3u)
            launch(m, i);
    }
    m->next = 4;
}

void music_init(music_t *m, uint32_t seed)
{
    uint8_t *p = (uint8_t *)m;
    uint32_t i;
    for (i = 0; i < sizeof *m; i++)
        p[i] = 0;
    m->root = 48;
    m->zoom = 45;
    m->playing = 1;
    m->step_t = 0xFFFFFFFFu;
    for (i = 0; i < NCATS; i++)
        m->cat_t[i] = 0u - 100000u;
    music_seed(m, seed);
}

void music_drop(music_t *m, uint32_t degree)
{
    uint32_t i, who = MUS_BALLS;
    if (degree > 15u)
        degree = 15u;
    for (i = 0; i < MUS_BALLS && who == MUS_BALLS; i++)
        if (!m->ball[i].live)
            who = i;
    if (who == MUS_BALLS) {                      /* full: the oldest goes */
        who = m->next;
        m->next = (uint8_t)((m->next + 1u) % MUS_BALLS);
    }
    put_ball(m, who, degree, 14 + (int32_t)degree * 212 / 15, 7);
    emit(m, EV_NOTE, music_note(m, (int32_t)degree), 110, (uint32_t)(m->ball[who].x1 * 127 / 240));
    m->quiet = 0;
    launch(m, who);
    m->ball[who].hit_t = m->now;
}

/* a cat bats a ball: one lying still flies off, one in the air keeps going for longer */
static void swat(music_t *m, uint32_t cat, uint32_t h, uint32_t vel)
{
    uint32_t i, n = 0, who = 0, still;
    for (still = 1; ; still = 0) {               /* one lying still first */
        for (i = 0, n = 0; i < MUS_BALLS; i++)
            if (m->ball[i].live && (!still || !m->ball[i].dur))
                n++;
        if (n || !still)
            break;
    }
    if (!n)
        return;
    n = h % n;
    for (i = 0; i < MUS_BALLS; i++)
        if (m->ball[i].live && (!still || !m->ball[i].dur) && n-- == 0u) {
            who = i;
            break;
        }
    m->cat_t[cat] = m->now;
    m->ball[who].energy = (uint8_t)(3u + (h >> 8) % 3u + m->zoom / 25u);
    m->ball[who].twist = cat == CAT_ZED ? (int8_t)((int32_t)((h >> 12) % 5u) - 2) : 0;
    if (!m->ball[who].dur) {
        sound_ball(m, who, vel);
        launch(m, who);
    }
}

void music_place(const mball_t *b, uint32_t now, int32_t *x, int32_t *y)
{
    int32_t t = (int32_t)(now - b->t0), d = b->dur;
    if (!d || t >= d) {
        *x = b->x1;
        *y = b->y1;
        return;
    }
    if (t < 0)
        t = 0;
    *x = b->x0 + (b->x1 - b->x0) * t / d;
    *y = b->y0 + (b->y1 - b->y0) * t / d - 4 * b->arc * t / d * (d - t) / d;
}

void music_tick(music_t *m)
{
    uint32_t i, step, in16, h;
    if (!m->playing)
        return;
    in16 = m->now % MUS_TICKS;
    step = m->now / MUS_TICKS;
    if (in16 == 0u) {
        uint32_t bar = step / 16u;
        if (step % 4u == 0u)
            emit(m, EV_BEAT, 0, 0, 0);
        if (step % 16u == 0u) {                  /* G: the same bass note again, or every other bar the next one */
            if (bar % 2u == 0u) {
                uint32_t c = bar / 2u % 4u;
                if (c != m->chord)
                    m->cat_t[CAT_G] = m->now;
                m->chord = (uint8_t)c;
            }
            emit(m, EV_BASS, (uint32_t)(m->root - 12 + BASS[m->mood][m->chord]), 100, 64);
            if (m->quiet < 255u)
                m->quiet++;
            if (bar && bar % 4u == 0u)           /* drift: one place in the phrase changes its mind */
                m->salt[rnd(m) % MUS_STEPS]++;
        }
        for (i = 0; i < MUS_BALLS; i++) {        /* landings */
            mball_t *b = &m->ball[i];
            uint32_t loud;
            if (!b->live || !b->dur || m->now - b->t0 < b->dur)
                continue;
            loud = 62u + (uint32_t)b->arc / 3u + (step % 4u == 0u ? 22u : step % 2u == 0u ? 8u : 0u);
            b->dur = 0;
            sound_ball(m, i, loud > 120u ? 120u : loud);
            if (b->energy)
                launch(m, i);
            else if (b->surf != SURF_FLOOR)      /* it rolls off its shelf, and lies on the floor */
                launch(m, i);
        }
        h = pick(m, step, 40);                   /* Pancake keeps the beat */
        if (m->zoom >= 5u && step % (m->zoom < 50u ? 8u : 4u) == 0u && h % 100u < 55u + m->zoom / 2u)
            swat(m, CAT_PANCAKE, h >> 8, 96);
        else if (m->zoom >= 5u && m->quiet >= 2u && step % 8u == 4u)
            swat(m, CAT_PANCAKE, h >> 8, 90);    /* never silent for long while he is up */
        h = pick(m, step, 41);                   /* Zed doesn't */
        if (m->zoom >= 35u && step % 2u == (m->zoom >= 70u ? step % 2u : 1u) && h % 100u < (m->zoom - 30u) / 2u)
            swat(m, CAT_ZED, h >> 8, 84);
    }
    m->now++;
}

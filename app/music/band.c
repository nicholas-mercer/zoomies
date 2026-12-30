/* SPDX-License-Identifier: GPL-3.0-only */
/* What the band thinks: band.h. Nothing in here makes an event or knows what a tick is. */
#include "music.h"

#define R(a, b, c, d) ((uint16_t)(0x##a << 12 | 0x##b << 8 | 0x##c << 4 | 0x##d))      /* a bar of sixteenths, the first on the left */
#define AT(mask, s) ((mask) >> (15u - (s)) & 1u)

/* ---------------------------------------------------------------- luck --- */
/* what a choice is for: no two of them share their luck */
enum { FOR_TUNE, FOR_CHILD, FOR_CHORDS, FOR_FIGURE, FOR_REG, FOR_SCENE, FOR_CHAPTER, FOR_DIMS, FOR_SLOT, FOR_GHOST, FOR_BASS, FOR_ZED, FOR_HOME, FOR_IN };

static uint32_t hash(uint32_t seed, uint32_t what, uint32_t a, uint32_t b)
{
    uint32_t h = seed ^ what * 0x9E3779B1u ^ a * 0x85EBCA6Bu ^ b * 0xC2B2AE35u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

static uint32_t roll(uint32_t *l, uint32_t n)            /* 0 .. n - 1, and on */
{
    *l ^= *l << 13;
    *l ^= *l >> 17;
    *l ^= *l << 5;
    return (*l >> 8) % n;
}
static uint32_t luck(uint32_t h) { return h | 1u; }

static int32_t within(int32_t d, int32_t lo, int32_t hi)
{
    if (d < lo)
        d = 2 * lo - d;
    if (d > hi)
        d = 2 * hi - d;
    return d < lo ? lo : d > hi ? hi : d;
}
static int32_t size(int32_t x) { return x < 0 ? -x : x; }

/* --------------------------------------------------------------- tunes --- */
/* how far apart notes start, by feel: a bar is filled with these, so a rhythm is made of a few lengths that belong together */
static const uint8_t GROUP[NFEELS][8] = {{3, 3, 2, 4, 3, 6, 2, 3}, {4, 6, 4, 8, 2, 6, 4, 3}, {1, 3, 2, 5, 3, 1, 4, 2}, {2, 4, 2, 4, 3, 6, 2, 4}};
enum { SHAPE_ARCH, SHAPE_DIP, SHAPE_RISE, SHAPE_FALL, SHAPE_PIVOT, SHAPE_STAIR, NSHAPES };

static int32_t shape_at(uint32_t shape, uint32_t i, uint32_t n, uint32_t at16, int32_t wide)
{
    switch (shape) {
    case SHAPE_ARCH: return wide - size((int32_t)at16 - 7) * wide / 7;
    case SHAPE_DIP: return size((int32_t)at16 - 8) * wide / 8 - wide / 2;
    case SHAPE_RISE: return (int32_t)(at16 * (uint32_t)wide / 13u);
    case SHAPE_FALL: return wide - (int32_t)(at16 * (uint32_t)(wide + 1) / 13u);
    case SHAPE_PIVOT: return i & 1u ? 0 : 1 + (int32_t)(i * (uint32_t)wide / (n + 1u));      /* one note stays, the other walks away from it */
    default: return wide - (int32_t)(i * 2u % 5u) - (int32_t)(i / 3u);
    }
}

static void pitches(tune_t *t, uint32_t *l)
{
    uint32_t shape = roll(l, NSHAPES), i, top = 0;
    int32_t wide = 2 + (int32_t)roll(l, 4), was = 0, before = 0;
    for (i = 0; i < t->n; i++) {
        int32_t d = shape_at(shape, i, t->n, t->note[i].at * 16u / t->span, wide), by;
        if (shape != SHAPE_PIVOT && roll(l, 3) == 0u)
            d += roll(l, 2) ? 1 : -1;
        if (i) {
            by = d - was;
            if (by > 4 || by < -4)
                d = was + (by > 0 ? 3 : -3);
            if (i > 1u && size(was - before) >= 3 && shape != SHAPE_PIVOT)       /* after a leap, back into it by a step */
                d = was + (was > before ? -1 : 1);
            if (i > 1u && d == was && was == before)
                d += roll(l, 2) ? 1 : -1;
        }
        d = within(d, -4, 7);
        t->note[i].deg = (int8_t)d;
        before = was;
        was = d;
        if (d > t->note[top].deg)
            top = i;
    }
    for (i = 0; i < t->n; i++) {         /* what matters: how it begins, its longest note, its highest, what is on a beat */
        tnote_t *n = &t->note[i];
        uint32_t next = i + 1u < t->n ? t->note[i + 1u].at : t->span;
        uint32_t len = next - n->at;
        n->len = (uint8_t)(len > 8u ? 8u : len);
        n->acc = (uint8_t)(i == 0u ? 3u : (i == top) + (len >= 4u) + (n->at % 8u == 0u));
        if (n->acc > 2u && i)
            n->acc = 2;
    }
}

static void rhythm(tune_t *t, uint32_t *l, uint32_t feel)
{
    static const uint8_t START[8] = {0, 0, 0, 0, 0, 2, 4, 3}, LONG[NFEELS] = {35, 65, 35, 50};
    uint32_t at = START[roll(l, 8)], n = 0, two = roll(l, 100) < LONG[feel], half, again;
    t->span = two ? 32u : 16u;
    again = two && roll(l, 100) < 60u;                   /* the second bar in the first one's rhythm, until it ends */
    half = t->span - (two ? 6u + roll(l, 5) : 3u + roll(l, 3));                  /* and then a breath */
    while (at < half && n < TUNE_NOTES && !(again && at >= 16u)) {
        t->note[n++].at = (uint8_t)at;
        at += GROUP[feel][roll(l, 8)];
    }
    if (again) {
        uint32_t k = n > 4u ? 4u : n, i;
        n = k;
        for (i = 0; i < k && t->note[i].at + 16u < half; i++)
            t->note[n++].at = (uint8_t)(t->note[i].at + 16u);
    }
    if (n < 3u) {                        /* too little to be anything */
        t->note[0].at = 0;
        t->note[1].at = 3;
        t->note[2].at = 8;
        n = 3;
    }
    t->n = (uint8_t)n;
}

int band_score(const tune_t *t)
{
    int32_t lo = 99, hi = -99, s = 0;
    uint32_t i, k, tops = 0, seen = 0, gaps = 0, kinds, off = 0, steps = 0, leaps = 0, cells = 0, notes = 0;
    for (i = 0; i < t->n; i++) {
        int32_t d = t->note[i].deg;
        tops = d > hi ? 1u : tops + (d == hi);
        hi = d > hi ? d : hi;
        lo = d < lo ? d : lo;
        seen |= 1u << (d + 8);
        off += t->note[i].at % 4u != 0u;
        if (i) {
            uint32_t gap = (uint32_t)(t->note[i].at - t->note[i - 1u].at);
            int32_t by = d - t->note[i - 1u].deg;
            gaps |= 1u << (gap > 15u ? 15u : gap);
            steps += size(by) <= 1;
            leaps += size(by) >= 3;
            for (k = 1; k < i; k++)      /* a turn of phrase that comes twice */
                cells += t->note[k].at - t->note[k - 1u].at == (int32_t)gap && t->note[k].deg - t->note[k - 1u].deg == by;
        }
    }
    for (kinds = 0; gaps; gaps &= gaps - 1u)
        kinds++;
    for (; seen; seen &= seen - 1u)
        notes++;
    s += notes == 3u || notes == 5u ? 3 : notes == 4u ? 4 : notes < 3u ? -5 : 0;
    s += tops == 1u ? 3 : 0;                             /* one place it is going to */
    s += hi - lo >= 2 && hi - lo <= 6 ? 2 : -4;
    s += steps * 100u >= (t->n - 1u) * 35u && steps < t->n - 1u ? 3 : -1;
    s += leaps == 1u || leaps == 2u ? 2 : leaps ? -3 : -1;
    s += kinds == 2u || kinds == 3u ? 3 : -2;
    s += off >= 1u && off * 4u <= t->n * 3u ? 3 : -2;    /* some of it against the beat, never all */
    s += cells ? 2 : 0;
    s += t->n >= 4u ? 1 : -1;
    s += t->note[t->n - 1u].len >= 4u ? 2 : -1;          /* room at the end */
    return s;
}

void band_make(tune_t *t, uint32_t l, uint32_t feel, uint32_t tries)     /* a few, and the one with most to hold on to */
{
    int best = -99;
    l = luck(l);
    while (tries--) {
        tune_t it = {0};
        int s;
        rhythm(&it, &l, feel);
        pitches(&it, &l);
        s = band_score(&it);
        if (s > best) {
            best = s;
            *t = it;
        }
    }
}
#define TRIES 8u

static uint32_t apart(const tune_t *a, const tune_t *b)  /* notes of a that b doesn't have */
{
    uint32_t i, k, n = a->n > b->n ? (uint32_t)(a->n - b->n) : (uint32_t)(b->n - a->n);
    for (i = 0; i < a->n && i < b->n; i++) {
        for (k = 0; k < b->n && !(b->note[k].at == a->note[i].at && b->note[k].deg == a->note[i].deg); k++)
            ;
        n += k == b->n;
    }
    return n;
}

/* one that takes after another: its rhythm with other notes, or its line in another rhythm, or its end first, or it upside down. So what is
 * new in a chapter has something you have heard */
static void child(tune_t *t, const tune_t *of, uint32_t l, uint32_t feel)
{
    tune_t it, best = {0};
    int most = -99;
    uint32_t i, k;
    l = luck(l);
    for (k = 0; k < TRIES / 2u; k++) {
        uint32_t how = roll(&l, 4), n;
        int s;
        it = *of;
        if (how == 0u) {
            pitches(&it, &l);
        } else if (how == 1u) {
            rhythm(&it, &l, feel);
            n = it.n;
            pitches(&it, &l);
            for (i = 0; i < n; i++)
                it.note[i].deg = of->note[i % of->n].deg;
        } else if (how == 2u) {          /* from its middle, and round */
            uint32_t from = of->n / 2u, at = of->note[from].at;
            for (i = 0; i < of->n; i++) {
                it.note[i] = of->note[(from + i) % of->n];
                it.note[i].at = (uint8_t)((it.note[i].at + of->span - at) % of->span);
            }
            it.note[0].acc = 3;
        } else {
            for (i = 0; i < of->n; i++)
                it.note[i].deg = (int8_t)within(2 * of->note[0].deg - of->note[i].deg, -4, 7);
        }
        s = band_score(&it) + (apart(&it, of) >= 2u ? 0 : -20);
        if (s > most) {
            most = s;
            best = it;
        }
    }
    *t = best;
}

int band_yours(tune_t *t, const uint32_t *step, const uint8_t *key, uint32_t n)
{
    uint32_t from, i, k = 0;
    if (n < 3u)
        return 0;
    if (n > TUNE_NOTES)
        n = TUNE_NOTES;
    from = step[0] - step[0] % 16u;      /* where in the bar you began is part of it */
    if (step[n - 1u] - from >= 32u)
        from = step[0] - step[0] % 4u;
    t->span = step[n - 1u] - from < 16u ? 16u : 32u;
    for (i = 0; i < n; i++) {
        uint32_t at = step[i] - from;
        if (at >= t->span || (k && at <= t->note[k - 1u].at))
            continue;
        t->note[k].at = (uint8_t)at;
        t->note[k].deg = (int8_t)within((int32_t)key[i] - (int32_t)key[0], -5, 9);
        k++;
    }
    t->n = (uint8_t)k;
    for (i = 0; i < k; i++) {
        uint32_t len = (i + 1u < k ? t->note[i + 1u].at : t->span) - t->note[i].at;
        t->note[i].len = (uint8_t)(len > 8u ? 8u : len);
        t->note[i].acc = i == 0u ? 3u : i + 1u == k || len >= 4u ? 2u : 1u;
    }
    return k >= 3u;
}

/* -------------------------------------------------------------- chords --- */
static const uint8_t SCALE[NMOODS][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}};
/* which note of the scale a chord stands on: home, home's shadow, two ways out, two that lean back. By mood, because what leans in one
 * doesn't in another: in SPOOKY it is the chord a semitone up, and nobody asks for a dominant */
static const uint8_t STANDS[NMOODS][6] = {{0, 2, 5, 3, 6, 4}, {0, 2, 5, 3, 4, 6}, {0, 5, 3, 2, 1, 6}, {0, 5, 3, 1, 4, 2}, {0, 5, 3, 2, 4, 1}};

static int32_t scale(uint32_t mood, int32_t d) { return SCALE[mood][(d + 70) % 7] + 12 * ((d + 70) / 7 - 10); }
int32_t band_root(uint32_t mood, uint32_t chord)
{
    int32_t d = STANDS[mood][chord % 6u];
    return scale(mood, d > 3 ? d - 7 : d);               /* the near one: down if that is closer */
}
int band_in_scale(uint32_t mood, int32_t semi)
{
    uint32_t i;
    for (i = 0; i < 7u; i++)
        if ((uint32_t)(semi + 120) % 12u == SCALE[mood][i])
            return 1;
    return 0;
}

static uint32_t mood_semi(uint32_t mood, int32_t deg) { return (uint32_t)(12 * (deg / 5) + MUS_MOOD[mood][deg % 5]); }

/* a note over a chord. 0: one of its three; 1: colour, welcome; 2: it rubs, a semitone from one of them or a tritone from the root */
static uint32_t rubs(uint32_t mood, uint32_t chord, uint32_t semi)
{
    int32_t on = STANDS[mood][chord];
    uint32_t k, how = 1;
    for (k = 0; k < 3u; k++) {
        uint32_t gap = (semi + 120u - (uint32_t)(scale(mood, on + 2 * (int32_t)k) + 12)) % 12u;
        if (gap == 0u)
            return 0;
        if (gap == 1u || gap == 11u || (gap == 6u && k == 0u))
            how = 2;
    }
    return how;
}

static int32_t fit(uint32_t mood, uint32_t chord, int32_t deg, uint32_t most)    /* the nearest that rubs no more than that */
{
    static const int8_t TRY[7] = {0, -1, 1, -2, 2, -3, 3};
    uint32_t i;
    for (i = 0; i < 7u; i++)
        if (deg + TRY[i] >= 0 && rubs(mood, chord, mood_semi(mood, deg + TRY[i])) <= most)
            return deg + TRY[i];
    return deg;
}

/* four chords, and how long each of them stays. A tune has its own (CH_HOME), one for when it is away, and each chapter may have another */
static void changes(const mind_t *m, uint32_t seed, uint8_t *chord)
{
    static const uint8_t FIRST[8] = {0, 0, 0, 0, 0, 0, 2, 1}, OUT[8] = {2, 3, 1, 2, 3, 5, 4, 1}, ON[8] = {3, 2, 4, 1, 3, 5, 2, 4}, BACK[8] = {4, 5, 4, 2, 3, 4, 5, 0};
    static const uint8_t STAY[6][BAND_BARS] = {{0, 0, 1, 1, 2, 2, 3, 3}, {0, 0, 0, 0, 1, 1, 1, 3}, {0, 1, 2, 3, 0, 1, 2, 3}, {0, 0, 0, 0, 1, 1, 2, 3}, {0, 0, 0, 1, 2, 2, 2, 3},
                                               {0, 0, 0, 0, 1, 1, 1, 1}};
    static const uint8_t HOW[NFEELS][8] = {{0, 0, 3, 4, 2, 0, 1, 3}, {0, 1, 5, 0, 3, 4, 1, 0}, {1, 5, 0, 3, 5, 4, 1, 2}, {0, 2, 0, 4, 3, 2, 0, 3}};
    uint32_t how = m->now[DIM_CHORDS], which = how == CH_AWAY ? 1u : how == CH_CHAPTER ? 2u + m->chapter : 0u, l = luck(hash(seed, FOR_CHORDS, which, 0)), b, stay;
    uint8_t c[4];
    c[0] = FIRST[which ? roll(&l, 8) : roll(&l, 7)];
    c[1] = OUT[roll(&l, 8)];
    c[2] = ON[roll(&l, 8)];
    c[3] = BACK[roll(&l, 8)];
    if (c[1] == c[0])
        c[1] = c[0] == 2u ? 3u : 2u;
    if (c[2] == c[1])
        c[2] = c[1] == 3u ? 0u : 3u;
    if (c[3] == c[2])
        c[3] = c[2] == 4u ? 5u : 4u;
    stay = HOW[m->feel][roll(&l, 8)];
    if (how == CH_TURNED)                /* the same, but the third goes somewhere else */
        c[2] = (uint8_t)(c[2] == 1u ? 5u : c[1] == 1u ? 2u : 1u);
    if (how == CH_WIDE)                  /* the same, with all the time in the world */
        stay = stay == 5u ? 1u : 5u;
    for (b = 0; b < BAND_BARS; b++)
        chord[b] = c[STAY[stay][b]];
}

/* ------------------------------------------------------------ the song --- */
static const struct { uint8_t out, live; int8_t lift; } PART[MUS_SECTIONS] = {   /* who rests, how lively it is (0..4), what that does to ZOOMIES. In the order the screen names them */
    {1u << WHO_ZED | 1u << WHO_G, 1, -6},                /* waking up */
    {1u << WHO_ZED, 2, 0},                               /* finding their feet */
    {0, 3, 8},                                           /* everybody */
    {1u << WHO_G, 1, -4},                                /* a breather */
    {0, 4, 16},                                          /* zoomies */
    {1u << WHO_PICKLES, 3, 6},                           /* just the cats */
    {1u << WHO_ZED, 0, -10},                             /* settling down */
};
#define NARCS 5u
static const uint8_t ARC[NARCS][4] = {{2, 2, 3, 4}, {2, 3, 4, 1}, {3, 1, 2, 4}, {2, 3, 3, 3}, {4, 3, 2, 0}};     /* how lively, through a chapter */

uint32_t band_out(const mind_t *m, uint32_t bed)
{
    uint32_t out = m->song ? PART[m->scene].out : 0u, up = ~bed & 15u & ~out;
    /* nobody is left alone by an arrangement: two of them at least, if two are up, and one with the tune or the bass */
    if (!(up & (up - 1u)) || !(up & (1u << WHO_PANCAKE | 1u << WHO_G)))
        out = 0;
    return out;
}
int32_t band_lift(const mind_t *m) { return m->song ? PART[m->scene].lift : 0; }

static void next_scene(mind_t *m, uint32_t seed, uint32_t slow)
{
    uint32_t h = hash(seed, FOR_SCENE, m->chapter, m->sc), s, best = 2, least = 999;
    uint32_t want = ARC[m->arc][m->sc * 4u / m->scenes], last = m->sc + 1u == m->scenes;
    for (s = 0; s < MUS_SECTIONS; s++) {
        uint32_t far = (uint32_t)size((int32_t)PART[s].live - (int32_t)want) * 4u + (h >> (3u * s) & 7u);
        far += s == m->scene ? 9u : s == m->was ? 3u : 0u;
        far += s == 0u ? 5u : s == 6u && !last ? 9u : 0u;                       /* waking up is for beginnings, mostly; settling down for ends */
        if (far < least) {
            least = far;
            best = s;
        }
    }
    if (m->boost)
        best = 4;                        /* he has just been through */
    m->boost = 0;
    m->was = m->scene;
    m->scene = (uint8_t)best;
    m->left = (uint8_t)(best == 0u || best == 3u || best == 6u ? 1u : 1u + (h >> 24) % (slow ? 2u : 3u) / 2u + (best == 2u || best == 4u ? h >> 27 & 1u : 0u));
}

static uint32_t new_chapter(mind_t *m, uint32_t seed)
{
    uint32_t h = hash(seed, FOR_CHAPTER, m->chapter, 0);
    m->sc = 0;
    m->scenes = (uint8_t)(3u + h % 4u);
    m->arc = (uint8_t)((h >> 8) % NARCS);
    return h >> 12;
}

void band_part(mind_t *m, uint32_t seed, const asked_t *a)
{
    m->song = a->song;
    m->crew = a->bed;
    m->boost |= m->drop;
    if (m->left > 1u && !m->boost) {
        m->left--;
        return;
    }
    if (++m->sc >= m->scenes) {
        m->chapter++;
        new_chapter(m, seed);
    }
    next_scene(m, seed, a->slow);
    m->drop = m->scene == 3u && (hash(seed, FOR_SCENE, m->chapter, m->sc + 50u) & 1u);
}

static uint32_t another(uint32_t h, uint32_t n, uint32_t not)            /* one of n, and not that one */
{
    uint32_t k = h % (n - 1u);
    return k + (k >= not);
}

static void turn(mind_t *m, uint32_t dim, uint32_t h)    /* one of them does something else. What, leans on the part of the song */
{
    static const uint8_t BASS[5][4] = {{G_FEW, G_PEDAL, G_PLAIN, G_FEW}, {G_PLAIN, G_FEW, G_TALK, G_PEDAL}, {G_PLAIN, G_TALK, G_WALK, G_LOCK}, {G_TALK, G_LOCK, G_WALK, G_PLAIN}, {G_LOCK, G_PLAIN, G_TALK, G_PEDAL}};
    static const uint8_t ZED[5][4] = {{ZED_BELL, ZED_HUSH, ZED_ECHO, ZED_BELL}, {ZED_ECHO, ZED_BELL, ZED_COUNTER, ZED_HUSH}, {ZED_ECHO, ZED_COUNTER, ZED_BELL, ZED_TWIN}, {ZED_LACE, ZED_ECHO, ZED_TWIN, ZED_COUNTER}, {ZED_LACE, ZED_TWIN, ZED_ECHO, ZED_LACE}};
    uint32_t live = PART[m->scene].live, was = m->now[dim], to = was;
    switch (dim) {
    case DIM_FORM: to = was < 3u ? 3u + h % (NFORMS - 3u) : another(h, NFORMS, was); break;     /* (known by now: play with it) */
    case DIM_CHORDS: to = m->lead == SUBJ_HOME && was != CH_HOME ? CH_HOME : another(h, NCHORDS, was); break;
    case DIM_BASS: to = BASS[live][h & 3u] == was ? BASS[live][(h + 1u) & 3u] : BASS[live][h & 3u]; break;
    case DIM_ZED: to = ZED[live][h & 3u] == was ? ZED[live][(h + 1u) & 3u] : ZED[live][h & 3u]; break;
    case DIM_DOG: to = another(h, NDOG, was); break;
    default: to = was ? 0u : 1u + h % 2u; break;         /* up, or down, and back */
    }
    m->now[dim] = (uint8_t)to;
    m->age[dim] = 0;
}

static void home_grows(mind_t *m, uint32_t seed, uint32_t h)
{
    tune_t was;                          /* as it was at first: always there to go back to */
    tune_t *t = &m->subj[SUBJ_HOME];
    uint32_t most = m->crew >> WHO_ZED & 1u ? 5u : 3u;
    band_make(&was, hash(seed, FOR_TUNE, SUBJ_HOME, 0), m->feel, TRIES);
    if (apart(t, &was) >= most) {
        *t = was;                        /* far enough, says Zed */
        return;
    }
    if (h % 3u) {                        /* one note that has been played another way often enough is how it goes now. Never the first */
        uint32_t i = 1u + (h >> 4) % (t->n - 1u);
        t->note[i].deg = (int8_t)within(t->note[i].deg + (h >> 9 & 1u ? 1 : -1), -4, 7);
    }
}

static void asleep(mind_t *m, const asked_t *a)          /* what a phrase needs to know of the player, written down with it */
{
    uint32_t dep = 20u + a->tangle * 6u / 10u + (a->bed >> WHO_ZED & 1u ? 20u : 0u);
    m->crew = a->bed;
    m->cheer = a->cheer;
    m->song = a->song;
    m->dep = (uint8_t)(a->tangle == 0u ? 0u : dep > 100u ? 100u : dep);
}

void band_new(mind_t *m, uint32_t seed, const asked_t *a)
{
    uint32_t h = hash(seed, FOR_CHAPTER, 0, 1), i;
    uint8_t *p = (uint8_t *)m;
    for (i = 0; i < sizeof *m; i++)
        p[i] = 0;
    m->feel = a->feel;
    band_make(&m->subj[SUBJ_HOME], hash(seed, FOR_TUNE, SUBJ_HOME, 0), a->feel, TRIES);
    if (h & 1u)
        child(&m->subj[SUBJ_OTHER], &m->subj[SUBJ_HOME], hash(seed, FOR_CHILD, 0, 0), a->feel);
    else
        band_make(&m->subj[SUBJ_OTHER], hash(seed, FOR_TUNE, SUBJ_OTHER, 0), a->feel, TRIES);
    asleep(m, a);
    new_chapter(m, seed);
    m->arc = (uint8_t)(h >> 1 & 1u);     /* the first one goes up */
    m->scene = 1;
    m->was = 0;
    m->left = 1;
    m->second = SUBJ_OTHER;
    m->now[DIM_FORM] = (uint8_t)((h >> 2) % 3u);         /* told plainly: one of the first three */
    m->now[DIM_BASS] = (uint8_t)(h >> 6 & 1u ? G_PLAIN : G_TALK);
    m->now[DIM_ZED] = (uint8_t)((h >> 7) % 4u);
    m->now[DIM_DOG] = (uint8_t)((h >> 9) % NDOG);
    m->voice[0] = 0;
    m->voice[1] = 7;
    m->voice[2] = 12;
}

void band_next(mind_t *m, uint32_t seed, uint32_t phrase, const asked_t *a)
{
    static const uint8_t WEIGH[NDIM] = {5, 3, 4, 4, 2, 2};
    uint32_t h = hash(seed, FOR_DIMS, phrase, 0), l = luck(h), i, n = 1, scene = m->scene, lead = m->lead;
    asleep(m, a);
    m->back = 0;
    m->boost |= m->drop;                 /* he came at the end of the last one: this is where they run */
    for (i = 0; i < NDIM; i++)
        m->age[i] = (uint8_t)(m->age[i] < 15u ? m->age[i] + 1u : 15u);
    m->told = (uint8_t)(m->told < 15u ? m->told + 1u : 15u);
    if (m->fresh)
        m->fresh--;
    if (m->left > 1u && !m->boost) {
        m->left--;
    } else if (m->sc + 1u < m->scenes) {
        m->sc++;
        next_scene(m, seed, a->slow);
        n = 2;
    } else {                             /* another chapter: whose is it? */
        static const uint8_t HOMING[2][4] = {{0, 50, 80, 100}, {0, 25, 40, 60}};         /* Zed minds how long it has been; without her it may be a while */
        uint32_t away, now;
        m->chapter++;
        h = new_chapter(m, seed);
        now = h % 100u;
        h = hash(seed, FOR_CHAPTER, m->chapter, 2);
        away = m->away > 3u ? 3u : m->away;
        if (m->lead == SUBJ_HOME && h % 100u < 40u)
            home_grows(m, seed, h >> 7);
        if (m->lead == SUBJ_HOME ? now < 20u : now < HOMING[a->bed >> WHO_ZED & 1u][away] || m->away >= 5u) {
            m->lead = SUBJ_HOME;
        } else if (m->subj[SUBJ_YOURS].n && now % 4u == 0u && m->lead != SUBJ_YOURS) {
            m->lead = SUBJ_YOURS;
        } else if (now % 3u == 0u && m->lead != SUBJ_OTHER) {
            m->lead = SUBJ_OTHER;
        } else {
            if (m->subj[SUBJ_NEW].n && (h >> 20) % 3u == 0u)
                m->subj[SUBJ_OTHER] = m->subj[SUBJ_NEW];                 /* the last chapter's is worth keeping: it is the partner now */
            if (h >> 24 & 1u)
                child(&m->subj[SUBJ_NEW], &m->subj[h >> 25 & 1u ? SUBJ_HOME : SUBJ_OTHER], hash(seed, FOR_CHILD, m->chapter, 0), m->feel);
            else
                band_make(&m->subj[SUBJ_NEW], hash(seed, FOR_TUNE, SUBJ_NEW, m->chapter), m->feel, TRIES);
            m->lead = SUBJ_NEW;
        }
        m->away = (uint8_t)(m->lead == SUBJ_HOME ? 0u : m->away < 15u ? m->away + 1u : 15u);
        m->second = (uint8_t)(m->lead == SUBJ_HOME ? (m->subj[SUBJ_NEW].n && (h >> 12 & 1u) ? SUBJ_NEW : SUBJ_OTHER) : (h >> 13) % 3u ? SUBJ_HOME : m->lead == SUBJ_OTHER ? SUBJ_HOME : SUBJ_OTHER);
        next_scene(m, seed, a->slow);
        m->now[DIM_FORM] = (uint8_t)(roll(&l, 3));       /* told plainly first: it has to be known before it can be played with */
        m->age[DIM_FORM] = 2;                /* (but not for long) */
        if (m->lead == SUBJ_HOME && lead != SUBJ_HOME) {
            m->back = 1;                 /* and with its own chords, so there is no mistaking it */
            m->now[DIM_CHORDS] = CH_HOME;
            m->now[DIM_REG] = 0;
            m->age[DIM_CHORDS] = m->age[DIM_REG] = 0;
            n = 1;
        } else {
            m->now[DIM_CHORDS] = m->lead == SUBJ_HOME ? CH_TURNED : h >> 16 & 1u ? CH_AWAY : CH_CHAPTER;
            m->age[DIM_CHORDS] = 0;
            n = 2;
        }
        m->told = 0;
    }
    if (m->subj[SUBJ_YOURS].n && m->fresh)
        m->second = m->lead == SUBJ_YOURS ? m->second : SUBJ_YOURS;     /* he has been wanting to try it */
    if (n == 1u && (a->zoom < 10u || a->slow) && phrase % 2u && m->scene == scene)
        n = 0;                           /* unhurried: every other phrase something changes, and it is still one thing */
    /* what has gone on longest is the likeliest to change; what has just changed won't. The rest stays, so there is always something to hold on to */
    while (n--) {
        uint32_t all = 0, at;
        for (i = 0; i < NDIM; i++)
            all += WEIGH[i] * (uint32_t)m->age[i] * m->age[i];
        if (!all)
            break;
        at = roll(&l, all);
        for (i = 0; i < NDIM - 1u && at >= WEIGH[i] * (uint32_t)m->age[i] * m->age[i]; i++)
            at -= WEIGH[i] * (uint32_t)m->age[i] * m->age[i];
        turn(m, i, hash(seed, FOR_DIMS, phrase, 1u + i));
    }
    if (m->told >= 4u) {                 /* turned this way and that for four phrases: time to hear it as it is */
        m->now[DIM_FORM] = (uint8_t)roll(&l, 3);
        m->age[DIM_FORM] = 4;                /* once, and on */
    }
    if (m->fresh == 3u && m->lead != SUBJ_YOURS) {       /* he has only just heard it: a way of telling that leaves the other one room */
        m->now[DIM_FORM] = (uint8_t)(1u + (h >> 5 & 1u));
        m->age[DIM_FORM] = 0;
    }
    if (m->now[DIM_FORM] < 3u)
        m->told = 0;
    m->drop = m->scene == 3u && !(a->bed >> WHO_PICKLES & 1u) && (hash(seed, FOR_SCENE, m->chapter, m->sc + 50u) & 1u);
}

/* ------------------------------------------------------------ a phrase --- */
enum { OP_PLAIN, OP_HEAD, OP_TWICE, OP_TURN, OP_BONES, OP_LATE, OP_FANCY, OP_REST, OP_SLOW, OP_CROSS, OP_DRUM, OP_SWAP };
enum { END_AS_IS, END_OPEN, END_HOME };
#define X(op, second, up, end) (uint8_t)(OP_##op << 4 | (second) << 3 | (up) << 2 | END_##end)
#define L X(PLAIN, 0, 0, AS_IS)
#define L_UP X(PLAIN, 0, 1, AS_IS)
#define L_ASK X(PLAIN, 0, 0, OPEN)
#define L_HOME X(PLAIN, 0, 0, HOME)
#define S X(PLAIN, 1, 0, AS_IS)
#define S_UP X(PLAIN, 1, 1, AS_IS)
#define S_HOME X(PLAIN, 1, 0, HOME)
#define O(op, up) X(op, 0, up, AS_IS)
#define HUSH X(REST, 0, 0, AS_IS)
/* how a tune is told in eight bars. The first three tell it plainly */
static const uint8_t BY_ONE[NFORMS][8] = {       /* a tune of one bar */
    {L, L, L, L_ASK, L, L, L, L_HOME},                                           /* it goes round, and one end is different */
    {L, S, L, L_ASK, L, S, L, L_HOME},                                           /* a question, and the same with an answer */
    {L, HUSH, L, S, L, HUSH, L, S_HOME},                                         /* said, and left hanging */
    {L, L_UP, O(TWICE, 1), L_ASK, L, L_UP, O(TWICE, 1), L_HOME},                 /* up a step, then only its head, quicker */
    {O(SLOW, 0), HUSH, L, L_ASK, O(SLOW, 1), HUSH, S, L_HOME},                   /* stretched over two bars, then as it was */
    {O(BONES, 0), HUSH, L, HUSH, O(BONES, 1), L, HUSH, L_HOME},                  /* hardly there */
    {L, O(TURN, 0), L, O(TURN, 1), O(HEAD, 0), O(HEAD, 1), L, L_HOME},           /* and upside down */
    {O(CROSS, 0), O(CROSS, 0), O(CROSS, 0), L_ASK, O(CROSS, 1), O(CROSS, 1), O(CROSS, 1), L_HOME},   /* three beats of it, against the four */
    {HUSH, L, HUSH, L_UP, L, S, O(TWICE, 0), L_HOME},                            /* he waits for the others first */
    {L, O(LATE, 0), L, O(FANCY, 0), S, S_UP, L, L_HOME},                         /* a little late, then dressed up */
    {O(DRUM, 0), O(DRUM, 0), L, L_ASK, O(DRUM, 0), L_UP, S, L_HOME},             /* its rhythm, before its notes */
    {S, S_UP, L, L_ASK, O(SWAP, 0), L, O(HEAD, 1), S_HOME},                      /* the other one first */
};
static const uint8_t BY_TWO[NFORMS][4] = {       /* a tune of two */
    {L, L_ASK, L, L_HOME}, {L, S, L, L_HOME}, {L, HUSH, L, S_HOME}, {L, L_UP, O(TWICE, 1), L_HOME}, {O(SLOW, 0), L_ASK, S, L_HOME}, {O(BONES, 0), HUSH, O(BONES, 1), L_HOME},
    {L, O(TURN, 0), S, L_HOME}, {O(CROSS, 0), L_ASK, O(CROSS, 1), L_HOME}, {HUSH, L, S, L_HOME}, {L, O(LATE, 0), O(FANCY, 0), L_HOME}, {O(DRUM, 0), L, O(DRUM, 1), L_HOME}, {S, L_ASK, O(SWAP, 0), S_HOME},
};
#undef L
#undef S
#undef O

static void voices(const mind_t *m, uint32_t mood, uint8_t *chord, plan_t *p)     /* three notes a chord, each to the nearest */
{
    static const uint8_t WHICH[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    int32_t v[3] = {m->voice[0], m->voice[1], m->voice[2]};
    uint32_t b, i, k;
    for (b = 0; b < BAND_BARS; b++) {
        if (!b || chord[b] != chord[b - 1u]) {
            int32_t on = STANDS[mood][chord[b]], to[3], best[3] = {0, 7, 12}, least = 9999;
            to[0] = scale(mood, on);
            to[1] = scale(mood, on + 2);
            to[2] = scale(mood, on + 4);
            if (m->now[DIM_DOG] == DOG_SEVEN && !(m->crew >> WHO_G & 1u) && rubs(mood, chord[b], (uint32_t)(scale(mood, on + 6) + 12)) < 2u)
                to[2] = scale(mood, on + 6);             /* (G has the root, so there is room for another) */
            if (m->now[DIM_DOG] == DOG_OPEN && rubs(mood, chord[b], (uint32_t)(scale(mood, on + 1) + 12)) < 2u)
                to[1] = scale(mood, on + 1);
            for (k = 0; k < 6u; k++) {
                int32_t go[3], far = 0;
                for (i = 0; i < 3u; i++) {
                    go[i] = to[WHICH[k][i]];
                    while (go[i] > v[i] + 6)
                        go[i] -= 12;
                    while (go[i] < v[i] - 6)
                        go[i] += 12;
                    go[i] += go[i] > 16 ? -12 : go[i] < -4 ? 12 : 0;     /* (always near the middle, however far they walk) */
                    far += size(go[i] - v[i]) * 2 + size(go[i] - 6) / 2;
                }
                if (go[0] == go[1] || go[0] == go[2] || go[1] == go[2])
                    far += 40;
                if (far < least) {
                    least = far;
                    best[0] = go[0], best[1] = go[1], best[2] = go[2];
                }
            }
            v[0] = best[0], v[1] = best[1], v[2] = best[2];
            if ((m->crew >> WHO_G & 1u) && band_root(mood, chord[b]) >= -4)
                v[0] = band_root(mood, chord[b]);        /* nobody has the bass: his lowest note says where we are */
        }
        for (i = 0; i < 3u; i++)
            p->voice[b][i] = (int8_t)v[i];
    }
}

void band_plan(const mind_t *m, uint32_t seed, uint32_t phrase, uint32_t mood, plan_t *p)
{
    const tune_t *lead = &m->subj[m->lead];
    uint32_t i, l = luck(hash(seed, FOR_SLOT, phrase, 0)), slots;
    p->unit = lead->span;
    slots = BAND_PHRASE / p->unit;
    for (i = 0; i < slots; i++) {
        uint32_t x = p->unit == 16u ? BY_ONE[m->now[DIM_FORM]][i] : BY_TWO[m->now[DIM_FORM]][i], op = x >> 4, end = x & 3u;
        uint32_t luck1 = roll(&l, 100), luck2 = roll(&l, 100);
        if (op != OP_PLAIN && op != OP_REST && op != OP_SLOW && op != OP_HEAD && luck1 > 35u + m->dep)
            op = OP_PLAIN;               /* (not so far from home, then) */
        if (op == OP_PLAIN && i && end == END_AS_IS && m->now[DIM_FORM] > 2u && luck1 * 4u < m->dep)
            op = OP_FANCY;
        if ((m->crew >> WHO_ZED & 1u) && end == END_HOME && luck2 < 50u)
            end = END_OPEN;              /* nobody to see that it ends properly */
        p->subj[i] = x >> 3 & 1u ? m->second : m->lead;
        p->what[i] = (uint8_t)(op << 4 | (x & 4u) | end);
    }
    changes(m, seed, p->chord);
    p->fin = m->song && m->sc + 1u == m->scenes && m->left == 1u && (m->scene == 6u || (m->scene != 3u && hash(seed, FOR_SCENE, m->chapter, 99) % 3u == 0u));
    if (p->fin)
        p->chord[7] = 0;
    voices(m, mood, p->chord, p);
    for (i = 0; i < 4u; i++)
        p->in[i] = 0;
    if (!phrase) {                       /* the very first: he begins, then one by one they are in, before it has gone round */
        p->in[WHO_G] = 1;
        p->in[WHO_ZED] = 2;
    } else if (m->sc == 0u || m->was == 3u || m->was == 5u || m->was == 0u) {
        uint32_t h = hash(seed, FOR_IN, phrase, 0);
        p->in[WHO_ZED] = (uint8_t)(h % 3u);
        if (m->was == 5u)
            p->in[WHO_PICKLES] = (uint8_t)(h >> 4 & 1u);
        else if (m->scene != 4u)
            p->in[WHO_G] = (uint8_t)((h >> 6) % 3u == 0u);
    }
}

/* ------------------------------------------------------------ two bars --- */
typedef struct { const mind_t *m; const plan_t *p; page_t *g; uint32_t seed, phrase, page, mood; int32_t high, reg; } on_t;       /* high: as asked. reg: as it is */

static void put(const on_t *o, uint32_t at, uint32_t step0, const tnote_t *n, int32_t deg, uint32_t len, uint32_t acc)
{
    static const uint8_t SWELL[BAND_BARS] = {0, 2, 3, 5, 4, 6, 8, 2}, VEL[4] = {74, 86, 98, 110};
    uint32_t bar = at / 16u, h = hash(o->seed, FOR_GHOST, o->phrase, at);
    stitch_t *t;
    if (at < step0 || at >= step0 + 32u)
        return;
    t = &o->g->tune[at - step0];
    deg = within(deg + o->reg, 1, 13);
    /* on a beat, or held, or meant, it mustn't rub. With the dog in bed the tune has to say what the chord is, so there it is one of its notes */
    if (at % 4u == 0u || len >= 3u || acc >= 2u)
        deg = fit(o->mood, o->p->chord[bar], deg, (o->m->crew >> WHO_PICKLES & 1u) && acc >= 2u ? 0u : 1u);
    t->deg = (int8_t)deg;
    t->rank = (uint8_t)(acc == 3u ? h % 4u : acc == 2u ? 6u + h % 4u : acc == 1u ? 13u + h % 5u : 20u + h % 8u);
    t->vel = (uint8_t)(VEL[acc] + SWELL[bar] + (h >> 8) % 6u);
    o->g->len[at - step0] = (uint8_t)len;
    (void)n;
}

static int32_t landing(int32_t deg, uint32_t third)      /* home (0, 5, 10) or the fifth above it, whichever is nearest */
{
    int32_t k, best = third ? 3 : 0;
    for (k = best; k <= 13; k += 5)
        if (size(k - deg) < size(best - deg))
            best = k;
    return best;
}

static int32_t room(const tune_t *t, int32_t reg)        /* as high as asked, but where all of the tune fits: folded at an edge it would be another */
{
    int32_t lo = 99, hi = -99;
    uint32_t i;
    for (i = 0; i < t->n; i++) {
        lo = t->note[i].deg < lo ? t->note[i].deg : lo;
        hi = t->note[i].deg > hi ? t->note[i].deg : hi;
    }
    return reg + lo < 2 ? 2 - lo : reg + hi > 12 ? 12 - hi : reg;
}

static void tell(on_t *o, uint32_t slot, uint32_t step0)                 /* one slot of the phrase, as notes */
{
    const plan_t *p = o->p;
    const tune_t *t = &o->m->subj[p->subj[slot]];
    uint32_t unit = p->unit, base = slot * unit, op = p->what[slot] >> 4, end = p->what[slot] & 3u, i, j, h = hash(o->seed, FOR_SLOT, o->phrase, 1u + slot);
    uint32_t rounds = t->span < unit ? 2u : 1u, last = 0, stop = unit, which = 99;
    int32_t up = p->what[slot] >> 2 & 1u ? (h & 1u ? 1 : -1) * (int32_t)(1u + (h >> 1 & 1u) * (o->m->dep > 50u)) : 0, first = t->note[0].deg, nudge = 0;
    if (op == OP_REST || !t->n)
        return;
    o->reg = room(t, o->high);
    if (op == OP_PLAIN && slot && end == END_AS_IS && (h >> 4) % 100u < o->m->dep / 2u && t->n > 2u) {
        which = 1u + (h >> 12) % (t->n - 1u);            /* Pancake: one of its notes is somewhere else this time */
        nudge = h >> 16 & 1u ? 1 : -1;
    }
    for (i = 0; i < t->n; i++)           /* (what this telling of it ends on) */
        if (t->note[i].at < (op == OP_HEAD ? unit / 2u : unit))
            last = i;
    if (p->fin && base + unit == BAND_PHRASE)
        stop = unit - 16u;               /* the last bar is for landing in */
    for (j = 0; j < rounds; j++)
        for (i = 0; i < t->n; i++) {
            const tnote_t *n = &t->note[i];
            uint32_t at = n->at + j * 16u, len = n->len, acc = n->acc;
            int32_t deg = n->deg + up;
            if (at >= unit && op != OP_SLOW)
                continue;
            switch (op) {
            case OP_HEAD: if (at >= unit / 2u) continue; break;
            case OP_TWICE:
                if (at >= unit / 2u)
                    continue;
                if (at + unit / 2u < stop)
                    put(o, base + at + unit / 2u, step0, n, deg + (up ? up : 1), len, acc);
                break;
            case OP_TURN: deg = 2 * first - n->deg + up; break;
            case OP_BONES: if (acc < 2u) continue; break;
            case OP_LATE: at += o->m->feel == FEEL_DRIVE || o->m->feel == FEEL_JAGGED ? 1u : 2u; if (at >= unit) continue; break;
            case OP_SLOW:
                if (n->at >= 16u || j)
                    continue;
                at *= 2u;
                len = len > 4u ? 8u : len * 2u;
                acc = acc < 2u ? acc + 1u : acc;
                break;
            case OP_CROSS: {
                uint32_t s;
                if (n->at >= 12u || j)
                    continue;
                for (s = 0; s < unit; s++)
                    if ((base + s) % 12u == n->at && s < stop)
                        put(o, base + s, step0, n, deg, len > 3u ? 3u : len, acc);
                continue;
            }
            case OP_DRUM: deg = i + 1u == t->n ? deg : first + up; break;
            case OP_SWAP: at = (at + unit / 2u) % unit; break;
            default: break;
            }
            if (i == which) {
                deg += nudge;
                if (base + at >= step0 && base + at < step0 + 32u)
                    o->g->bat = (uint8_t)(base + at - step0);
            }
            if (at >= stop)
                continue;
            if (i == last && (rounds == 1u || j == 1u) && end) {
                deg = landing(deg + o->reg, end == END_OPEN) - o->reg;
                len = len < 4u ? 4u : len;
                acc = 2;
            }
            put(o, base + at, step0, n, deg, len, acc);
        }
    if (op == OP_FANCY)                  /* two quick ones into its second and last notes */
        for (i = 1; i < t->n; i += t->n > 2u ? t->n - 2u : 1u)
            if (t->note[i].at > t->note[i - 1u].at + 1u && t->note[i].at < stop)
                put(o, base + t->note[i].at - 1u, step0, 0, t->note[i].deg + up + (h >> (8u + i) & 1u ? 1 : -1), 1, 1);
    if (stop < unit)
        put(o, BAND_PHRASE - 16u, step0, 0, landing(first + o->reg, 0) - o->reg, 8, 3);
}

static void ghosts(const on_t *o)        /* what comes in between when it gets lively: on the way from one note to the next, and never into a rest that is meant */
{
    stitch_t *t = o->g->tune;
    uint32_t s, k, was = 32;
    for (s = 0; s < 32u; s++) {
        uint32_t h = hash(o->seed, FOR_GHOST, o->m->chapter, 200u + s), gap = 0;
        int32_t a, b;
        if (t[s].rank != 255u) {
            was = s;
            continue;
        }
        for (k = s; k < 32u && t[k].rank == 255u; k++)
            ;
        a = was < 32u ? t[was].deg : o->reg;
        b = k < 32u ? t[k].deg : a;
        gap = k - (was < 32u ? was : 0u);
        t[s].deg = (int8_t)within((a + b) / 2 + (int32_t)(h % 3u) - 1, 1, 13);
        if (s % 4u == 0u)
            t[s].deg = (int8_t)fit(o->mood, o->p->chord[o->page * 2u + s / 16u], t[s].deg, 1);
        h = 46u + (h >> 4) % 70u + (gap >= 8u ? 40u : 0u) + (s % 2u ? 6u : 0u);
        t[s].rank = (uint8_t)(o->p->fin && o->page == 3u && s >= 16u ? 254u : h);
        t[s].vel = (uint8_t)(46u + (hash(o->seed, FOR_GHOST, 1, s) & 15u));
        o->g->len[s] = 1;
    }
    /* (they have a place, so the thread has a shape, but were not notes until now: a rank made here is never 255) */
}

static int sounding(const page_t *g, uint32_t s) { return g->tune[s].rank < 46u; }

/* G. A figure of his own for this tune, and six ways to have a conversation with it */
static uint32_t figure(const on_t *o, uint32_t bass)
{
    static const uint16_t F[NBASSES][4] = {{R(8, 0, 0, 0), R(8, 0, 2, 0), R(8, 0, 8, 0), R(8, 2, 0, 0)}, {R(2, 2, 2, 2), R(2, 2, 2, 6), R(2, 3, 2, 2), R(2, 2, 0, A)},
        {R(A, A, A, A), R(A, A, 8, A), R(B, 2, A, A), R(8, A, A, 6)}, {R(8, 1, 2, 0), R(9, 1, 2, 0), R(8, 2, 9, 0), R(8, 9, 0, 2)}};
    uint32_t own = o->m->lead == SUBJ_HOME || o->m->lead == SUBJ_OTHER ? 0u : o->m->chapter, h = hash(o->seed, FOR_FIGURE, own, bass), f = F[bass][h & 3u];
    if (bass != BASS_HOLD && h >> 4 & 1u) {              /* and one of them a sixteenth away */
        uint32_t s = 3u + (h >> 5) % 12u;
        if (AT(f, s) && !AT(f, s + 1u))
            f = (f & ~(1u << (15u - s))) | 1u << (14u - s);
    }
    return f;
}

static void low(const on_t *o, uint32_t s, int32_t semi, uint32_t vel, uint32_t len)
{
    low_t *b = &o->g->bass[s];
    b->semi = (int8_t)semi;
    b->vel = (uint8_t)vel;
    b->len = (uint8_t)(s + len > 32u ? 32u - s : len);
}

static void bass_part(const on_t *o, uint32_t bass)
{
    uint32_t how = o->m->now[DIM_BASS], bar, s, fig = figure(o, bass), few = R(8, 0, 0, 0);
    for (bar = 0; bar < 2u; bar++) {
        uint32_t b = o->page * 2u + bar, c = o->p->chord[b], next = o->p->chord[(b + 1u) % BAND_BARS], h = hash(o->seed, FOR_BASS, o->phrase, b), mask = fig, base = bar * 16u, notes = 0;
        uint32_t own = hash(o->seed, FOR_FIGURE, o->m->lead == SUBJ_HOME ? 0u : o->m->chapter, 77u + bass), moves = c != next && b != 7u;
        int32_t root = band_root(o->mood, how == G_PEDAL ? 0u : c), there = band_root(o->mood, next), deg = STANDS[o->mood][how == G_PEDAL ? 0u : c];
        int32_t fifth = scale(o->mood, deg + 4) - scale(o->mood, deg), third = scale(o->mood, deg + 2) - scale(o->mood, deg);
        if (how == G_PEDAL && rubs(o->mood, c, 0) == 2u)
            root = band_root(o->mood, c);                /* (he isn't deaf) */
        if (fifth != 7)
            fifth = 12;
        for (s = 0; s < 16u; s++)
            notes += (uint32_t)sounding(o->g, base + s);
        if (how == G_FEW) {
            mask = few;
        } else if (how == G_LOCK) {      /* with the tune: where it is strong, so is he */
            for (mask = bass == BASS_OFFBEAT ? 0u : 1u << 15, s = 1; s < 16u; s++)
                if (o->g->tune[base + s].rank < 14u && !(mask >> (16u - s) & 1u))
                    mask |= 1u << (15u - s);
            if (bass == BASS_OFFBEAT || !(mask & 0x7FFFu))
                mask |= bass == BASS_OFFBEAT ? fig : fig & 0x00FFu;
        } else if (how == G_TALK && bar && notes < 4u) {         /* the tune has left room: his turn. In the rhythm of its beginning, if that fits */
            const tune_t *t = &o->m->subj[o->m->lead];
            for (mask = 1u << 15, s = 0; s < t->n && t->note[s].at < 10u; s++)
                if (t->note[s].at + 6u < 16u && !sounding(o->g, base + t->note[s].at + 6u))
                    mask |= 1u << (9u - t->note[s].at);
        }
        if (o->p->fin && b == 7u)
            mask = few;
        for (s = 0; s < 16u; s++) {
            uint32_t to = s + 1u, k = own >> (s / 2u * 3u % 24u) & 7u, len;
            int32_t semi = root;
            if (!AT(mask, s))
                continue;
            while (to < 16u && !AT(mask, to))
                to++;
            len = to - s;
            if (s && how != G_PEDAL && how != G_FEW) {   /* the first of a bar is the chord's own; what comes after can move about in it */
                if (k == 1u || (k == 2u && how != G_PLAIN))
                    semi += fifth;
                else if (k == 3u)
                    semi += 12;
                else if ((k == 4u && how == G_TALK) || ((k == 5u || k == 6u) && (o->m->crew >> WHO_PICKLES & 1u)))
                    semi += third;       /* (no dog, no chords: he says more of them) */
            }
            if (how == G_PEDAL && s >= 8u && (own >> 20 & 1u))
                semi += 12;
            low(o, base + s, semi, s == 0u ? 110 : s % 4u == 0u ? 100 : 90, bass == BASS_HOLD || how == G_FEW ? len : bass == BASS_PULSE ? (len > 2u ? 2u : 1u) : len > 5u ? 5u : len > 2u ? len - 1u : len);
        }
        if (moves && how == G_WALK) {    /* he walks there: three quarters of the way by steps, and it is his bar */
            int32_t from = STANDS[o->mood][c], to = STANDS[o->mood][next], by;
            from = from > 3 ? from - 7 : from;
            to = to > 3 ? to - 7 : to;
            by = to > from ? 1 : -1;
            for (s = 8; s < 16u; s++)
                o->g->bass[base + s].len = 0;
            for (s = 0; s < 8u; s++)
                if (o->g->bass[base + s].len > 8u - s)
                    o->g->bass[base + s].len = (uint8_t)(8u - s);
            low(o, base + 8u, scale(o->mood, size(to - from) > 2 ? to - 2 * by : from + 4 - 7), 98, 3);
            low(o, base + 12u, scale(o->mood, to - by), 102, 3);
        } else if (moves && how != G_FEW && bass != BASS_HOLD && h % 100u < (how == G_TALK ? 45u : 18u)) {
            uint32_t near = 0;           /* now and then only a step towards it, if that doesn't rub against what is sung */
            int32_t by = there > root ? -1 : 1, want = 0, k;
            for (k = 0; k < 2 && !near; k++, by = -by) {
                int32_t d = STANDS[o->mood][next];
                want = scale(o->mood, (d > 3 ? d - 7 : d) + by);
                near = (uint32_t)(want + 120) % 12u != (uint32_t)(root + 120) % 12u;
                for (s = 14; s < 16u && near; s++)
                    if (sounding(o->g, base + s)) {
                        uint32_t gap = (mood_semi(o->mood, o->g->tune[base + s].deg) + 120u - (uint32_t)(want + 60)) % 12u;
                        near = gap != 1u && gap != 6u && gap != 11u;
                    }
            }
            if (near) {
                for (s = 0; s < 14u; s++)
                    if (o->g->bass[base + s].len > 14u - s)
                        o->g->bass[base + s].len = (uint8_t)(14u - s);
                o->g->bass[base + 15u].len = 0;
                low(o, base + 14u, want, 94, 2);
            }
        }
    }
}

/* Zed, above it all. She listens first: what she does depends on where the tune is, and where it isn't */
static void zed_part(const on_t *o)
{
    static const uint8_t LATER[4] = {3, 4, 6, 2};
    uint32_t alone = o->m->crew >> WHO_PANCAKE & 1u;     /* he is in bed: she can't leave it all to him. What he would have played she still goes by */
    uint32_t how = alone && o->m->now[DIM_ZED] == ZED_HUSH ? (uint32_t)ZED_BELL : o->m->now[DIM_ZED], s, own = hash(o->seed, FOR_ZED, o->m->chapter, how), bar;
    page_t *g = o->g;
    for (s = 0; s < 32u; s++) {
        g->spark[s].rank = 255;
        g->spark[s].deg = 11;
        g->spark[s].vel = 0;
    }
#define SHE(at, d, r, v) do { uint32_t at_ = (at); if (at_ < 32u) { g->spark[at_].deg = (int8_t)within(fit(o->mood, o->p->chord[o->page * 2u + at_ / 16u], (d), 1), 8, 17); \
    g->spark[at_].rank = (uint8_t)(r); g->spark[at_].vel = (uint8_t)(v); } } while (0)
    if (o->p->fin && o->page == 3u) {    /* she turns the light out */
        SHE(20, 15, 4, 52);
        return;
    }
    switch (how) {
    case ZED_BELL:
        for (bar = 0; bar < 2u; bar++) {
            uint32_t at = 4u + (own >> (4u * bar)) % 5u * 2u;
            while (at < 14u && sounding(g, bar * 16u + at))
                at++;
            SHE(bar * 16u + at, 10 + (int32_t)((own >> 8) % 5u) + (int32_t)bar * ((own >> 12 & 1u) ? 1 : -1), bar && o->page % 2u == 0u ? 30u : 10u, 66);
        }
        break;
    case ZED_ECHO: {
        uint32_t by = LATER[own & 3u];
        for (s = 0; s < 32u; s++)
            if (g->tune[s].rank < 20u && s + by < 32u && !sounding(g, s + by))
                SHE(s + by, g->tune[s].deg + 5, 9u + g->tune[s].rank, 58);
        break;
    }
    case ZED_LACE:
        for (s = 0; s < 32u; s++) {
            uint32_t h = own >> (s % 8u * 3u);
            if (s % 4u && !sounding(g, s) && (h & 3u))
                SHE(s, 10 + (int32_t)((s * (1u + (own >> 26 & 1u)) + (own >> 28)) % 6u), 20u + h % 8u * 7u, 46u + (s % 4u == 2u ? 8u : 0u));
        }
        break;
    case ZED_COUNTER: {                  /* a slow line, the other way from the tune */
        int32_t way = g->tune[16].deg > g->tune[0].deg ? -1 : 1, d = 12 - 2 * way + (int32_t)o->page * way / 2;
        for (s = 2; s < 32u; s += 8u, d += way) {
            uint32_t at = s;
            while (at < s + 4u && sounding(g, at))
                at++;
            SHE(at, d, s % 16u == 2u ? 11u : 17u, 60);
        }
        break;
    }
    case ZED_TWIN:                       /* she sings along, a little above, where it matters */
        for (s = 0; s < 32u; s++)
            if (g->tune[s].rank < 10u)
                SHE(s, g->tune[s].deg + (own & 1u ? 3 : 7), 14u + g->tune[s].rank, 54);
        break;
    default: break;
    }
    if (alone) {                         /* and one of hers in every two bars is there however calm it gets */
        for (s = 0; s < 32u && g->spark[s].rank == 255u; s++)
            ;
        if (s == 32u)
            SHE(s = 6, 12, 2, 60);
        g->spark[s].rank = 2;
    }
#undef SHE
}

void band_page(const mind_t *m, const plan_t *p, uint32_t seed, uint32_t phrase, uint32_t page, uint32_t mood, uint32_t bass, page_t *g)
{
    static const int8_t REG[3] = {0, 3, -3};
    on_t o = {m, p, g, seed, phrase, page, mood, 0, 0};
    uint32_t s, slot, h = hash(seed, FOR_REG, m->lead == SUBJ_HOME || m->lead == SUBJ_OTHER ? 0u : m->chapter, 0);
    o.high = 4 + (int32_t)(h % 4u) + REG[m->now[DIM_REG]];
    o.reg = room(&m->subj[m->lead], o.high);
    for (s = 0; s < 32u; s++) {
        g->tune[s].rank = 255;
        g->tune[s].deg = (int8_t)o.reg;
        g->tune[s].vel = 0;
        g->len[s] = 0;
        g->bass[s].len = g->bass[s].vel = 0;
        g->bass[s].semi = 0;
    }
    g->bat = g->fix = g->lift = 255;
    g->mood = (uint8_t)mood;
    g->style = (uint8_t)bass;
    for (slot = page * 32u / p->unit; slot < (page + 1u) * 32u / p->unit; slot++)
        tell(&o, slot, page * 32u);
    if (m->cheer & 2u && page == 1u && !p->fin)          /* he is happy, and it shows: a skip into the middle */
        for (s = 27; s < 31u; s += 2u)
            if (g->tune[s].rank == 255u)
                put(&o, page * 32u + s, page * 32u, 0, (int32_t)(s / 2u % 3u), 1, 1);
    for (s = 1; s < 32u && m->back && !page; s++)
        if (g->fix == 255u && sounding(g, s))
            g->fix = (uint8_t)s;
    ghosts(&o);
    for (s = 31; s < 32u; s--) {         /* a note lasts until the next one, at most */
        uint32_t k = s + 1u;
        while (k < 32u && !sounding(g, k))
            k++;
        if (sounding(g, s) && g->len[s] > k - s && k < 32u)
            g->len[s] = (uint8_t)(k - s);
    }
    bass_part(&o, bass % NBASSES);
    zed_part(&o);
    if (m->now[DIM_DOG] == DOG_BREATHE && page % 2u && !p->fin)
        g->lift = 24;
}

/* ---------------------------------------------------------- as bytes --- */
void band_pack(const mind_t *m, uint8_t *to)
{
    uint32_t i, k;
    for (i = 0; i < MIND_BYTES; i++)
        to[i] = 0;
    for (i = 0; i < NSUBJ; i++) {
        const tune_t *t = &m->subj[i];
        uint8_t *p = to + i * 17u;
        p[0] = (uint8_t)(t->n | (t->span == 32u ? 16u : 0u));
        for (k = 0; k < t->n; k++) {
            p[1u + 2u * k] = (uint8_t)(t->note[k].at | t->note[k].acc << 5);
            p[2u + 2u * k] = (uint8_t)((t->note[k].deg + 6) | (t->note[k].len - 1) << 4);
        }
    }
    for (i = 0; i < NDIM; i++)
        to[68u + i] = (uint8_t)(m->now[i] | m->age[i] << 4);
    to[74] = (uint8_t)(m->lead | m->second << 2 | m->song << 4 | m->boost << 5 | m->back << 6 | m->drop << 7);
    to[75] = (uint8_t)(m->scene | m->left << 3);
    to[76] = (uint8_t)(m->sc | m->scenes << 4);
    to[77] = (uint8_t)(m->arc | m->was << 3);
    to[78] = (uint8_t)(m->away | m->fresh << 4);
    to[79] = m->dep;
    to[80] = (uint8_t)(m->crew | m->told << 4);
    to[81] = m->cheer;
    for (i = 0; i < 3u; i++)
        to[82u + i] = (uint8_t)(m->voice[i] + 32);
    to[85] = (uint8_t)m->chapter;
    to[86] = (uint8_t)(m->chapter >> 8);
    to[87] = m->feel;
}

int band_unpack(const uint8_t *p, mind_t *m)             /* bounds, all of them: whatever comes out of here can be played */
{
    static const uint8_t MANY[NDIM] = {NFORMS, NCHORDS, NG, NZED, NDOG, 3};
    uint32_t i, k, odd = 0;
    for (i = 0; i < NSUBJ; i++) {
        tune_t *t = &m->subj[i];
        const uint8_t *q = p + i * 17u;
        t->n = q[0] & 15u;
        t->span = q[0] & 16u ? 32u : 16u;
        odd |= q[0] >> 5;
        if (t->n > TUNE_NOTES)
            return 0;
        for (k = 0; k < TUNE_NOTES; k++) {
            tnote_t *n = &t->note[k];
            uint32_t a = q[1u + 2u * k], b = q[2u + 2u * k];
            if (k >= t->n) {
                odd |= a | b;
                n->at = n->len = n->acc = 0;
                n->deg = 0;
                continue;
            }
            n->at = a & 31u;
            n->acc = a >> 5 & 3u;
            n->deg = (int8_t)((int32_t)(b & 15u) - 6);
            n->len = (uint8_t)((b >> 4) + 1u);
            odd |= (a >> 7) | (n->at >= t->span) | (k && n->at <= t->note[k - 1u].at) | (n->len > 8u);
        }
    }
    for (i = 0; i < NDIM; i++) {
        m->now[i] = p[68u + i] & 15u;
        m->age[i] = p[68u + i] >> 4;
        odd |= m->now[i] >= MANY[i];
    }
    m->lead = p[74] & 3u;
    m->second = p[74] >> 2 & 3u;
    m->song = p[74] >> 4 & 1u;
    m->boost = p[74] >> 5 & 1u;
    m->back = p[74] >> 6 & 1u;
    m->drop = p[74] >> 7;
    m->scene = p[75] & 7u;
    m->left = p[75] >> 3;
    m->sc = p[76] & 15u;
    m->scenes = p[76] >> 4;
    m->arc = p[77] & 7u;
    m->was = p[77] >> 3;
    m->away = p[78] & 15u;
    m->fresh = p[78] >> 4;
    m->dep = p[79];
    m->crew = p[80] & 15u;
    m->told = p[80] >> 4;
    m->cheer = p[81];
    for (i = 0; i < 3u; i++) {
        m->voice[i] = (int8_t)((int32_t)p[82u + i] - 32);
        odd |= m->voice[i] < -12 || m->voice[i] > 24;
    }
    m->chapter = (uint16_t)(p[85] | p[86] << 8);
    m->feel = p[87];
    odd |= m->feel >= NFEELS;
    for (i = 88; i < MIND_BYTES; i++)
        odd |= p[i];
    odd |= m->scene >= MUS_SECTIONS || m->was >= MUS_SECTIONS || !m->left || m->left > 4u || !m->scenes || m->scenes > 6u || m->sc >= m->scenes || m->arc >= NARCS || m->dep > 100u;
    odd |= m->subj[SUBJ_HOME].n < 3u || m->subj[SUBJ_OTHER].n < 3u || !m->subj[m->lead].n || !m->subj[m->second].n;
    return !odd;
}

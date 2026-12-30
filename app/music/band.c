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

static uint32_t pick(uint32_t mask, uint32_t h, uint32_t not)            /* one of the bits, and not that one, unless there is no other */
{
    uint32_t left = mask & ~(1u << not), n = 0, i;
    if (!left)
        return not;
    for (i = left; i; i &= i - 1u)
        n++;
    for (n = h % n; n; n--)
        left &= left - 1u;
    for (i = 0; !(left >> i & 1u); i++)
        ;
    return i;
}

static uint32_t roll(uint32_t *l, uint32_t n)            /* 0 .. n - 1, and on */
{
    *l ^= *l << 13;
    *l ^= *l >> 17;
    *l ^= *l << 5;
    return (*l >> 8) % n;
}
static uint32_t luck(uint32_t h) { return h | 1u; }

/* PRESETS keeps the seed. Until every vibe had a manner of its own, those with the same feel then played the same tune, and all of them had the same evening */
static uint32_t of_its_own(uint32_t seed, uint32_t which) { return which < NFEELS ? seed : seed ^ which * 0x9E3779B1u; }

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
enum { SHAPE_ARCH, SHAPE_DIP, SHAPE_RISE, SHAPE_FALL, SHAPE_PIVOT, SHAPE_STAIR };
#include "manners.h"

static const manner_t *manner(uint32_t which) { return &MANNER[which < MANNERS ? which : 0u]; }
static uint32_t plainly(const manner_t *how, uint32_t *l)                /* one of the first three ways to tell it: those it has */
{
    static const uint8_t MANY[8] = {3, 1, 1, 2, 1, 2, 2, 3};
    uint32_t k = roll(l, MANY[how->tell & 7u]), i;
    for (i = 0; i < 3u; i++)
        if ((!(how->tell & 7u) || how->tell >> i & 1u) && !k--)
            break;
    return i < 3u ? i : 0u;
}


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

static void pitches(tune_t *t, uint32_t *l, const manner_t *how)
{
    uint32_t shape = how->shape[roll(l, 6)], i, top = 0;
    int32_t wide = how->wide[0] + (int32_t)roll(l, how->wide[1]), was = 0, before = 0;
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
        if (i && how->stuck && roll(l, 100) < how->stuck)
            d = was;                     /* that one again */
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

static void rhythm(tune_t *t, uint32_t *l, const manner_t *how)
{
    static const uint8_t START[8] = {0, 0, 0, 0, 0, 2, 4, 3};
    uint32_t at = START[roll(l, 8)], n = 0, two = roll(l, 100) < how->two, half, again;
    t->span = two ? 32u : 16u;
    again = two && roll(l, 100) < 60u;                   /* the second bar in the first one's rhythm, until it ends */
    half = t->span - (two ? how->rest[0] + roll(l, how->rest[1]) : how->rest[2] + roll(l, how->rest[3]));                  /* and then a breath */
    while (at < half && n < TUNE_NOTES && !(again && at >= 16u)) {
        t->note[n++].at = (uint8_t)at;
        at += how->gap[roll(l, 8)];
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

static int taste(const tune_t *t, const manner_t *how)   /* the score, but where a manner means something it isn't held against it */
{
    uint32_t i, seen = 0, n = 0;
    if (how->stuck) {
        for (i = 0; i < t->n; i++)
            seen |= 1u << (t->note[i].deg + 8);
        for (; seen; seen &= seen - 1u)
            n++;
    }
    return band_score(t) + (n == 2u ? 7 : 0);            /* two notes are enough for a thought that won't go away. One isn't */
}

void band_make(tune_t *t, uint32_t l, uint32_t feel, uint32_t tries)     /* a few, and the one with most to hold on to */
{
    const manner_t *how = manner(feel);
    int best = -99;
    l = luck(l);
    while (tries--) {
        tune_t it = {0};
        int s;
        rhythm(&it, &l, how);
        pitches(&it, &l, how);
        s = taste(&it, how);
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
    const manner_t *mine = manner(feel);
    tune_t it, best = {0};
    int most = -99;
    uint32_t i, k;
    l = luck(l);
    for (k = 0; k < TRIES / 2u; k++) {
        uint32_t how = roll(&l, 4), n;
        int s;
        it = *of;
        if (how == 0u) {
            pitches(&it, &l, mine);
        } else if (how == 1u) {
            rhythm(&it, &l, mine);
            n = it.n;
            pitches(&it, &l, mine);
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
        s = taste(&it, mine) + (apart(&it, of) >= 2u ? 0 : -20);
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
    stay = manner(m->feel)->stay[roll(&l, 8)];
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
int32_t band_lift(const mind_t *m) { return m->song ? PART[m->scene].lift * (int32_t)manner(m->feel)->lift / 100 : 0; }

static void next_scene(mind_t *m, uint32_t seed)
{
    const manner_t *how = manner(m->feel);
    uint32_t h = hash(seed, FOR_SCENE, m->chapter, m->sc), s, best = 2, least = 999;
    uint32_t want = ARC[m->arc][m->sc * 4u / m->scenes], last = m->sc + 1u == m->scenes;
    want = want < how->calm ? how->calm : want > how->lively ? how->lively : want;
    for (s = 0; s < MUS_SECTIONS; s++) {
        uint32_t far = (uint32_t)size((int32_t)PART[s].live - (int32_t)want) * 4u + (h >> (3u * s) & 7u);
        far += s == m->scene ? 9u : s == m->was ? 3u : 0u;
        far += s == 0u ? 5u : s == 6u && !last ? 9u : 0u;                       /* waking up is for beginnings, mostly; settling down for ends */
        far += PART[s].live < how->calm || PART[s].live > how->lively ? 40u : 0u;       /* a calm vibe has no such part, and a lively one never settles */
        if (far < least) {
            least = far;
            best = s;
        }
    }
    if (m->boost)
        best = how->lively > 3u ? 4 : how->lively > 2u ? 2 : 1;          /* he has just been through */
    m->boost = 0;
    m->was = m->scene;
    m->scene = (uint8_t)best;
    m->left = (uint8_t)(best == 0u || best == 3u || best == 6u ? 1u : 1u + (h >> 24) % (how->slow ? 2u : 3u) / 2u + (best == 2u || best == 4u ? h >> 27 & 1u : 0u));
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
    seed = of_its_own(seed, m->feel);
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
    next_scene(m, seed);
    m->drop = m->scene == 3u && manner(m->feel)->drops && (hash(seed, FOR_SCENE, m->chapter, m->sc + 50u) & 1u);
}

static uint32_t another(uint32_t h, uint32_t n, uint32_t not)            /* one of n, and not that one */
{
    uint32_t k = h % (n - 1u);
    return k + (k >= not);
}

static void turn(mind_t *m, uint32_t dim, uint32_t h)    /* one of them does something else. What, leans on the part of the song */
{
    const manner_t *how = manner(m->feel);
    const uint8_t *g = how->g[PART[m->scene].live], *z = how->z[PART[m->scene].live];
    uint32_t was = m->now[dim], to = was;
    switch (dim) {
    case DIM_FORM: to = pick(was < 3u ? how->tell & ~7u : how->tell, h, was); break;     /* (known by now: play with it) */
    case DIM_CHORDS: to = m->lead == SUBJ_HOME && was != CH_HOME ? CH_HOME : another(h, NCHORDS, was); break;
    case DIM_BASS: to = g[h & 3u] == was ? g[(h + 1u) & 3u] : g[h & 3u]; break;
    case DIM_ZED: to = z[h & 3u] == was ? z[(h + 1u) & 3u] : z[h & 3u]; break;
    case DIM_DOG: to = pick(how->dog, h, was); break;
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
    uint32_t h = hash(seed = of_its_own(seed, a->feel), FOR_CHAPTER, 0, 1), i;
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
    if (m->feel >= NFEELS) {             /* the first four began the same way whoever they were. A vibe has its own people from the first bar */
        const manner_t *how = manner(m->feel);
        m->now[DIM_BASS] = how->g[2][0];       /* (the first of each row is what it is known by) */
        m->now[DIM_ZED] = how->z[2][0];
        m->now[DIM_DOG] = (uint8_t)pick(how->dog, h >> 12, 31);
        m->now[DIM_FORM] = how->tell & T_ROUND ? 0u : 1u;                /* and no holes before anybody knows it */
        m->scene = how->opens;
    }
}

void band_next(mind_t *m, uint32_t seed, uint32_t phrase, const asked_t *a)
{
    static const uint8_t WEIGH[NDIM] = {5, 3, 4, 4, 2, 2};
    uint32_t h = hash(seed = of_its_own(seed, m->feel), FOR_DIMS, phrase, 0), l = luck(h), i, n = 1, scene = m->scene, lead = m->lead;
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
        next_scene(m, seed);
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
        next_scene(m, seed);
        m->now[DIM_FORM] = (uint8_t)plainly(manner(m->feel), &l);     /* told plainly first: it has to be known before it can be played with */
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
    if (n == 1u && (a->zoom < 10u || manner(m->feel)->slow) && phrase % 2u && m->scene == scene)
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
        m->now[DIM_FORM] = (uint8_t)plainly(manner(m->feel), &l);
        m->age[DIM_FORM] = 4;                /* once, and on */
    }
    if (m->fresh == 3u && m->lead != SUBJ_YOURS) {       /* he has only just heard it: a way of telling that leaves the other one room */
        m->now[DIM_FORM] = (uint8_t)(1u + (h >> 5 & 1u));
        m->age[DIM_FORM] = 0;
    }
    if (m->now[DIM_FORM] < 3u)
        m->told = 0;
    m->drop = m->scene == 3u && manner(m->feel)->drops && !(a->bed >> WHO_PICKLES & 1u) && (hash(seed, FOR_SCENE, m->chapter, m->sc + 50u) & 1u);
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
    int32_t v[3] = {m->voice[0], m->voice[1], m->voice[2]}, mid = manner(m->feel)->mid;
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
                    go[i] += go[i] > mid + 10 ? -12 : go[i] < mid - 10 ? 12 : 0;     /* (always near the middle, however far they walk) */
                    far += size(go[i] - v[i]) * 2 + size(go[i] - mid) / 2;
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
    uint32_t i, l = luck(hash(seed = of_its_own(seed, m->feel), FOR_SLOT, phrase, 0)), slots;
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
        p->in[WHO_G] = manner(m->feel)->in[0];
        p->in[WHO_ZED] = manner(m->feel)->in[1];
        p->in[WHO_PICKLES] = manner(m->feel)->in[2];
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
typedef struct { const mind_t *m; const plan_t *p; page_t *g; uint32_t seed, phrase, page, mood; int32_t high, reg; const manner_t *how; uint32_t style; } on_t;  /* high: as asked. reg: as it is. how: the manner it is played in */

static void put(const on_t *o, uint32_t at, uint32_t step0, const tnote_t *n, int32_t deg, uint32_t len, uint32_t acc)
{
    static const uint8_t SWELL[BAND_BARS] = {0, 2, 3, 5, 4, 6, 8, 2}, VEL[4] = {74, 86, 98, 110};
    uint32_t bar = at / 16u, h = hash(o->seed, FOR_GHOST, o->phrase, at);
    stitch_t *t;
    int32_t v;
    if (at < step0 || at >= step0 + 32u)
        return;
    t = &o->g->tune[at - step0];
    deg = within(deg + o->reg, 1, 13);
    /* on a beat, or held, or meant, it mustn't rub. With the dog in bed the tune has to say what the chord is, so there it is one of its notes */
    if (at % 4u == 0u || len >= 3u || acc >= 2u)
        deg = fit(o->mood, o->p->chord[bar], deg, (o->m->crew >> WHO_PICKLES & 1u) && acc >= 2u ? 0u : 1u);
    t->deg = (int8_t)deg;
    t->rank = (uint8_t)(acc == 3u ? h % 4u : acc == 2u ? 6u + h % 4u : acc == 1u ? 13u + h % 5u : 20u + h % 8u);
    v = 92 + ((int32_t)(VEL[acc] + SWELL[bar]) - 92) * (int32_t)o->how->accent / 100 + (int32_t)((h >> 8) % 6u);
    t->vel = (uint8_t)(v < 40 ? 40 : v > 127 ? 127 : v);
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

static int32_t lowest(const tune_t *t)
{
    int32_t lo = 99;
    uint32_t i;
    for (i = 0; i < t->n; i++)
        lo = t->note[i].deg < lo ? t->note[i].deg : lo;
    return lo;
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
    o->reg = o->how->front && !(o->m->crew >> WHO_G & 1u) ? 5 - lowest(t) + (o->m->now[DIM_REG] == 1u ? 2 : 0) : room(t, o->high);       /* (G's: from the low root up) */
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
            case OP_LATE: at += manner(o->m->feel)->late; if (at >= unit) continue; break;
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
        h += o->how->ghost;
        t[s].rank = (uint8_t)(o->p->fin && o->page == 3u && s >= 16u ? 254u : h > 254u ? 254u : h);
        t[s].vel = (uint8_t)(46u + (hash(o->seed, FOR_GHOST, 1, s) & 15u));
        o->g->len[s] = 1;
    }
    /* (they have a place, so the thread has a shape, but were not notes until now: a rank made here is never 255) */
}

static int sounding(const page_t *g, uint32_t s) { return g->tune[s].rank < 46u; }

static uint32_t kind(uint32_t style) { return style < NBASSES ? style : manner(style)->kind; }
uint32_t band_held(uint32_t style) { return kind(style) == BASS_HOLD; }
uint32_t band_front(uint32_t style) { return manner(style)->front; }
uint32_t band_whole(uint32_t style) { return manner(style)->whole; }
uint32_t band_comp(uint32_t style, uint32_t dog, uint32_t *len)
{
    const manner_t *how = manner(style);
    *len = how->comp_len;
    return style < NBASSES ? 0u : how->comp[dog & 1u];
}
uint32_t band_ticks(uint32_t style, uint32_t who, uint32_t len)
{
    const manner_t *how = manner(style);
    if (style < NBASSES)
        return who == WHO_PANCAKE ? len * 21u : 0u;
    return who == WHO_ZED ? how->touch_z : len * 24u * (who == WHO_G ? (how->slur && len >= 3u ? how->slur : how->touch_g) : how->touch) / 100u;
}

/* G. A figure of his own for this tune, and six ways to have a conversation with it */
static uint32_t figure(const on_t *o, uint32_t bass, uint32_t which)
{
    static const uint16_t F[NBASSES][4] = {{R(8, 0, 0, 0), R(8, 0, 2, 0), R(8, 0, 8, 0), R(8, 2, 0, 0)}, {R(2, 2, 2, 2), R(2, 2, 2, 6), R(2, 3, 2, 2), R(2, 2, 0, A)},
        {R(A, A, A, A), R(A, A, 8, A), R(B, 2, A, A), R(8, A, A, 6)}, {R(8, 1, 2, 0), R(9, 1, 2, 0), R(8, 2, 9, 0), R(8, 9, 0, 2)}};
    uint32_t own = o->m->lead == SUBJ_HOME || o->m->lead == SUBJ_OTHER ? 0u : o->m->chapter, h = hash(o->seed, FOR_FIGURE, own, bass), f = bass < NBASSES ? F[bass][h & 3u] : o->how->fig[(h + which) & 3u];
    if (kind(bass) != BASS_HOLD && !(bass >= NBASSES && o->how->oom) && h >> 4 & 1u) {              /* and one of them a sixteenth away */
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
    uint32_t how = o->m->now[DIM_BASS], bar, s, first, fig = figure(o, bass, 0), other = figure(o, bass, 1), few = R(8, 0, 0, 0), is = kind(bass), oom = bass >= NBASSES && o->how->oom;
    for (bar = 0; bar < 2u; bar++) {
        uint32_t b = o->page * 2u + bar, c = o->p->chord[b], next = o->p->chord[(b + 1u) % BAND_BARS], h = hash(o->seed, FOR_BASS, o->phrase, b), mask = bar && o->how->pair && bass >= NBASSES ? other : fig, base = bar * 16u, notes = 0;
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
            for (mask = is == BASS_OFFBEAT ? 0u : 1u << 15, s = 1; s < 16u; s++)
                if (o->g->tune[base + s].rank < 14u && !(mask >> (16u - s) & 1u))
                    mask |= 1u << (15u - s);
            if (is == BASS_OFFBEAT || !(mask & 0x7FFFu))
                mask |= is == BASS_OFFBEAT ? fig : fig & 0x00FFu;
        } else if (how == G_TALK && bar && notes < 4u) {         /* the tune has left room: his turn. In the rhythm of its beginning, if that fits */
            const tune_t *t = &o->m->subj[o->m->lead];
            for (mask = 1u << 15, s = 0; s < t->n && t->note[s].at < 10u; s++)
                if (t->note[s].at + 6u < 16u && !sounding(o->g, base + t->note[s].at + 6u))
                    mask |= 1u << (9u - t->note[s].at);
        }
        else if (how == G_ROLL)          /* his figure, and it goes somewhere: a push in every other bar, a run up into the fifth, and a breath before it all starts again */
            mask = b == 7u ? (fig & 0xFF00u) | 0x0003u : fig | (b % 2u ? 0x0100u : 0u) | (b == 3u ? 0x0003u : 0u);
        if (o->p->fin && b == 7u)
            mask = few;
        for (s = 0, first = bass >= NBASSES ? 99u : 0u; s < 16u; s++) {          /* (first: the one that has to say what the chord is) */
            uint32_t to = s + 1u, k = own >> (s / 2u * 3u % 24u) & 7u, len;
            int32_t semi = root;
            if (!AT(mask, s))
                continue;
            first = first == 99u ? s : first;
            while (to < 16u && !AT(mask, to))
                to++;
            len = to - s;
            if (how == G_ROLL) {
                semi += s >= 14u && (mask & 3u) == 3u ? 12 : s == 7u && !AT(fig, 7u) ? fifth : 0;
            } else if (oom && s >= 8u && how != G_PEDAL && how != G_TALK) {
                semi += fifth - 12;      /* pah's on the fifth, below */
            } else if (s != first && how != G_PEDAL && how != G_FEW) {   /* the first of a bar is the chord's own; what comes after can move about in it */
                if (k == 1u || (k == 2u && how != G_PLAIN))
                    semi += fifth;
                else if (k == 3u)
                    semi += 12;
                else if ((k == 4u && how == G_TALK) || ((k == 5u || k == 6u) && (o->m->crew >> WHO_PICKLES & 1u)))
                    semi += third;       /* (no dog, no chords: he says more of them) */
            }
            if (how == G_PEDAL && s >= 8u && (own >> 20 & 1u))
                semi += 12;
            low(o, base + s, semi, s == 0u ? 110 : s % 4u == 0u ? 100 : 90, is == BASS_HOLD || how == G_FEW ? len : is == BASS_PULSE ? (len > 2u ? 2u : 1u) : len > 5u ? 5u : len > 2u ? len - 1u : len);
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
        } else if (moves && how != G_FEW && is != BASS_HOLD && h % 100u < (how == G_TALK ? 45u : 18u)) {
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

/* The longest quiet in these two bars, theirs and ours: where an answer goes. -> its first step, 32 if there is none so long */
static uint32_t quiet(const page_t *g, uint32_t least, uint32_t *len)
{
    uint32_t s, k, busy = 0, at = 32, run = 0;
    for (s = 0; s < 32u; s++) {
        uint32_t n = sounding(g, s) ? g->len[s] : 0u;
        if (g->led && g->bass[s].len > n)
            n = g->bass[s].len;
        for (k = 0; k < (n > 3u ? 3u : n) && s + k < 32u; k++)       /* (a long one is only being held after that) */
            busy |= 1u << (s + k);
    }
    for (*len = least - 1u, s = 0; s < 32u; s++) {
        run = busy >> s & 1u ? 0u : run + 1u;
        if (run > *len) {
            *len = run;
            at = s + 1u - run;
        }
    }
    return at;
}

/* The tune is G's. What tell() wrote down for Pancake goes an octave and more below, around the key's low root (a retelling dips under it now and then);
 * music.c plays it as it is, if the manner says .whole. The mode is how he feels about it. Then Pancake, small and high, says its beginning back to him where he leaves room */
static void g_leads(on_t *o)
{
    page_t *g = o->g;
    uint32_t how = o->m->now[DIM_BASS], s, k, h = hash(o->seed, FOR_BASS, o->phrase, 40u + o->page), last = 0, len;
    const tune_t *t = &o->m->subj[o->m->lead];
    for (s = 0; s < 32u; s++) {
        uint32_t rank = g->tune[s].rank, n = g->len[s];
        int32_t semi = (int32_t)mood_semi(o->mood, g->tune[s].deg) - 12;
        if (rank >= 46u || (how == G_FEW && rank >= 13u))
            continue;
        for (k = s + 1u; k < 32u && !(g->tune[k].rank < (how == G_FEW ? 13u : 46u)); k++)
            ;
        n = how == G_FEW ? n + 4u : n;
        n = n > k - s ? k - s : n;
        low(o, s, semi, g->tune[s].vel, n);
        if ((how == G_TALK || how == G_LOCK) && n >= 4u) {                               /* a knock, and then the long one: twice the weight, and it moves */
            low(o, s, semi, g->tune[s].vel, 2);
            low(o, s + (n >= 6u ? 3u : 2u), semi, 96, n - (n >= 6u ? 3u : 2u));
        }
        if (how == G_LOCK && s % 4u == 0u && s && !g->bass[s - 1u].len && rank < 13u) {          /* he trips into the strong ones */
            for (k = 0; k + 1u < s; k++)
                if (k + g->bass[k].len >= s)
                    g->bass[k].len = (uint8_t)(s - 1u - k);
            low(o, s - 1u, semi, 78, 1);
        }
        last = s + n;
    }
    for (s = 0; s < 32u && last && how != G_FEW; s += how == G_LOCK ? 16u : 32u) {               /* and the one has weight, whether the tune begins there or not */
        for (k = s; k < 32u && !g->bass[k].len; k++)
            ;
        if (k != s && k < 32u && k - s > 1u)
            low(o, s, band_root(o->mood, o->p->chord[o->page * 2u + s / 16u]), 104, k - s > 4u ? 4u : k - s);
    }
    g->led = 1;
    s = (last + 1u) & ~1u;
    if ((how == G_PEDAL || how == G_ROLL) && s < 27u && !(o->p->fin && o->page == 3u))           /* and has the last word himself: the bottom drops out */
        low(o, s + 2u, band_root(o->mood, o->p->chord[o->page * 2u + (s + 2u) / 16u]), 118, 30u - s);
    for (s = 0; s < 32u; s++) {
        g->tune[s].rank = 255;
        g->len[s] = 0;
    }
    if ((h % 4u == 0u && last) || (o->p->fin && o->page == 3u))
        return;                          /* (now and then nobody dares) */
    s = quiet(g, 4, &len);
    if (s >= 32u)
        return;
    for (k = 0; k < t->n && k < 3u; k++) {
        uint32_t at = s + 1u + t->note[k].at - t->note[0].at;
        if (at < 32u && at < s + len)
            put(o, o->page * 32u + at, o->page * 32u, 0, t->note[k].deg - t->note[0].deg + 5 + (h >> 8 & 1u ? 0 : (int32_t)k), 2, k ? 1 : 2);
    }
}

/* Zed, above it all. She listens first: what she does depends on where the tune is, and where it isn't */
static void zed_part(const on_t *o)
{
    static const uint8_t LATER[4] = {3, 4, 6, 2};
    uint32_t alone = o->m->crew >> WHO_PANCAKE & 1u;     /* he is in bed: she can't leave it all to him. What he would have played she still goes by */
    uint32_t how = alone && o->m->now[DIM_ZED] == ZED_HUSH ? (uint32_t)ZED_BELL : o->m->now[DIM_ZED], s, own = hash(o->seed, FOR_ZED, o->m->chapter, how), bar;
    int32_t up = o->style < NBASSES ? 0 : o->how->up;
    page_t *g = o->g;
    if (o->style >= NBASSES && how == ZED_HUSH && o->m->song && (PART[o->m->scene].out >> WHO_G & 1u))
        how = o->how->z[2][0];           /* (G is out: with her quiet too it would only be a gap) */
    for (s = 0; s < 32u; s++) {
        g->spark[s].rank = 255;
        g->spark[s].deg = 11;
        g->spark[s].vel = 0;
    }
#define SHE(at, d, r, v) do { uint32_t at_ = (at); if (at_ < 32u) { g->spark[at_].deg = (int8_t)within(fit(o->mood, o->p->chord[o->page * 2u + at_ / 16u], (d) + up, 1), 8 + (up < 0 ? up : 0), 17 + (up > 0 ? up : 0)); \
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
    case ZED_TICK: {                     /* a clock on a shelf: one note, evenly, and it doesn't care what he does */
        static const uint8_t EVERY[4] = {4, 4, 6, 8};
        uint32_t every = EVERY[own & 3u];
        for (s = own >> 2 & 2u; s < 32u; s += every)
            SHE(s, 12 + (int32_t)(own >> 5 & 1u) - (int32_t)(s / every & 1u), 8u + (s / every & 1u) * 8u, s / every & 1u ? 48 : 60);
        break;
    }
    case ZED_RUN:                        /* little ones, tumbling into the next bar */
        for (bar = 0; bar < 2u; bar++) {
            uint32_t many = 3u + (own >> (2u * bar) & 1u), k;
            int32_t from = 10 + (int32_t)((own >> 6) % 3u), way = own >> (9u + bar) & 1u ? 1 : -1;
            if (!bar && own >> 12 & 1u)
                continue;
            for (k = 0; k < many; k++)
                if (!sounding(g, bar * 16u + 16u - many + k))
                    SHE(bar * 16u + 16u - many + k, from + way * (int32_t)k + (way < 0 ? 3 : 0), 10u + 4u * k, 56u + 6u * k);
        }
        break;
    case ZED_DRIP:                       /* drops, where they fall: never twice the same, never two close together */
        for (s = 3u + hash(o->seed, FOR_ZED, o->phrase, 40u + o->page) % 9u; s < 32u; ) {
            uint32_t h = hash(o->seed, FOR_ZED, o->phrase * 4u + o->page, 80u + s);
            if (s % 4u || !sounding(g, s))
                SHE(s, 10 + (int32_t)(h % 6u), 8u + (h >> 4) % 24u, 44u + (h >> 9) % 18u);
            s += 7u + (h >> 14) % 9u;
        }
        break;
    case ZED_REPLY: {                    /* he leaves off, and she says how it began, or nearly */
        const tune_t *t = &o->m->subj[o->m->lead];
        uint32_t len, k, at = quiet(g, 3, &len), h = hash(o->seed, FOR_ZED, o->phrase, 60u + o->page);
        for (k = 0; k < t->n && k < 2u + (h & 1u); k++) {
            uint32_t by = t->note[k].at - t->note[0].at;
            if (at < 32u && by + 1u < len + 1u)
                SHE(at + by + (len > 5u), t->note[k].deg - t->note[0].deg + 10 + (int32_t)(h >> 4 & 1u) * (int32_t)k, 8u + 5u * k, 60u - 5u * k);
        }
        break;
    }
    case ZED_PLUCK: {                    /* the chord, one note at a time, in threes over the four: it pulls, and it changes when the chord does */
        static const uint8_t WHERE[2][6] = {{0, 3, 6, 9, 12, 14}, {2, 5, 8, 11, 13, 14}};
        static const int8_t UP[4][6] = {{0, 2, 4, 2, 1, 4}, {4, 2, 0, 2, 4, 5}, {0, 4, 2, 5, 2, 0}, {2, 0, 3, 2, 5, 3}};
        for (s = 0; s < 12u; s++) {
            uint32_t at = WHERE[own & 1u][s % 6u] + s / 6u * 16u;
            SHE(at, 9 + UP[own >> 3 & 3u][s % 6u], 6u + (s % 6u) * 5u + (sounding(g, at) ? 14u : 0u), 50u + (at % 4u ? 8u : 0u));
        }
        break;
    }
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
    on_t o = {m, p, g, seed = of_its_own(seed, m->feel), phrase, page, mood, 0, 0, manner(bass < NBASSES ? m->feel : bass), bass};           /* (a tune from one vibe, caught and taken to another, is played as they do there) */
    uint32_t s, slot, h = hash(seed, FOR_REG, m->lead == SUBJ_HOME || m->lead == SUBJ_OTHER ? 0u : m->chapter, 0);
    o.high = manner(m->feel)->reg[0] + (int32_t)(h % manner(m->feel)->reg[1]) + REG[m->now[DIM_REG]];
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
    g->led = 0;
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
    if (o.how->front && !(m->crew >> WHO_G & 1u) && !(m->song && (PART[m->scene].out >> WHO_G & 1u)))
        g_leads(&o);
    ghosts(&o);
    for (s = 31; s < 32u; s--) {         /* a note lasts until the next one, at most */
        uint32_t k = s + 1u;
        while (k < 32u && !sounding(g, k))
            k++;
        if (sounding(g, s) && g->len[s] > k - s && k < 32u)
            g->len[s] = (uint8_t)(k - s);
    }
    if (!g->led)
        bass_part(&o, bass < MANNERS ? bass : 0u);
    zed_part(&o);
    if (m->now[DIM_DOG] == DOG_BREATHE && !(bass >= NBASSES && o.how->comp[0]) && page % 2u && !p->fin)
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
    odd |= m->feel >= MANNERS;
    for (i = 88; i < MIND_BYTES; i++)
        odd |= p[i];
    odd |= m->scene >= MUS_SECTIONS || m->was >= MUS_SECTIONS || !m->left || m->left > 4u || !m->scenes || m->scenes > 6u || m->sc >= m->scenes || m->arc >= NARCS || m->dep > 100u;
    odd |= m->subj[SUBJ_HOME].n < 3u || m->subj[SUBJ_OTHER].n < 3u || !m->subj[m->lead].n || !m->subj[m->second].n;
    return !odd;
}

#ifdef PLAT_HOST
int32_t band_manner_wrong(void)
{
    uint32_t k, i, j;
    for (k = 0; k < MANNERS; k++) {
        const manner_t *h = &MANNER[k];
        int ok = h->two <= 100u && h->wide[0] >= 1u && h->wide[1] >= 1u && h->rest[1] && h->rest[3] && h->stuck <= 60u && h->reg[0] + h->reg[1] <= 9u && h->reg[1] && h->late <= 4u
              && (h->tell & 7u) && !(h->tell >> NFORMS) && h->opens < MUS_SECTIONS && h->in[0] <= 3u && h->in[1] <= 3u && h->in[2] <= 3u && h->calm < h->lively && h->lively <= 4u && h->lift <= 150u
              && h->dog && !(h->dog >> NDOG) && h->touch && h->slur <= 120u && h->accent <= 200u && h->comp_len <= 16u && !h->comp[0] == !h->comp_len && (h->front || !h->whole);
        for (i = 0; i < 8u; i++)
            ok = ok && h->gap[i] && h->gap[i] <= 16u && h->stay[i] < 6u;
        for (i = 0; i < 6u; i++)
            ok = ok && h->shape[i] <= SHAPE_STAIR;
        for (i = 0; i < 5u; i++)
            for (j = 0; j < 4u; j++)
                ok = ok && h->g[i][j] < NG && h->z[i][j] < NZED;
        for (i = 0; i < 4u && k >= NFEELS; i++)          /* (the first four have the vibe's BASS_*) */
            ok = ok && h->fig[i] && h->touch_g && h->touch_z;
        if (!ok)
            return (int32_t)k;
    }
    return -1;
}
#endif

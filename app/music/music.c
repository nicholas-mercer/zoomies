/* SPDX-License-Identifier: GPL-3.0-only */
#include "music.h"
#include "worlds.h"

const uint8_t MUS_MOOD[NMOODS][5] = {{0, 3, 5, 7, 10}, {0, 2, 3, 7, 8}, {0, 1, 5, 7, 8}, {0, 2, 4, 7, 9}, {0, 2, 4, 7, 11}};
static const uint8_t SCALE[NMOODS][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}};
/* where each chord stands in it, by what it does: home, and five ways of not being there. The last two want to go back */
static const uint8_t STANDS[NMOODS][6] = {{0, 2, 5, 3, 6, 4}, {0, 2, 5, 3, 4, 6}, {0, 5, 3, 2, 1, 6}, {0, 5, 3, 1, 4, 2}, {0, 5, 3, 2, 4, 1}};
#define YARN_LEN (MUS_TICKS * 5u / 4u)   /* how long a ball's note is: nobody else's is this long */
static const uint8_t HOPS[6] = {4, 3, 2, 2, 1, 1};       /* a dropped ball, coming to rest */
static const uint8_t FIRST[NPATS] = {0, 32, 48, 64}, MOST[NPATS] = {32, 16, 16, MUS_WAYS};       /* where each pattern's steps are, and how long it can be */
/* G's values, low to high, in steps of the scale from the chord's root: 2 is the root */
static const int8_t LOW[7] = {-3, -1, 0, 2, 4, 6, 7};
#define LOW_ROOT 2u
#define DOG_CELLS 16u

/* the song: seven parts of a night, round and round. How livelier, and whether it ends in the drop. Who rests is up to the tune: REST below */
#define BIT(who) (1u << (who))
static const struct { uint8_t bars; int8_t lift; uint8_t drop; } PART[MUS_SECTIONS] = {
    {4, 0, 0}, {8, 0, 0}, {8, 8, 0}, {4, 16, 1}, {8, 16, 0}, {8, 6, 0}, {4, -6, 0},
};
/* who rests in each part, for six ways of coming in: by pattern, so it is the tune that waits whoever has it. Each row's second is some of its first */
#define T BIT(PAT_TUNE)
#define S BIT(PAT_SPARK)
#define L BIT(PAT_BASS)
#define C BIT(PAT_CHORD)
static const uint8_t RESTS[6][MUS_SECTIONS] = {
    {S | L, S, 0, T | L, 0, C, S | L},           /* the tune, and chords. Then the bass */
    {T | S, S, 0, L | S, 0, C, T | S},           /* the floor first. The tune when it is ready */
    {S | C, C, 0, L, 0, S, L | C},               /* tune and bass, dry */
    {T | C, C, 0, T | C, 0, L, C},               /* sparkles over the bass */
    {L | C, L, 0, L | C, 0, C, L},               /* two of them, talking */
    {T | L, L, 0, T, 0, C, T | L},               /* chords and sparkles. It gets heavier */
};
#undef T
#undef S
#undef L
#undef C

/* ---------------------------------------------------------------- luck --- */
static uint32_t luck(uint32_t seed, uint32_t what, uint32_t where)       /* the same for the same three, always */
{
    uint32_t h = seed * 0x9E3779B1u ^ what * 0x85EBCA6Bu ^ (where + 1u) * 0xC2B2AE35u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    return h ^ h >> 15;
}
/* what it is for. A pattern's own begin at 100 times its number */
enum { L_ONSET = 1, L_LINE, L_MID, L_BUSY, L_STEP, L_NOTE, L_GHOST, L_AGAIN, L_LENGTHS, L_PACE, L_WAYS, L_WAY, L_G, L_ZED, L_DOG, L_OPENS, L_ENTERS, L_COLOUR,
       L_NIGHT, L_CHANGE, L_LEAP, L_TRIP, L_CHORDS };

static uint32_t one_of(uint32_t bits, uint32_t h)        /* one of the bits that are set, each as likely as the next */
{
    uint32_t i, n = 0;
    for (i = 0; i < 16u; i++)
        n += bits >> i & 1u;
    if (!n)
        return 0;
    n = h % n;
    for (i = 0; i < 16u; i++)
        if ((bits >> i & 1u) && !n--)
            break;
    return i;
}

static int32_t within(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#if TRIAL_PERFORM
static void perform_clear(music_t *m);
#define PLAYS(m, who) music_plays(m, who)
#else
#define perform_clear(m) ((void)0)
#define PLAYS(m, who) music_awake(m, who)
#endif
#if TRIAL_GROOVE
static void groove_clear(music_t *m);
static int groove_tap(music_t *m, uint32_t step);
static int groove_has(const music_t *m, uint32_t pat);
static void groove_low(music_t *m);
static void groove_tune(music_t *m, uint32_t *used);
static void groove_bar(music_t *m);
#define GROOVE_HAS(m, pat) groove_has(m, pat)
#else
#define groove_clear(m) ((void)0)
#define GROOVE_HAS(m, pat) 0
#endif
static const world_t *world(uint32_t which) { return &WORLD[which < NWORLDS ? which : 0u]; }

int32_t music_worlds_wrong(void)
{
    uint32_t i, k;
    for (i = 0; i < NWORLDS; i++) {
        const world_t *w = &WORLD[i];
        if (!w->onsets || w->onsets >> NONSETS || !w->lines || w->lines >> NLINES || !w->lengths || !w->g || !w->zed || w->zed >> NZED || !w->dog || w->dog >> NDOG
            || !w->pace || w->pace > 7u || !w->ways || w->ways >> MUS_WAYS || w->low > w->high || w->high > 14u || w->groove >= NGROOVES || w->tan > 60u || w->busy > 70u || w->glint < 20u || w->glint > 100u)
            return (int32_t)i;
        for (k = 0; k < NPATS; k++)
            if (w->hold[k] < 20u || w->hold[k] > 130u)
                return (int32_t)i;
    }
    return -1;
}

/* --------------------------------------------------------------- notes --- */
static int32_t scale(uint32_t mood, int32_t d) { return SCALE[mood][(d + 70) % 7] + 12 * ((d + 70) / 7 - 10); }
static int32_t root_of(uint32_t mood, uint32_t chord)
{
    int32_t d = STANDS[mood][chord % 6u];
    return scale(mood, d > 3 ? d - 7 : d);               /* the near one: down if that is closer */
}
int music_in_scale(uint32_t mood, int32_t semi)
{
    uint32_t i;
    for (i = 0; i < 7u; i++)
        if ((uint32_t)(semi + 120) % 12u == SCALE[mood][i])
            return 1;
    return 0;
}
static uint32_t semi_of(uint32_t mood, int32_t deg) { return (uint32_t)(12 * (deg / 5) + MUS_MOOD[mood][deg % 5]); }

static uint32_t rubs(uint32_t mood, uint32_t chord, uint32_t semi)       /* 0: one of the chord's; 1: colour, welcome; 2: a semitone from one of them, or a tritone from its root */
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

static int32_t fit(uint32_t mood, uint32_t chord, int32_t deg, uint32_t acc)      /* what a value becomes over this chord. The more it matters the closer it sits */
{
    static const int8_t TRY[7] = {0, -1, 1, -2, 2, -3, 3};
    uint32_t i, most = acc == 3u ? 0u : 1u;
    for (i = 0; i < 7u; i++) {
        int32_t d = deg + TRY[i];
        if (d >= 0 && d <= 24 && rubs(mood, chord, semi_of(mood, d)) <= most)
            return d;
    }
    return deg;
}

static uint32_t fold_note(int32_t n)
{
    while (n > 103)
        n -= 12;
    while (n < 28)
        n += 12;
    return (uint32_t)n;
}

uint32_t music_note(const music_t *m, int32_t degree) { return fold_note(m->root + (int32_t)semi_of(m->mood, within(degree, 0, 24)) + 12 * m->octave); }

int music_in_mood(const music_t *m, uint32_t note)
{
    uint32_t k, pc = (note + 120u - m->root) % 12u;
    for (k = 0; k < 5u; k++)
        if (MUS_MOOD[m->mood][k] == pc)
            return 1;
    return 0;
}

uint32_t music_key(const music_t *m, uint32_t note)      /* (an octave away is still that note: 16 keys are three octaves and one) */
{
    uint32_t k, best = 0, least = 999;
    int32_t lo = m->root + 12 * m->octave, n = (int32_t)note;
    while (n < lo - 1)
        n += 12;
    while (n > lo + 37)
        n -= 12;
    for (k = 0; k < 16u; k++) {
        int32_t far = lo + (int32_t)semi_of(m->mood, (int32_t)k) - n;
        far = far < 0 ? -far : far;
        if ((uint32_t)far < least)
            least = (uint32_t)far, best = k;
    }
    return best;
}

uint32_t music_bass(const music_t *m) { return (uint32_t)(m->root - 12 + root_of(m->mood, m->chord)); }
int music_awake(const music_t *m, uint32_t who) { return !((m->out | m->bed) >> who & 1u); }
uint32_t music_cheer(const music_t *m, uint32_t who) { return m->cheer >> (2u * who) & 3u; }
uint32_t music_does(const phrase_t *h, uint32_t who) { return h->led && (who == WHO_G || who == WHO_PANCAKE) ? (uint32_t)PAT_BASS - who : who; }
uint32_t music_most(uint32_t pat) { return MOST[pat % NPATS]; }

/* ------------------------------------------------------------- a premise --- */
/* the rhythm of n steps, one of nine kinds. to[]: 0 nothing, else the accent + 1 */
static void onsets(uint8_t *to, uint32_t n, uint32_t kind, uint32_t busy, uint32_t seed, uint32_t what)
{
    static const uint8_t THREES[8][6] = {{3, 3, 2}, {3, 2, 3}, {2, 3, 3}, {3, 3, 4, 2, 4}, {3, 3, 3, 3, 4}, {6, 4, 6}, {3, 5}, {5, 3, 3, 5}};
    uint32_t i, k, h = luck(seed, what + L_STEP, 0), q = luck(seed, what + L_STEP, 1);
    for (i = 0; i < n; i++)
        to[i] = 0;
    switch (kind) {
    case ON_EVEN:                                        /* as evenly as they go, so in 16 they lean and in 12 they don't */
        k = (uint32_t)within((int32_t)((n * busy + 50u) / 100u) + (int32_t)(h % 3u) - 1, 2, (int32_t)n);
        for (i = 0; i < n; i++)
            if (i * k % n < k)
                to[i] = (uint8_t)(!i ? 4u : i * k / n % 2u ? 2u : 3u);
        break;
    case ON_THREES:
        for (i = 0, k = 0; i < n; i += THREES[h % 8u][k], k = k < 5u && THREES[h % 8u][k + 1u] ? k + 1u : 0u)
            to[i] = (uint8_t)(!i ? 4u : 3u);
        if (q & 1u)
            to[n - 1u - (q >> 1 & 1u)] = 2;
        break;
    case ON_RUN: {                                       /* out of the door, and then nothing for a while */
        uint32_t from = (h & 3u) * 2u % n, apart = 1u + (h >> 2 & 1u), many = 3u + (h >> 3) % 4u;
        for (i = 0; i < many; i++)
            to[(from + i * apart) % n] = (uint8_t)(!i ? 4u : i + 1u == many ? 3u : 2u);
        if (q & 1u)
            to[(from + many * apart + 3u + (q >> 1) % 4u) % n] = 3;
        break;
    }
    case ON_SPARSE:
        to[h % 4u ? 0u : 2u % n] = 4;
        to[(6u + (h >> 2) % 5u) % n] = 3;
        if (q % 3u)
            to[(12u + (q >> 4) % 3u) % n] = (uint8_t)(2u + (q >> 8) % 2u);
        break;
    case ON_OFF:                                         /* between the beats: most of the four, and one or two of those lean on into the next step, or have a friend there */
        for (i = 2; i < n; i += 4u) {
            uint32_t at = luck(seed, what + L_STEP, i), on = (at & 3u) != 0u, late = (at >> 4) % 4u == 0u && i + 1u < n;
            if (on)
                to[late ? i + 1u : i] = (uint8_t)(i % 8u == 2u ? 4u : 3u);
            if (on && !late && (at >> 8) % 4u == 0u)
                to[(i + 1u + (at >> 12 & 1u)) % n] = 2;
        }
        if (!to[2u % n] && !to[3u % n])
            to[2u % n] = 4;
        k = 4u * ((q >> 4) % 4u) % n;                    /* and once in a while one beat, any of them, to push off from */
        if (!(q >> 2 & 3u) && !to[k])
            to[k] = 3;
        break;
    case ON_PICKUP: {                                    /* it leads into a beat, and lands: mostly on the one. Then something small says so */
        static const uint8_t LEAD[6][3] = {{1, 2, 0}, {1, 2, 3}, {2, 4, 0}, {1, 3, 0}, {1, 4, 0}, {2, 3, 6}};
        uint32_t land = (h >> 8) % 5u < 3u ? 0u : 4u * (1u + (h >> 12) % 3u) % n, says = (land + 3u + (h >> 4) % 6u) % n;
        for (i = 0; i < 3u && LEAD[h % 6u][i]; i++)
            to[(land + 2u * n - LEAD[h % 6u][i]) % n] = (uint8_t)(i & 1u ? 3u : 2u);
        to[says] = 3;
        if (q & 1u)
            to[(says + 2u + (q >> 1 & 1u)) % n] = 2;
        to[land] = 4;
        break;
    }
    case ON_CALL:                                        /* half of it says something, and the other half listens */
        for (i = 0; i < (n + 1u) / 2u; i++)
            if (!i || luck(seed, what + L_STEP, 4u + i) % 100u < busy + (i & 1u ? 0u : 25u))
                to[i] = (uint8_t)(!i ? 4u : i & 1u ? 2u : 3u);
        if (q & 1u)
            to[(n * 3u / 4u + (q >> 1) % 3u) % n] = 3;
        break;
    case ON_PULSE: {                                     /* all the same, and the accents go their own way */
        uint32_t every = 2u + (h >> 5) % 2u, weigh = h % 3u ? 3u : 4u;
        for (i = 0, k = 0; i < n; i += every, k++)
            to[i] = (uint8_t)(!i ? 4u : k % weigh ? 2u : 3u);
        if (k > 3u && (q & 3u))                          /* and it breathes in, mostly, once: always in the same place */
            to[every * (1u + (q >> 2) % (k - 1u))] = 0;
        break;
    }
    default: {                                           /* GALLOP: long short, long short. Two of the beats may do something else, the same two halves of the bar or not */
        uint32_t mate = (h >> 1) % 5u < 2u ? 3u : (h >> 1) % 5u < 4u ? 1u : 2u, odd = (h >> 5) % 4u, twice = h >> 7 & 1u;
        for (i = 0; i < n; i += 4u) {
            uint32_t b = i / 4u, does = b % (twice ? 2u : 4u) == odd % (twice ? 2u : 4u) ? 1u + (h >> 8) % 4u : 0u;
            if (does == 1u && b)
                continue;                                /* a hole */
            if (does != 2u || !b)
                to[i] = (uint8_t)(b ? 3u : 4u);          /* (2: only the short one) */
            if (does != 3u)
                to[(i + mate) % n] = 2;                  /* (3: only the long one) */
            if (does == 4u)
                to[(i + (mate == 2u ? 3u : 2u)) % n] = 2;        /* a stumble */
        }
        break;
    }
    }
    if ((kind == ON_EVEN || kind == ON_THREES || kind == ON_PULSE) && (q >> 16) % 5u < 3u) {     /* and what goes round evenly may begin anywhere: often not on the one */
        uint8_t was[16];
        uint32_t by = 1u + (q >> 20) % 5u;
        for (i = 0; i < n; i++)
            was[i] = to[i];
        for (i = 0; i < n; i++)
            to[(i + by) % n] = was[i];
    }
}

static int32_t line(uint32_t kind, uint32_t j, uint32_t n, uint32_t h)   /* how far from the middle the j-th of n notes is */
{
    static const int8_t WAVE[8] = {0, 1, 3, 1, 0, -2, -3, -1}, LEAPS[8] = {0, 4, 3, 2, 1, 0, -1, 1}, RIFF[4][4] = {{0, 2, 0, 3}, {0, 0, 2, -1}, {0, 3, 2, 3}, {0, -2, 1, 0}};
    static const int8_t ROUND[4][6] = {{0, 0, 1, 0, 0, 2}, {0, 1, 0, 0, -1, 0}, {0, 0, 0, 3, 0, 0}, {0, 2, 0, 2, 0, 1}};
    int32_t at = n > 1u ? (int32_t)(j * 6u / (n - 1u)) : 0;
    switch (kind) {
    case LINE_ARCH: return (at < 4 ? at : 6 - at) * (h & 1u ? 1 : -1);
    case LINE_FALL: return 3 - at;
    case LINE_RISE: return at - 3;
    case LINE_ZIG: return j & 1u ? 3 + (int32_t)(h >> 4 & 1u) : -1 + (int32_t)(j / 2u % 2u);
    case LINE_PEDAL: return ROUND[h & 3u][j % 6u];
    case LINE_LEAP: return LEAPS[j % 8u] * (h & 4u ? 1 : -1);
    case LINE_RIFF: return RIFF[h & 3u][j % (3u + (h >> 6 & 1u))];
    default: return WAVE[(j + (h & 7u)) % 8u];
    }
}

static void at_least(cell_t *c, const cell_t *tune, uint32_t n, uint32_t least, uint32_t h)      /* nobody comes with nothing: and one step of it is what holds it up */
{
    uint32_t i, has = 0;
    for (i = 0; i < n; i++)
        has += cell_on(c[i]);
    for (i = 0; i < 2u * n && has < least; i++) {        /* where the tune leaves room first; anywhere, if it leaves none */
        uint32_t s = (h + i * 5u) % n;
        if (!cell_on(c[s]) && (i >= n || !cell_on(tune[s])))
            c[s] = CELL(1u, 2u, cell_val(c[s])), has++;
    }
    for (i = 0; i < n; i++)
        if (cell_on(c[i])) {
            c[i] = CELL(1u, 3u, cell_val(c[i]));
            break;
        }
}

static uint32_t purpose(uint32_t pat, uint32_t gen) { return 100u * (pat + 1u) + 1000u * gen; }

static void make_tune(phrase_t *h, const world_t *w)
{
    uint32_t what = purpose(PAT_TUNE, h->gen[PAT_TUNE]), own = h->len[PAT_TUNE], unit = own < 16u ? own : 16u, i, j = 0, n = 0, again;
    uint32_t kind = one_of(w->onsets, luck(h->seed, what + L_ONSET, 0)), how = one_of(w->lines, luck(h->seed, what + L_LINE, 0));
    int32_t mid = w->low + (int32_t)(luck(h->seed, what + L_MID, 0) % (uint32_t)(w->high - w->low + 1));
    uint8_t on[16];
    cell_t *to = h->home;
    onsets(on, unit, kind, w->busy - 8u + luck(h->seed, what + L_BUSY, 0) % 28u, h->seed, what);
    for (i = 0; i < unit; i++)
        n += on[i] != 0;
    for (i = 0; i < unit; i++) {
        uint32_t l = luck(h->seed, what + L_NOTE, i);
        int32_t v = mid + line(how, on[i] ? j : l % (n + 1u), n, luck(h->seed, what + L_LINE, 1));
        if (on[i] && ++j == n && (l >> 20) % 5u < 2u)
            v = (mid + 2) / 5 * 5;                       /* it comes to rest on home, or on what is home over the chord */
        else if (l % 5u == 0u)
            v += l >> 8 & 1u ? 1 : -1;
        v = within(v, 0, 17);
        if (on[i])
            to[i] = CELL(1u, on[i] - 1u, (uint32_t)v);
        else                                             /* a ghost: ZOOMIES brings it in */
            to[i] = CELL(luck(h->seed, what + L_GHOST, i) % 100u < 38u, 0u, (uint32_t)v);
    }
    /* the second bar tells the first again: the same, but for how it ends; or up or down; or with a hole in it */
    again = luck(h->seed, what + L_AGAIN, 0) % 4u;
    for (; i < 32u; i++) {
        uint32_t l = luck(h->seed, what + L_AGAIN, i), in = i % unit;
        cell_t c = to[i - unit];
        int32_t v = (int32_t)cell_val(c);
        uint32_t sounds = cell_on(c);
        if (again == 1u)
            v += in >= unit / 2u ? (l & 1u ? 2 : -2) : 0;
        else if (again == 2u)
            v += luck(h->seed, what + L_AGAIN, 1) & 1u ? 1 : -1;
        else if (again == 3u && in >= unit / 4u && in < unit / 2u)
            sounds = 0;
        else if (in >= unit * 3u / 4u) {
            v += l % 3u ? (l >> 4 & 1u ? 2 : -2) : 0;
            sounds = l % 4u ? sounds : !sounds;
        }
        to[i] = CELL(sounds, cell_acc(c), (uint32_t)within(v, 0, 17));
    }
}

static void make_sparkles(phrase_t *h, const world_t *w)
{
    uint32_t what = purpose(PAT_SPARK, h->gen[PAT_SPARK]), i, n = h->len[PAT_SPARK], l = luck(h->seed, what + L_NOTE, 100);
    int32_t mid = within(w->high + (w->led ? 6 : 3) + (int32_t)(l % 3u), 8, 15);
    cell_t *to = h->home + FIRST[PAT_SPARK];
    static const uint8_t STEPS[4][5] = {{0, 2, 4, 2, 1}, {4, 2, 0, 1, 2}, {0, 4, 1, 4, 2}, {0, 0, 3, 0, 2}};
    h->zed = (uint8_t)one_of(w->zed, luck(h->seed, what + L_ZED, 0));
    for (i = 0; i < 16u; i++) {
        uint32_t o = luck(h->seed, what + L_NOTE, i), on = 0, acc = 1;
        int32_t v = mid + (int32_t)(o % 5u) - 1;
        switch (h->zed) {
        case ZED_BELL: on = i % n == (l >> 4) % n || i % n == ((l >> 4) + 5u + (l >> 9) % 4u) % n; acc = 2; break;
        case ZED_FIGURE:
            on = i % (1u + (l >> 12 & 1u)) == 0u && (o >> 8) % 5u;
            v = mid - 1 + STEPS[l >> 5 & 3u][i / (1u + (l >> 12 & 1u)) % (3u + (l >> 7) % 3u)];
            acc = i % 3u ? 1u : 2u;
            break;
        case ZED_GAPS: on = !cell_on(h->home[i]) && (i & 1u ? o >> 8 & 1u : (o >> 8) % 4u != 0u); acc = o >> 12 & 1u ? 2u : 1u; break;
        case ZED_DOUBLE: on = cell_on(h->home[i]) && cell_acc(h->home[i]) >= 2u; v = within((int32_t)cell_val(h->home[i]) + 5, 0, 19); break;
        case ZED_DRIP: on = i * (2u + l % 3u) % n < 2u + l % 3u && i < n; acc = o >> 9 & 1u ? 2u : 1u; break;
        default: on = 0; break;                          /* FOLLOW: she goes by what is in his */
        }
        on = on && (o >> 16) % 100u < w->glint;
        to[i] = CELL(on != 0u, acc, (uint32_t)within(v, 0, 19));
    }
    if (h->zed != ZED_FOLLOW)
        at_least(to, h->home, n, 1, l >> 3);
}

static void make_bass(phrase_t *h, const world_t *w)
{
    static const uint16_t OWN[4] = {0x9248u, 0x8920u, 0xA244u, 0x8488u};         /* (a bit a step, the first on the left) */
    static const uint8_t WALKS[4][4] = {{2, 3, 4, 3}, {2, 4, 6, 4}, {2, 1, 0, 1}, {2, 2, 4, 5}};
    uint32_t what = purpose(PAT_BASS, h->gen[PAT_BASS]), i, l = luck(h->seed, what + L_NOTE, 100);
    cell_t *to = h->home + FIRST[PAT_BASS];
    h->g = (uint8_t)one_of(w->g, luck(h->seed, what + L_G, 0));
    for (i = 0; i < 16u; i++) {
        uint32_t o = luck(h->seed, what + L_NOTE, i), on = 0, acc = 2, v = LOW_ROOT;
        switch (h->g) {
        case G_LOCK: on = i == 0u; v = (o & 3u) ? LOW_ROOT : 4u + (o >> 4) % 3u; break;          /* the rest of his onsets are Pancake's */
        case G_GAPS: on = i == 0u || (!cell_on(h->home[i]) && !(i & 1u) && (o >> 6) % 5u < 2u); v = (o >> 3) % 3u ? LOW_ROOT : 4u; break;
        case G_PULSE: on = i % (l & 1u ? 2u : 4u) == 0u; v = i % 8u == 6u && (l >> 3 & 1u) ? 6u : LOW_ROOT; acc = i % 4u ? 1u : 2u; break;
        case G_HOLD: on = i == 0u || (i == 10u && (l & 1u)); v = i ? 4u : LOW_ROOT; break;
        case G_OFF: on = i % 4u == 2u || (i == 15u && (l & 1u)); v = i == 14u && (l >> 2 & 1u) ? 6u : i == 15u ? 1u : LOW_ROOT; break;
        case G_OWN: on = OWN[l & 3u] >> (15u - i) & 1u; v = i ? (uint32_t)within((int32_t)LOW_ROOT + (int32_t)(o % 4u) - 1, 0, 6) : LOW_ROOT; break;
        case G_THREES: on = i % 8u == 0u || i % 8u == 3u || (i % 8u == 6u && (o & 3u)); v = i % 8u == 6u ? 4u + (l >> 5 & 1u) * 2u : LOW_ROOT; acc = i % 8u == 3u ? 1u : 2u; break;
        default: on = i % 4u == 0u || (i == 14u && (l & 4u)); v = WALKS[l >> 4 & 3u][i / 4u]; break;
        }
        acc = i ? acc : 3u;
        if (!on)
            on = (o >> 12) % 6u == 0u && h->g != G_HOLD, acc = 0;                /* his ghosts */
        if (h->led) {                                    /* the tune is his. These are what Pancake says to it: high, short, where there is room */
            on = !cell_on(h->home[i]) && (i & 1u ? 0u : (o >> 6) % 3u == 0u);
            acc = 1u + (o >> 9 & 1u);
            v = 9u + (l >> 6) % 3u + o % 4u;
        }
        to[i] = CELL(on != 0u, acc, v);
    }
    if (h->led)
        at_least(to, h->home, h->len[PAT_BASS], 2, (l >> 3) * 2u);
}

static void make_chords(phrase_t *h, const world_t *w)
{
    static const uint16_t WHERE[NDOG] = {0x8000u, 0x2222u, 0x0808u, 0x8020u, 0x8002u, 0x8080u};
    uint32_t what = purpose(PAT_CHORD, h->gen[PAT_CHORD]), i, l;
    cell_t *to = h->home + FIRST[PAT_CHORD];
    h->dog = (uint8_t)one_of(w->dog, luck(h->seed, what + L_DOG, 0));
    for (i = 0; i < DOG_CELLS; i++) {
        l = luck(h->seed, what + L_NOTE, i);
        to[i] = CELL(WHERE[h->dog] >> (15u - i) & 1u, i ? 1u + l % 2u : 2u, luck(h->seed, what + L_COLOUR, 0) % 3u);
    }
    for (i = 0; i < MUS_WAYS; i++) {                     /* home, away, and before it starts over something that wants to go home. Never the same twice running */
        l = luck(h->seed, what + L_WAY, i);
        h->away[i] = (uint8_t)(!i ? (l % 6u ? 0u : 2u) : i + 1u == h->len[PAT_CHORD] && i > 1u && (l & 1u) ? 4u + (l >> 1 & 1u) : 1u + l % 5u);
        if (i && h->away[i] == h->away[i - 1u])
            h->away[i] = (uint8_t)((h->away[i] + 1u + (l >> 8) % 4u) % 6u);
    }
}

static void make(phrase_t *h, uint32_t pat)              /* that one's first or next idea: home, and as it goes */
{
    const world_t *w = world(h->made);
    uint32_t i, n = pat == PAT_TUNE ? 32u : 16u;
    switch (pat) {
    case PAT_TUNE: make_tune(h, w); break;
    case PAT_SPARK: make_sparkles(h, w); break;
    case PAT_BASS: make_bass(h, w); break;
    default:
        make_chords(h, w);
        for (i = 0; i < MUS_WAYS; i++)
            h->way[i] = h->away[i];
        break;
    }
    for (i = 0; i < n; i++)
        h->cur[FIRST[pat] + i] = h->home[FIRST[pat] + i];
}

static uint32_t enters(const phrase_t *h) { return luck(h->seed, L_ENTERS, 0) % 6u; }

static uint32_t rests(const phrase_t *h)                 /* who has this part of the song off. Never so many that nobody is left */
{
    uint32_t pats = h->song ? RESTS[enters(h)][h->section] : 0u, out = 0, k;
    for (k = 0; k < NWHO; k++)
        out |= (pats >> music_does(h, k) & 1u) << k;
    return ((out | h->bed) & 15u) == 15u ? 0u : out;
}

static void part(phrase_t *h, uint32_t which)
{
    h->section = (uint8_t)which;
    h->left = PART[which].bars;
    h->out = (uint8_t)rests(h);
}

static void premise(phrase_t *h, uint32_t made)          /* all of it, from the seed. bed, song and cheer stay */
{
    const world_t *w = world(made);
    uint32_t i, r = one_of(w->lengths, luck(h->seed, L_LENGTHS, 0)), opens = luck(h->seed, L_OPENS, 0) % 8u;
    h->bars = 0;
    h->made = (uint8_t)made;
    h->led = w->led;
    h->mine = h->caught = h->held = h->chapter = h->cbar = 0;
    for (i = 0; i < NPATS; i++) {
        h->gen[i] = h->pos[i] = 0;
        h->tan[i] = w->tan;
        h->len[i] = i < 3u ? LENGTHS[r][i] : (uint8_t)(1u + one_of(w->ways, luck(h->seed, L_WAYS, 0)));
    }
    h->pace = (uint8_t)(1u << one_of(w->pace, luck(h->seed, L_PACE, 0)));
    if (h->len[PAT_CHORD] >= 4u && h->pace == 4u)
        h->pace = 2;                                     /* (sixteen bars before you have heard it all is too long to wait) */
    for (i = 0; i < NPATS; i++)
        make(h, i);
    part(h, h->song ? (opens < 2u ? 0u : opens < 5u ? 1u : 2u) : 2u);
}

int music_good(const phrase_t *h)
{
    uint32_t i;
    if (h->pace != 1u && h->pace != 2u && h->pace != 4u)
        return 0;
    for (i = 0; i < NPATS; i++)
        if (!h->len[i] || h->len[i] > MOST[i] || h->tan[i] > 100u || h->pos[i] >= (i == PAT_CHORD ? 1u : h->len[i]))
            return 0;
    for (i = 0; i < MUS_WAYS; i++)
        if (h->way[i] > 5u || h->away[i] > 5u)
            return 0;
    for (i = 0; i < PAT_CELLS; i++) {
        uint32_t most = i < 32u ? 24u : i < 48u ? 24u : i < 64u ? (h->led ? 24u : 6u) : 3u;
        if (cell_val(h->cur[i]) > most || cell_val(h->home[i]) > most)
            return 0;
    }
    return h->cbar < h->pace * h->len[PAT_CHORD] && h->section < MUS_SECTIONS && h->left <= 8u && h->zed < NZED && h->g < NG && h->dog < NDOG && h->led <= 1u && h->mine <= 1u
           && h->made < NWORLDS && h->caught <= 1u && h->held <= 1u && h->song <= 1u && h->bed <= 15u && h->out <= 15u && (!h->held || h->caught);
}

/* ------------------------------------------------------------- the player --- */
static void unlog(music_t *m, uint32_t other)            /* this time round is not all one thing. other: nor are those before it */
{
    m->inround = 0;
    if (!m->log)
        return;
    m->log->pass[m->log->at].whole = 0;
    if (other)
        m->log->since++;
}

static void on_our_way(music_t *m)       /* the heads, from what was written down for the start of this bar */
{
    uint32_t k, s = m->step % 16u;
    for (k = 0; k < NPATS; k++)
        m->at[k] = k == PAT_CHORD ? (uint8_t)s : (uint8_t)((m->pos[k] + s) % m->len[k]);
    m->fresh = s == 0u;
    m->again = 1;
    m->strike = 1;
}

static void forget(music_t *m)           /* what is in the air, and what you were in the middle of saying */
{
    uint32_t i;
    for (i = 0; i < MUS_BOUNCES; i++)
        m->bounce[i].live = 0;
    for (i = 0; i < MUS_STEPS; i++) {
        m->keep[i] = 0;
        m->hit_t[i] = m->now - 100000u;
    }
    for (i = 0; i < MUS_WAITS; i++)
        m->wait[i].live = 0;
    m->nheard = m->nbefore = 0;
    m->reply = m->his = m->just = 0;
    m->aired.any = 0;
    m->puts.in = m->puts.out = 0;
}

void music_top(music_t *m)
{
    uint32_t k;
    m->now = m->step = 0;
    m->charge = CHARGE_NO;
    m->surge = 0;
    m->toy_step = 0;
    m->toy_from = 0;
    for (k = 0; k < NPATS; k++)
        m->pos[k] = 0;
    m->cbar = 0;
    forget(m);
    m->out = m->held ? m->out : (uint8_t)rests(&m->ph);
    m->reply_step = 0u - 1000u;
    perform_clear(m);
    groove_clear(m);
    m->bat_t = m->fix_t = m->treat_t = m->chord_t = m->lit_t = m->slam_t = m->learn_t = m->zed_t = m->g_t = m->rang_t = 0u - 100000u;
    unlog(m, 1);
    on_our_way(m);
}

void music_seed(music_t *m, uint32_t seed)
{
    m->seed = seed;
    premise(&m->ph, m->feel);
    forget(m);
    perform_clear(m);
    groove_clear(m);
    unlog(m, 1);
    m->charge = CHARGE_NO;
    m->surge = 0;
    on_our_way(m);
}

void music_init(music_t *m, uint32_t seed)
{
    *m = (music_t){0};
    m->root = 48;
    m->zoom = 40;
    m->chaos[CH_LEASH] = 100;
    m->song = 1;
    m->playing = 1;
    m->seed = seed;
    premise(&m->ph, 0);
    music_top(m);
}

void music_take(const music_t *m, phrase_t *to) { *to = m->ph; }

void music_put(music_t *m, const phrase_t *from)
{
    m->ph = *from;
    if (!music_good(&m->ph)) {           /* (what is read is checked before it gets here: never silence, all the same) */
        m->bed &= 15u;
        m->song = m->song != 0u;
        premise(&m->ph, m->feel);
    }
    if (!m->held)
        m->out = (uint8_t)rests(&m->ph);
    forget(m);
    perform_clear(m);
    groove_clear(m);
    unlog(m, 1);
    on_our_way(m);
}

void music_catch(music_t *m, uint32_t on)
{
    uint32_t i;
    m->caught = m->held = (uint8_t)(on != 0u);
    m->nheard = m->nbefore = 0;
    m->reply = 0;
    if (on) {                            /* what you caught is what Zed keeps them to, once it is let go */
        for (i = 0; i < PAT_CELLS; i++)
            m->home[i] = m->cur[i];
        for (i = 0; i < MUS_WAYS; i++)
            m->away[i] = m->way[i];
    }
}

void music_song(music_t *m, uint32_t on)
{
    m->song = (uint8_t)(on != 0u);
    m->held = 0;
    if (m->song)
        part(&m->ph, 1);
    else
        part(&m->ph, 2);
    unlog(m, 0);
}

void music_tangle(music_t *m, uint32_t pat, uint32_t v)
{
    uint32_t k;
    v = v > 100u ? 100u : v;
    for (k = 0; k < NPATS; k++)
        if (pat == k || pat >= NPATS)
            m->tan[k] = (uint8_t)v;
}

void music_leash(music_t *m, uint32_t pat, uint32_t n)
{
    uint32_t s = m->step % 16u;
    if (pat >= NPATS)
        return;
    n = !n ? 1u : n > MOST[pat] ? MOST[pat] : n;
    if (n == m->len[pat])
        return;
    m->len[pat] = (uint8_t)n;
    if (pat == PAT_CHORD) {
        m->cbar = (uint8_t)(m->cbar % (n * m->pace));
        unlog(m, 0);
        return;
    }
    m->at[pat] = (uint8_t)(m->at[pat] % n);
    m->pos[pat] = (uint8_t)((m->at[pat] + 32u * n - (m->fresh ? 0u : s ? s : 16u)) % n);     /* as if it had always been: what is kept is where it was when the bar began */
    unlog(m, 0);
}

void music_toy(music_t *m, uint32_t toys)
{
    if (toys & ~m->toy & (TOY_STUTTER | TOY_REVERSE | TOY_FAST)) {
        m->toy_step = m->step;
        m->toy_from = m->at[PAT_TUNE];
    }
    m->toy = (uint8_t)toys;
}

void music_chord(music_t *m) { m->strike = 1; }

void music_charge(music_t *m)
{
    if (m->charge == CHARGE_NO)
        m->charge = CHARGE_ASKED;
}

void music_call(music_t *m, uint32_t who)
{
    who &= 3u;
    if (music_awake(m, who)) {
        m->bed |= (uint8_t)BIT(who);
    } else {
        m->bed &= (uint8_t)~BIT(who);
        m->out &= (uint8_t)~BIT(who);    /* called while the song has them resting: up at once */
#if TRIAL_PERFORM
        m->perf.spare |= (uint8_t)BIT(who);              /* .. and while the room has them waiting, too: a key that was pressed is not overruled */
        m->perf.rest &= (uint8_t)~BIT(who);
#endif
    }
}

/* --------------------------------------------------------------- playing --- */
static void emit(music_t *m, uint32_t kind, uint32_t note, uint32_t vel, uint32_t arg, uint32_t len)
{
    mevent_t *e;
    if (m->nev >= MUS_EVENTS)
        return;
    e = &m->ev[m->nev];
    e->kind = (uint8_t)kind;
    e->note = (uint8_t)note;
    e->vel = (uint8_t)(vel > 127u ? 127u : vel);
    e->arg = (uint8_t)arg;
    m->ev_len[m->nev++] = (uint16_t)len;
}

static uint32_t pan_of(uint32_t s) { return 24u + s % MUS_STEPS * 80u / MUS_STEPS; }

static void later(music_t *m, uint32_t due, uint32_t kind, uint32_t who, int32_t n, int32_t up, uint32_t vel, uint32_t arg, uint32_t len)
{
    uint32_t i, at = MUS_WAITS;
    for (i = 0; i < MUS_WAITS && at == MUS_WAITS; i++)
        if (!m->wait[i].live)
            at = i;
    for (i = 0; i < MUS_WAITS && at == MUS_WAITS && kind != EV_SPARK; i++)       /* full: a sparkle makes room */
        if (m->wait[i].kind == EV_SPARK)
            at = i;
    if (at == MUS_WAITS)
        return;
    m->wait[at] = (wait_t){.due = due, .len = (uint16_t)len, .n = (int8_t)n, .up = (int8_t)up, .kind = (uint8_t)kind, .who = (uint8_t)who, .vel = (uint8_t)(vel > 127u ? 127u : vel), .arg = (uint8_t)arg, .live = 1};
}

static uint32_t low(uint32_t note)       /* where G plays it */
{
    while (note < 33u)
        note += 12u;
    return note;
}

static void now_due(music_t *m)          /* what has waited long enough, in the order it was thought of */
{
    uint32_t i;
    for (i = 0; i < MUS_WAITS; i++) {
        wait_t *w = &m->wait[i];
        uint32_t note;
        if (!w->live || (int32_t)(m->now - w->due) < 0)
            continue;
        w->live = 0;
        if (w->who < NWHO && !PLAYS(m, w->who))          /* sent to bed in the meantime */
            continue;
        switch (w->kind) {
        case EV_NOTE: case EV_SPARK:
            note = fold_note((int32_t)music_note(m, w->n) + w->up);
            emit(m, w->kind, note, w->vel, w->arg, w->len);
            m->lit = (uint8_t)w->n;
            m->lit_t = m->now;
            if (w->kind == EV_SPARK)
                m->zed_t = m->now;
            break;
        case EV_BASS:
            note = (uint32_t)within((int32_t)m->root - 12 + w->n, 0, 127);
            emit(m, EV_BASS, m->led ? note : low(note), w->vel, w->arg, w->len);
            m->g_t = m->now;
            m->g_for = w->len;
            m->g_semi = w->n;
            break;
        case EV_CHORD:
            emit(m, EV_CHORD, (uint32_t)within((int32_t)m->root + w->n, 0, 127), w->vel, w->arg, w->len);
            m->pad = 1;
            break;
        case EV_LIFT:
            emit(m, EV_LIFT, 0, 0, 0, 0);
            m->pad = 0;
            break;
        case EV_SLAM:
            emit(m, EV_SLAM, music_bass(m), 120, 0, 0);
            break;
        default: emit(m, w->kind, 0, 0, w->arg, 0); break;
        }
    }
}

static uint32_t sounds_at(const music_t *m, cell_t c, uint32_t pat)      /* does ZOOMIES let it through? What holds a pattern together always does */
{
    static const uint8_t RANK[4] = {70, 40, 14, 0};
    uint32_t r = RANK[cell_acc(c)];
    return cell_on(c) && (pat == PAT_BASS && !m->led ? r / 2u + (r == 70u ? 20u : 0u) : r) < m->stir + 6u;
}

step_t music_look(const music_t *m, uint32_t pat, uint32_t s)
{
    step_t to = {0, 0, 0};
    cell_t c;
    pat %= NPATS;
    if (s >= (pat == PAT_CHORD ? DOG_CELLS : m->len[pat]))
        return to;
    if (pat == PAT_SPARK && m->zed == ZED_FOLLOW) {      /* hers is his, as many steps later as her leash is long */
        uint32_t n = m->len[PAT_TUNE];
        c = m->cur[(m->at[PAT_TUNE] + s + 64u * n - m->at[PAT_SPARK] - m->len[PAT_SPARK]) % n];
        to.on = cell_acc(c) >= 1u && sounds_at(m, c, PAT_TUNE);
        to.deg = fit(m->mood, m->chord, (int32_t)cell_val(c) + (cell_val(c) > 19u ? 0 : 5), 1);
        to.acc = 1;
        return to;
    }
    c = m->cur[FIRST[pat] + s];
    to.on = sounds_at(m, c, pat);
    to.acc = cell_acc(c);
    to.deg = pat == PAT_CHORD || (pat == PAT_BASS && !m->led) ? (int32_t)cell_val(c) : fit(m->mood, m->chord, (int32_t)cell_val(c), cell_acc(c));
    return to;
}

step_t music_beside(const music_t *m, uint32_t pat, uint32_t s)
{
    uint32_t n = m->len[pat %= NPATS], t = m->len[PAT_TUNE], from = (m->at[PAT_TUNE] + t - 1u) % t;      /* (the heads have moved on already: one back is now) */
    if (pat == PAT_SPARK && m->zed == ZED_FOLLOW) {
        cell_t c = m->cur[(s + 32u * t - n) % t];
        step_t to = {fit(m->mood, m->chord, (int32_t)cell_val(c) + (cell_val(c) > 19u ? 0 : 5), 1), 1, cell_acc(c) >= 1u && sounds_at(m, c, PAT_TUNE)};
        return to;
    }
    return music_look(m, pat, (m->at[pat] + 64u * n - 1u + s - from) % n);
}

uint32_t music_strays(const phrase_t *h)
{
    uint32_t i, n = 0;
    for (i = 0; i < PAT_CELLS; i++)
        n += h->cur[i] != h->home[i];
    for (i = 0; i < MUS_WAYS; i++)
        n += h->way[i] != h->away[i];
    return n;
}

/* TANGLE. One step, just before it sounds: the only place where a pattern changes by itself. What the knob means is all here */
static void wander(music_t *m, uint32_t pat, uint32_t s)
{
    uint32_t tan = m->tan[pat], h, i, n = 0, was = 0, cells = pat == PAT_CHORD ? DOG_CELLS : m->len[pat], acc;
    cell_t *c = &m->cur[FIRST[pat] + s], home = m->home[FIRST[pat] + s], old = *c;
    if (!tan || m->caught || m->again)
        return;
    h = luck(m->seed, 100u * (pat + 1u) + L_CHANGE, m->bars * 16u + m->step % 16u);
    if (*c != home && tan <= 60u && !(m->bed >> WHO_ZED & 1u)) {                 /* Zed puts it back exactly where it was */
        if (h % 1000u < 220u + 60u * music_cheer(m, WHO_ZED)) {
            *c = home;
            if (pat == PAT_TUNE) {
                m->fix = (uint8_t)s;
                m->fix_t = m->step * MUS_TICKS;
            }
            return;
        }
    }
    h >>= 10;
    if (h % 1000u >= 1u + tan * tan / 25u)               /* how often: 2 in 100 at a quarter, 10 at half, 40 at the end */
        return;
    acc = cell_acc(*c);
    if ((acc == 3u && tan <= 60u) || (s == 0u && tan <= 60u))
        return;                                          /* what holds it together stays */
    h = luck(m->seed, 100u * (pat + 1u) + L_CHANGE + 1000u, m->bars * 16u + m->step % 16u);
    if (tan > 50u && s && h % 100u < (tan - 50u) * 4u / 5u) {                    /* the rhythm, too: but never to nothing, nor to a wall of notes */
        for (i = 0; i < cells; i++) {
            n += cell_on(m->cur[FIRST[pat] + i]);
            was += cell_on(m->home[FIRST[pat] + i]);
        }
        if (cell_on(*c) ? n > 2u && n * 5u > was * 3u : n < cells * 3u / 4u && n * 3u < was * 5u + 3u)
            *c = CELL(!cell_on(*c), cell_on(*c) ? acc : 1u + (h >> 8 & 1u), cell_val(*c));
    } else if (!cell_on(*c)) {
        return;
    } else if ((h >> 12) % 5u == 0u && acc < 3u) {
        *c = CELL(1u, 1u + (acc < 2u), cell_val(*c));    /* leaned on, or not */
    } else {
        int32_t by = 1 + (int32_t)((h >> 16) % (1u + tan / 25u)), v = (int32_t)cell_val(*c) + (h >> 20 & 1u ? by : -by), mid = (int32_t)cell_val(home), wide = tan > 60u ? 6 : 1 + (int32_t)tan / 15;
        v = within(v, mid - wide, mid + wide);           /* (a leash of another kind: the note it was is never too far) */
        if (pat == PAT_BASS && !m->led)
            v = within(v, 0, 6);
        else if (pat == PAT_CHORD)
            v = within(v, 0, 2);
        else
            v = within(v, 0, pat == PAT_SPARK ? 19 : 17);
        *c = CELL(1u, acc, (uint32_t)v);
    }
    if (*c != old && pat == PAT_TUNE) {
        m->bat = (uint8_t)s;
        m->bat_t = m->step * MUS_TICKS;
    }
}

static void wander_off(music_t *m)       /* the chords, once a round of them: one of them becomes another, or goes home */
{
    uint32_t tan = m->tan[PAT_CHORD], n = m->len[PAT_CHORD], h = luck(m->seed, L_CHORDS, m->bars), i, k;
    if (!tan || m->caught || n < 2u)
        return;
    if (tan <= 60u && !(m->bed >> WHO_ZED & 1u) && (h & 1u))
        for (i = 0; i < n; i++)
            if (m->way[i] != m->away[i]) {
                m->way[i] = m->away[i];
                return;
            }
    if ((h >> 4) % 100u >= tan)
        return;
    k = tan <= 60u ? 1u + (h >> 12) % (n - 1u) : (h >> 12) % n;
    for (i = 0; i < 5u; i++) {
        uint32_t to = (m->way[k] + 1u + (h >> 18) + i) % 6u;
        if (to != m->way[(k + 1u) % n] && to != m->way[(k + n - 1u) % n] && to != m->way[k]) {
            m->way[k] = (uint8_t)to;
            return;
        }
    }
}

/* another night: one of them comes with something new, or goes back to what they began with. The rest go on, and yours is never thrown out. Whoever has TANGLE
 * all the way left never does */
static void night(music_t *m)
{
    uint32_t k, bits = 0, h = luck(m->seed, L_NIGHT, m->chapter), back = 0;
    m->chapter++;
    for (k = 0; k < NPATS; k++)
        if (m->tan[k] && !(k == PAT_TUNE && m->mine)) {
            bits |= BIT(k);
            back |= m->gen[k] ? BIT(k) : 0u;
        }
    if (!bits)
        return;
    if (m->chapter % 3u == 0u && back) {
        k = one_of(back, h);
        m->gen[k] = 0;
    } else {
        k = one_of(bits, h);
        m->gen[k] = (uint8_t)(m->chapter ? m->chapter : 1u);     /* (named by the night, so it is one that nobody has heard: counting on from the last, one that had gone home began again at its second) */
    }
    make(&m->ph, k);
    if (k == PAT_TUNE)
        m->puts.in = m->puts.out = 0;    /* (what they went into is gone) */
    m->strike |= k == PAT_CHORD;
}

static uint32_t odds(const music_t *m, uint32_t which) { return m->stir < 10u ? 0u : m->chaos[which] * (20u + m->stir) / 200u; }
static uint32_t whose_luck(const music_t *m, uint32_t s) { return m->caught ? s : 32u + m->bars * 16u + m->step % 16u; }       /* caught, a step leaps every time or never */

static uint32_t trips(const music_t *m, uint32_t s)      /* 0 nothing, 2 or 3 that many times, 9 it is missed */
{
    uint32_t h = luck(m->seed, L_TRIP, whose_luck(m, s));
    if (h % 100u >= odds(m, CH_TRIP) * 3u / 2u)
        return 0;
    h = (h >> 8) % 10u;
    return h < 4u ? 2u : h < 6u ? 3u : 9u;
}

static uint32_t reading(const music_t *m, uint32_t *half)        /* the tune's step, with whatever key is held. half: the one between, when it runs */
{
    uint32_t len = m->len[PAT_TUNE], on = m->step - m->toy_step, from = m->toy_from % len;
    *half = 255;
    if (m->toy & TOY_STUTTER)
        return (from + on % 2u) % len;
    if (m->toy & TOY_REVERSE)
        return (from + len - on % len) % len;
    if (m->toy & TOY_FAST) {
        *half = (from + 2u * on + 1u) % len;
        return (from + 2u * on) % len;
    }
    return m->at[PAT_TUNE];
}

static uint32_t until(const music_t *m, uint32_t pat, uint32_t s)        /* how many steps the note there has to itself */
{
    uint32_t i, len = m->len[pat];
    for (i = 1; i < len && i < 16u; i++)
        if (sounds_at(m, m->cur[FIRST[pat] + (s + i) % len], pat))
            break;
    return i;
}

static uint32_t loud(const music_t *m, uint32_t acc)     /* and it breathes with the bar */
{
    static const uint8_t VEL[4] = {52, 72, 92, 110};
    uint32_t s = m->step % 16u;
    return m->flat ? 92u : VEL[acc] + (s == 0u ? 6u : s % 8u == 4u ? 3u : s & 1u ? 0u : 2u);
}

static uint32_t when(const music_t *m, uint32_t pat)     /* the tick this step sounds for that part */
{
    uint32_t t = m->step * MUS_TICKS + (m->step & 1u ? m->swing * 9u / 100u : 0u);
    int32_t by = m->flat ? 0 : GROOVE[world(m->made)->groove][pat][m->step % 4u];
    return (int32_t)(t + (uint32_t)by - m->now) < 0 ? m->now : t + (uint32_t)by;
}

static void tune(music_t *m, uint32_t s, uint32_t half, uint32_t *used)
{
    const world_t *w = world(m->made);
    cell_t c = m->cur[s];
    uint32_t who = m->led ? WHO_G : WHO_PANCAKE, t = when(m, PAT_TUNE), trip = trips(m, s), len, v, i, h;
    int32_t deg, up = 0;
    if (half != 255u && sounds_at(m, m->cur[half], PAT_TUNE)) {
        deg = fit(m->mood, m->chord, (int32_t)cell_val(m->cur[half]), 1);
        later(m, t + 12u, m->led ? EV_BASS : EV_NOTE, who, m->led ? (int32_t)semi_of(m->mood, deg) : deg, 0, 80, m->led ? 1u : pan_of(half), 12);
    }
    if (!sounds_at(m, c, PAT_TUNE) || (trip == 9u && cell_acc(c) < 3u))
        return;
    h = luck(m->seed, L_LEAP, whose_luck(m, s));
    if (h % 100u < odds(m, CH_LEAP) * 3u / 2u)
        up = h >> 8 & 1u ? 12 : -12;
    if (m->toy & TOY_UP)
        up += 12;
    deg = fit(m->mood, m->chord, (int32_t)cell_val(c), cell_acc(c));
    len = until(m, PAT_TUNE, s) * MUS_TICKS * w->hold[PAT_TUNE] / 100u;
    len = m->toy & TOY_FAST ? 12u : within((int32_t)len, 10, 16 * (int32_t)MUS_TICKS);
    v = loud(m, cell_acc(c));
    if (m->led)
        later(m, t, EV_BASS, who, (int32_t)semi_of(m->mood, deg), up > 0 ? up : 0, v, len / MUS_TICKS + 1u, len);
    else
        later(m, t, EV_NOTE, who, deg, up, v, pan_of(s), len);
    for (i = 1; i < trip && trip < 9u; i++)
        later(m, t + i * MUS_TICKS / trip, m->led ? EV_BASS : EV_NOTE, who, m->led ? (int32_t)semi_of(m->mood, deg) : deg, up, v * 2u / 3u, m->led ? 1u : pan_of(s), MUS_TICKS / trip);
    m->hit_t[s] = t;
    *used |= m->led ? 0u : BIT(deg);
}

static void sparkles(music_t *m)
{
    uint32_t s = m->at[PAT_SPARK], len;
    int32_t deg;
    cell_t c = m->cur[FIRST[PAT_SPARK] + s];
    if (m->zed == ZED_FOLLOW) {
        uint32_t n = m->len[PAT_TUNE];
        c = m->cur[(m->at[PAT_TUNE] + 32u * n - m->len[PAT_SPARK]) % n];
        if (cell_acc(c) < 2u || !sounds_at(m, c, PAT_TUNE))      /* (only what he leans on) */
            return;
        c = CELL(1u, 1u, cell_val(c) + 5u > 24u ? cell_val(c) : cell_val(c) + 5u);
        len = 2;
    } else {
        if (!sounds_at(m, c, PAT_SPARK))
            return;
        len = until(m, PAT_SPARK, s);
        len = len > 4u ? 4u : len;
    }
    deg = fit(m->mood, m->chord, (int32_t)cell_val(c), cell_acc(c));
    later(m, when(m, PAT_SPARK), EV_SPARK, WHO_ZED, deg, 0, loud(m, cell_acc(c)) * (m->flat ? 100u : 70u) / 100u, pan_of(31u - s), within((int32_t)(len * MUS_TICKS * world(m->made)->hold[PAT_SPARK] / 100u), 10, 96));
}

static void bass(music_t *m)
{
    const world_t *w = world(m->made);
    uint32_t s = m->at[PAT_BASS], on, acc, len;
    cell_t c = m->cur[FIRST[PAT_BASS] + s];
    acc = cell_acc(c);
    on = sounds_at(m, c, PAT_BASS);
    if (m->led) {                        /* Pancake, saying something back */
        int32_t deg = fit(m->mood, m->chord, (int32_t)cell_val(c), acc);
        if (on)
            later(m, when(m, PAT_BASS), EV_NOTE, WHO_PANCAKE, deg, 0, loud(m, acc), pan_of(s + 8u), MUS_TICKS * 5u / 4u);
        return;
    }
    if (m->g == G_LOCK) {                /* he goes by what Pancake leans on, wherever Pancake is by now */
        cell_t t = m->cur[m->at[PAT_TUNE]];
        on = on || (cell_acc(t) >= 2u && sounds_at(m, t, PAT_TUNE));
        acc = acc > 2u ? acc : 2u;
        len = until(m, PAT_TUNE, m->at[PAT_TUNE]);
    } else {
        len = until(m, PAT_BASS, s);
    }
    if (m->charge == CHARGE_RUN && !on && (m->step % 16u == 3u || m->step % 16u == 11u))
        on = 1, acc = 2, len = 1;        /* that dog */
    if (!on)
        return;
    len = within((int32_t)(len * MUS_TICKS * w->hold[PAT_BASS] / 100u), 10, 16 * (int32_t)MUS_TICKS);
    later(m, when(m, PAT_BASS), EV_BASS, WHO_G, scale(m->mood, (STANDS[m->mood][m->chord] > 3u ? (int32_t)STANDS[m->mood][m->chord] - 7 : (int32_t)STANDS[m->mood][m->chord]) + LOW[cell_val(c) % 7u]),
          0, loud(m, acc) + (m->flat ? 0u : 4u + 2u * music_cheer(m, WHO_G)), len / MUS_TICKS + 1u, len);
}

static void chords(music_t *m, uint32_t came)            /* came: the chord is another one from this step on */
{
    const world_t *w = world(m->made);
    uint32_t s = m->step % 16u, i, t = when(m, PAT_CHORD), hold = m->dog == DOG_HOLD, on, v, lo, chord = m->chord;
    cell_t c = m->cur[FIRST[PAT_CHORD] + s];
    int32_t shift[4] = {0, 4, -4, 7}, note[3];
    on = hold ? came || (s == 0u && !m->pad) : sounds_at(m, c, PAT_CHORD) || (cell_on(c) && cell_acc(c));
    on |= m->strike && (hold || !s);
    m->strike = hold && !on ? m->strike : 0;
    if (!on)
        return;
    if (m->dog == DOG_PUSH && s == 14u) {                /* he is there before the chord is */
        uint32_t next = (m->cbar + 1u) / m->pace % m->len[PAT_CHORD];
        chord = m->way[next];
    }
    for (i = 0; i < MUS_WAITS; i++)                      /* (nothing from before cuts this one short) */
        if (m->wait[i].live && m->wait[i].kind == EV_LIFT)
            m->wait[i].live = 0;
    lo = (uint32_t)within(w->mid - 6 + shift[cell_val(c) & 3u] + 24, 12, 36);
    for (i = 0; i < 3u; i++) {
        uint32_t third = STANDS[m->mood][chord] + 2u * i;
        if (i == 0u && (luck(m->seed, L_COLOUR, 1) & 1u) && music_awake(m, WHO_G) && !m->led && rubs(m->mood, chord, (uint32_t)(scale(m->mood, (int32_t)third + 6) + 12)) < 2u)
            third += 6u;                                 /* G has the root, so there is room for another colour */
        note[i] = scale(m->mood, (int32_t)third) + 24;
        while (note[i] >= (int32_t)lo + 12)
            note[i] -= 12;
        while (note[i] < (int32_t)lo)
            note[i] += 12;
    }
    v = m->flat ? 90u : 62u + 12u * cell_acc(c) + (s == 0u ? 6u : 0u);
    for (i = 0; i < 3u; i++)
        later(m, t, EV_CHORD, WHO_PICKLES, note[i] - 24, 0, v, i, 0);
    if (!hold) {
        for (i = 1; i < 16u && !cell_on(m->cur[FIRST[PAT_CHORD] + (s + i) % 16u]); i++)
            ;
        later(m, t + (uint32_t)within((int32_t)(i * MUS_TICKS * w->hold[PAT_CHORD] / 100u), 12, (int32_t)(i * MUS_TICKS) - 4), EV_LIFT, WHO_PICKLES, 0, 0, 0, 0, 0);
    }
}

/* ----------------------------------------------------------------- yarn --- */
static void put_down(music_t *m, uint32_t s, uint32_t step, cell_t is)   /* yours, into step s of a caught tune: what it takes the place of is written down */
{
    puts_t *p = &m->puts;
    uint32_t i;
    p->out = 0;
    if (p->in >= MUS_PUTS) {
        for (i = 1; i < MUS_PUTS; i++)
            p->put[i - 1u] = p->put[i];
        p->first = p->first >> 1 | 1u;
        p->in = MUS_PUTS - 1u;
    }
    p->first &= BIT(p->in) - 1u;
    if (!p->in || step - p->last > 16u)  /* a bar without any: another handful */
        p->first |= BIT(p->in);
    p->last = step;
    p->latest = 1;
    p->put[p->in++] = (put_t){(uint8_t)s, m->cur[s], m->home[s], is};
}

uint32_t music_handful(const music_t *m)
{
    uint32_t i = m->puts.in, n = 0;
    while (i && ++n && !(m->puts.first >> --i & 1u))
        ;
    return n;
}

uint32_t music_rings(const music_t *m, uint32_t n)
{
    uint32_t seen = 0, c = 0, i = m->puts.in;
    for (; i && n; n--)
        seen |= BIT(m->puts.put[--i].step);
    for (; seen; seen &= seen - 1u)
        c++;
    return c;
}

void music_take_out(music_t *m)
{
    uint32_t n = music_handful(m);
    while (n--) {
        const put_t *p = &m->puts.put[--m->puts.in];
        m->cur[p->step] = p->was;
        m->home[p->step] = p->home;
        m->puts.out++;
    }
    unlog(m, 0);
}

void music_put_back(music_t *m)
{
    while (m->puts.out) {
        const put_t *p = &m->puts.put[m->puts.in++];
        m->cur[p->step] = m->home[p->step] = p->is;
        m->puts.out--;
    }
    unlog(m, 0);
}

uint32_t music_aloft(const music_t *m, uint32_t his)
{
    uint32_t s, n = 0;
    for (s = 0; s < MUS_STEPS; s++)
        n += m->keep[s] && (m->his >> s & 1u) == his;
    return n;
}

void music_clear_air(music_t *m)
{
    uint32_t i;
    m->aired.any = 1;
    m->aired.reply = m->reply;
    m->aired.his = m->his;
    for (i = 0; i < MUS_STEPS; i++) {
        m->aired.drop[i] = m->drop[i];
        m->aired.keep[i] = m->keep[i];
        m->keep[i] = 0;
    }
    m->reply = m->his = m->just = 0;
    for (i = 0; i < MUS_BOUNCES; i++)
        m->bounce[i].live = 0;
    for (i = 0; i < MUS_WAITS; i++)
        if (m->wait[i].kind == EV_NOTE && m->wait[i].who == NWHO && m->wait[i].len == YARN_LEN)       /* (thought of, and not sounded yet) */
            m->wait[i].live = 0;
    m->nheard = m->nbefore = 0;
}

void music_air_back(music_t *m)
{
    uint32_t i;
    for (i = 0; i < MUS_STEPS && m->aired.any; i++)
        if (m->aired.keep[i] && !m->keep[i]) {
            m->drop[i] = m->aired.drop[i];
            m->keep[i] = m->aired.keep[i] > MUS_KEEP ? MUS_KEEP : m->aired.keep[i];
            m->reply |= m->aired.reply & BIT(i);
            m->his = (m->his & ~BIT(i)) | (m->aired.his & BIT(i));
        }
    m->aired.any = 0;
}

static void throw(music_t *m, uint32_t key, uint32_t vel, uint32_t yours)
{
    uint32_t step = (m->now + MUS_TICKS / 2) / MUS_TICKS, i, n = 0;
    bounce_t *b = 0;
    key = key > 15u ? 15u : key;
    vel = vel < 30u ? 30u : vel > 127u ? 127u : vel;
    emit(m, EV_NOTE, music_note(m, (int32_t)key), vel, pan_of(step), MUS_TICKS * 5u / 4u);
    m->lit = (uint8_t)key;
    m->lit_t = m->treat_t = m->now;
#if TRIAL_GROOVE
    if (m->playing && groove_tap(m, step))
        return;                          /* (it is being listened to for its rhythm: it sounds, once, and that is all) */
#endif
    if (!m->playing || (m->caught && !yours))
        return;                          /* (napping, or not yours to change: it sounds, and that is all) */
    if (m->caught) {                     /* into what you caught, for good. Undo takes it out again */
        uint32_t s = (m->at[PAT_TUNE] + m->len[PAT_TUNE] + step - m->step) % m->len[PAT_TUNE];
        put_down(m, s, step, CELL(1u, vel > 104u ? 3u : 2u, key));
        m->cur[s] = m->home[s] = CELL(1u, vel > 104u ? 3u : 2u, key);
        m->hit_t[s] = m->now;
        return;
    }
    if (yours)
        m->puts.latest = 0;
    for (i = 0; i < MUS_BOUNCES && !b; i++)
        if (!m->bounce[i].live)
            b = &m->bounce[i];
    if (!b) {                            /* all in the air: the oldest is taken over */
        b = &m->bounce[m->next % MUS_BOUNCES];
        m->next++;
    }
    *b = (bounce_t){.live = 1, .deg = (uint8_t)key, .vel = (uint8_t)(vel * 7u / 8u), .from = step, .to = step + HOPS[0]};
    m->drop[step % MUS_STEPS] = (uint8_t)key;
    /* This step's own turn isn't a time round: the key has just sounded. It still counts one down if it is to come. Most often it has been already, being thought of
     * MUS_AHEAD early, and then the next one is the first */
    m->keep[step % MUS_STEPS] = (int32_t)(m->step - step) > 0 ? MUS_KEEP : MUS_KEEP + 1u;
    m->just |= BIT(step % MUS_STEPS);
    m->his &= ~BIT(step % MUS_STEPS);
    m->reply &= ~BIT(step % MUS_STEPS);  /* (yours goes over his) */
    m->aired.any = 0;
    for (i = 0; i < m->nheard; i++)      /* and he listens: one key a step, two bars of it at most, and the latest of those */
        if (m->heard[i].step != step && step - m->heard[i].step < MUS_STEPS)
            m->heard[n++] = m->heard[i];
    if (n == MUS_HEARD) {
        for (n = 0; n < MUS_HEARD - 1u; n++)
            m->heard[n] = m->heard[n + 1u];
    }
    m->heard[n] = (thrown_t){.step = step, .key = (uint8_t)key, .vel = (uint8_t)vel};
    m->nheard = (uint8_t)(n + 1u);
}

void music_drop(music_t *m, uint32_t key, uint32_t vel) { throw(m, key, vel, 1); }
void music_visit(music_t *m, uint32_t key, uint32_t vel) { throw(m, key, vel, 0); }

/* that phrase, once more? The same keys in the same rhythm, give or take a step or so. One wrong note is forgiven, or one too many or too few, but not both; three at
 * least, and not all one key: somebody knocking is not somebody showing you a tune */
static int same_again(const music_t *m)
{
    uint32_t a, b, n = m->nheard, k = m->nbefore, skip = 0, met = 0, keys = 0, from_a = 0, from_b = 0;
    if (n < 3u || k < 3u || n > k + 1u || k > n + 1u || m->heard[0].step - m->before[0].step > 256u)
        return 0;
    for (a = 0; a < n; a++)
        keys |= BIT(m->heard[a].key);
    if (!(keys & (keys - 1u)))
        return 0;
    for (a = b = 0; a < n && b < k; ) {
        if (m->heard[a].key == m->before[b].key) {
            uint32_t x, y;
            if (!met++)
                from_a = m->heard[a].step, from_b = m->before[b].step;
            x = m->heard[a].step - from_a, y = m->before[b].step - from_b;
            if ((x > y ? x - y : y - x) > 1u + y / 8u)
                return 0;
            a++, b++;
            continue;
        }
        if (skip++)
            return 0;
        a += n >= k;
        b += k >= n;
    }
    return skip + (n - a) + (k - b) <= 1u && (n > 3u || !skip);
}

static void learn(music_t *m)            /* it is his now: the tune, and home. Whoever goes by the tune goes by this */
{
    uint32_t i, first = m->heard[0].step, span = m->heard[m->nheard - 1u].step - first + 1u, unit = span > 16u ? 32u : 16u, at;
    for (i = 0; i < 32u; i++)            /* what was there steps back: it is what ZOOMIES brings in between */
        m->cur[i] = cell_on(m->cur[i]) && cell_acc(m->cur[i]) == 3u ? CELL(1u, 0u, cell_val(m->cur[i])) : CELL(0u, 0u, cell_val(m->cur[i]));
    for (i = 0; i < m->nheard; i++) {
        at = (first % 16u + m->heard[i].step - first) % unit;
        m->cur[at] = CELL(1u, i == 0u || m->heard[i].vel > 118u ? 3u : 2u, m->heard[i].key);
        if (unit == 16u) {               /* and the second time it ends another way */
            int32_t v = (int32_t)m->heard[i].key;
            if (i + 1u == m->nheard)
                v = within(v + (v > 7 ? -2 : 2), 0, 15);
            m->cur[at + 16u] = CELL(1u, i ? 2u : 3u, (uint32_t)v);
        }
    }
    for (i = 0; i < 32u; i++)
        m->home[i] = m->cur[i];
    if (m->len[PAT_TUNE] < span || m->len[PAT_TUNE] < 16u)
        m->len[PAT_TUNE] = (uint8_t)unit;
    m->pos[PAT_TUNE] = 0;
    m->at[PAT_TUNE] = (uint8_t)(m->step % 16u % m->len[PAT_TUNE]);
    m->mine = 1;
    m->learn_t = m->now;
    m->reply = m->his = m->just = 0;
    m->puts.in = m->puts.out = 0;        /* (what they went into is gone) */
    for (i = 0; i < MUS_STEPS; i++)
        m->keep[i] = 0;                  /* (it is in the tune now, not over it) */
    unlog(m, 0);
}

static void answer(music_t *m)           /* you have stopped. He throws it back, from the next beat; or, the second time, keeps it */
{
    uint32_t i, first = m->heard[0].step, from = (m->step + 3u) & ~3u;
    int again = same_again(m);
    if (again)
        learn(m);
    else if (m->nheard >= 2u && music_awake(m, WHO_PANCAKE)) {
        m->reply = 0;
        m->reply_step = from;
        for (i = 0; i < m->nheard; i++) {
            uint32_t k = (from + m->heard[i].step - first) % MUS_STEPS;
            if (m->keep[k])
                continue;                /* (yours stays where it hangs) */
            m->drop[k] = m->heard[i].key;
            m->keep[k] = 2;
            m->reply |= BIT(k);
            m->his |= BIT(k);
        }
    }
    m->nbefore = again ? 0u : m->nheard;
    for (i = 0; i < m->nbefore; i++)
        m->before[i] = m->heard[i];
    m->nheard = 0;
}

static void yarn(music_t *m, uint32_t used, uint32_t building)   /* what you threw, his answer to it, and what still bounces */
{
    uint32_t k = m->step % MUS_STEPS, i, t = m->step * MUS_TICKS + (m->step & 1u ? m->swing * 9u / 100u : 0u), notes = 0;
    t = (int32_t)(t - m->now) < 0 ? m->now : t;
    for (i = 0; i < MUS_BOUNCES; i++) {
        bounce_t *b = &m->bounce[i];
        if (!b->live || (int32_t)(m->step - b->to) < 0)
            continue;
        if (!(used >> b->deg & 1u) && notes < 2u && !(building && m->step - m->charge_step >= 14u)) {
            later(m, t, EV_NOTE, NWHO, b->deg, 0, b->vel, pan_of(k), YARN_LEN);
            used |= BIT(b->deg);
            notes++;
        }
        b->vel = (uint8_t)(b->vel * 3u / 4u);
        b->from = m->step;
        if (++b->hop >= 6u)
            b->live = 0;
        else
            b->to = m->step + HOPS[b->hop];
    }
    if (!m->keep[k])
        return;
    if (m->keep[k] <= MUS_KEEP)
        m->just &= ~BIT(k);              /* (round once, or as good as) */
    if (m->keep[k] <= MUS_KEEP && !building && !(used >> m->drop[k] & 1u) && notes < 2u) {
        uint32_t his = m->reply >> k & 1u && m->step - m->reply_step < MUS_STEPS;
        later(m, t, EV_NOTE, NWHO, m->drop[k], 0, his ? 102u : 60u + m->keep[k] * 8u, pan_of(k), YARN_LEN);
        m->rang = k;
        m->rang_t = t;
        if (his)
            m->treat_t = t;              /* (he hops as he throws) */
    }
    /* with Pancake up it hangs on for longer: he brings it back, and happier, more often still */
    if (m->keep[k] > MUS_KEEP || !music_awake(m, WHO_PANCAKE) || m->step / MUS_STEPS % (1u + music_cheer(m, WHO_PANCAKE)) == 0u)
        m->keep[k]--;
    if (!m->keep[k]) {
        m->reply &= ~BIT(k);
        m->his &= ~BIT(k);
    }
}

#if TRIAL_PERFORM
#include "perform.h"
#endif
#if TRIAL_GROOVE
#include "groove.h"
#endif

/* ------------------------------------------------------------- the bar --- */
static void write_down(music_t *m)       /* a bar has ended: so has a time round, every so often. The steps in it are as they last sounded */
{
    pass_t *p = &m->log->pass[m->log->at];
    if (m->charge != CHARGE_NO || m->surge || m->caught || p->ph.section != m->section || p->ph.song != m->song)
        p->whole = 0;
#if TRIAL_PERFORM
    if (perform_busy(m))                 /* (not as it is written down: somebody was waiting who is not resting) */
        p->whole = 0;
#endif
#if TRIAL_GROOVE
    if (m->groove.state == GRV_ANSWER)   /* (nor here: one of them played your steps, which are in no pattern) */
        p->whole = 0;
#endif
    if (++m->inround < MUS_ROUND)
        return;
    if (p->whole) {
        phrase_t was = p->ph;
        p->ph = m->ph;                   /* the notes and the lengths as they are now, the heads and the count as they were */
        p->ph.cbar = was.cbar % (m->pace * m->len[PAT_CHORD]);
        p->ph.bars = was.bars;
        p->ph.left = was.left;
        for (uint32_t k = 0; k < 3u; k++)
            p->ph.pos[k] = (uint8_t)(was.pos[k] % m->len[k]);
        m->log->done++;                  /* (it stays as it is until the one after this has ended) */
        m->log->at ^= 1u;
    }
    m->inround = 0;
}

static void begin_log(music_t *m)
{
    pass_t *p = &m->log->pass[m->log->at];
    if (m->inround)
        return;
    p->ph = m->ph;
    p->turn = m->step / (16u * MUS_ROUND);
    p->whole = 1;
}

static void new_bar(music_t *m)
{
    uint32_t k, slam = 0, t = m->step * MUS_TICKS;
    if (!m->fresh) {
        if (m->log)
            write_down(m);
        m->bars++;
        m->again = 0;
        for (k = 0; k < 3u; k++)
            m->pos[k] = m->at[k];
        if (++m->cbar >= m->pace * m->len[PAT_CHORD]) {
            m->cbar = 0;
            wander_off(m);
        }
        if (m->song && !m->held && !--m->left) {
            uint32_t over = m->section == MUS_SECTIONS - 1u;
            if (over && !m->caught)
                night(m);
            part(&m->ph, over ? 1u : m->section + 1u);
            m->strike = 1;
        }
        if (!m->caught)
            m->cheer = m->cheer_next;
#if TRIAL_PERFORM
        if (!perform_holds(m))           /* (the song's own drop never begins over the room or an ending, or in the two bars after the room: those are the player's) */
#endif
        if (m->song && !m->held && PART[m->section].drop && m->left == 1u && m->bed != 15u && luck(m->seed, L_NIGHT, 100u + m->chapter) % 3u)
            music_charge(m);
    }
    m->fresh = 0;
    if (m->charge == CHARGE_BUILD) {                     /* through! And everybody starts over, together */
        m->charge = CHARGE_RUN;
        m->charge_step = m->step;
        m->slam_t = t;
        if (!m->held)
            m->out = 0;
        m->surge = (uint8_t)(32u + 6u * music_cheer(m, WHO_PICKLES));    /* (happy, he stirs them up a little more) */
        for (k = 0; k < NPATS; k++)
            m->at[k] = m->pos[k] = 0;
        m->cbar = 0;
        m->toy_from = 0;
        m->toy_step = m->step;
        m->strike = slam = 1;
#if TRIAL_PERFORM
        perform_through(m);
#endif
    } else if (m->charge == CHARGE_RUN && m->step - m->charge_step >= 32u) {
        m->charge = CHARGE_NO;
        if (!m->held)
            m->out = (uint8_t)rests(&m->ph);
    }
    if (m->charge == CHARGE_ASKED) {
        m->charge = CHARGE_BUILD;
        m->charge_step = m->step;
        later(m, t, EV_RISE, NWHO, 0, 0, 0, 14, 0);
    }
    m->chord = m->way[m->cbar / m->pace % m->len[PAT_CHORD]];
    if (slam)
        later(m, t, EV_SLAM, NWHO, 0, 0, 0, 0, 0);
    if (m->log)
        begin_log(m);
}

static void build(music_t *m)            /* he is coming: faster and higher, then nothing at all */
{
    uint32_t k = m->step - m->charge_step, t = when(m, PAT_TUNE), i;
    if (k == 14u)
        later(m, m->step * MUS_TICKS, EV_HUSH, NWHO, 0, 0, 0, 0, 0);
    if (k >= 14u || (k < 8u && (k & 1u)))
        return;
    for (i = 0; i < (k < 11u ? 1u : 2u); i++)
        later(m, t + 12u * i, EV_NOTE, NWHO, 4 + (int32_t)k * 3 / 4, 0, 58u + k * 4u, pan_of(k * 2u), 14);
}

static void think(music_t *m)            /* one step, a little before it is due */
{
    uint32_t used = 0, half, s, building, was = m->chord, k;
    int32_t z;
#if TRIAL_PERFORM
    if (m->step % 16u == 0u && perform_bar(m)) {
        groove_clear(m);                 /* (the last bar line: nobody answers after it) */
        return;
    }
#endif
    if (m->step % 16u == 0u)
        new_bar(m);
#if TRIAL_GROOVE
    if (m->step % 16u == 0u)
        groove_bar(m);
#endif
    if (m->surge && m->step % 2u == 0u)
        m->surge--;
    z = (int32_t)m->zoom + m->surge + (m->song ? PART[m->section].lift : 0);
#if TRIAL_PERFORM
    z = perform_stir(m, z);
#endif
    m->stir = (uint8_t)within(z, 0, 100);
    building = m->charge == CHARGE_BUILD;
    if (m->nheard && (int32_t)(m->step - m->heard[m->nheard - 1u].step) >= MUS_PAUSE)
        answer(m);
    for (k = 0; k < NPATS; k++)
        wander(m, k, k == PAT_CHORD ? m->step % 16u : m->at[k]);
    if (m->chord != was)
        m->chord_t = m->step * MUS_TICKS;
    s = reading(m, &half);
    m->shown = (uint8_t)s;
    if (building) {
        build(m);
    } else {
#if TRIAL_GROOVE
        if (GROOVE_HAS(m, PAT_TUNE))
            groove_tune(m, &used);
        else
#endif
        if (PLAYS(m, m->led ? WHO_G : WHO_PANCAKE))
            tune(m, s, half, &used);
#if TRIAL_GROOVE
        if (GROOVE_HAS(m, PAT_BASS))
            groove_low(m);
        else
#endif
        if (PLAYS(m, m->led ? WHO_PANCAKE : WHO_G))
            bass(m);
        if (PLAYS(m, WHO_PICKLES))
            chords(m, m->chord != was);
        else
            m->strike = 1;
    }
    yarn(m, used, building);
    if (!building && PLAYS(m, WHO_ZED))
        sparkles(m);
    for (k = 0; k < 3u; k++)
        m->at[k] = (uint8_t)((m->at[k] + 1u) % m->len[k]);
    m->step++;
}

void music_tick(music_t *m)
{
    if (!m->playing)
        return;
#if TRIAL_PERFORM
    if (m->perf.end == END_RINGS) {      /* the last notes: they sound and are let go, and that is all */
        now_due(m);
        if ((int32_t)(++m->now - m->perf.until) >= 0)
            perform_over(m);
        return;
    }
#endif
    if (m->now % (4u * MUS_TICKS) == 0u)
        emit(m, EV_BEAT, 0, 0, 0, 0);
    if ((int32_t)(m->now + MUS_AHEAD - m->step * MUS_TICKS) >= 0)
        think(m);
    now_due(m);
    m->now++;
}

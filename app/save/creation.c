/* SPDX-License-Identifier: GPL-3.0-only */
#include "creation.h"

#define TAG(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
#define TAG_FILE TAG('Z', 'O', 'O', 'M')
#define TAG_BOXES TAG('Z', 'B', 'O', 'X')
#define TAG_PLACE TAG('Z', 'S', 'E', 'T')
#define TAG_DEV 0x5A4D3036u              /* the struct of the builds before version 1 */
#define DEV_BYTES 120u

static void w8(uint8_t **p, uint32_t v) { *(*p)++ = (uint8_t)v; }
static void w16(uint8_t **p, uint32_t v) { w8(p, v), w8(p, v >> 8); }
static void w32(uint8_t **p, uint32_t v) { w16(p, v), w16(p, v >> 16); }
static uint8_t r8(const uint8_t **p) { return *(*p)++; }
static uint16_t r16(const uint8_t **p) { uint32_t a = r8(p); return (uint16_t)(a | (uint32_t)r8(p) << 8); }
static uint32_t r32(const uint8_t **p) { uint32_t a = r16(p); return a | (uint32_t)r16(p) << 16; }

uint32_t save_crc(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--)
        for (c ^= *p++, k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    return ~c;
}

int creation_good(const creation_t *c)
{
    const phrase_t *h = &c->ph;
    mind_t mind;
    uint32_t i;
    if (c->vibe >= SAVE_VIBES || (c->vibe >= SAVE_FIRST_VIBES && c->look < 2u) || c->zoom > 100u || c->bpm10 < 400u || c->bpm10 > 2200u || c->key > 11u || c->mood >= NMOODS
        || c->swing > 100u || c->own > 1u || c->octave < -2 || c->octave > 2 || h->caught > 1u || h->held > 1u || h->song > 1u
        || h->bed > 15u || h->out > 15u || h->section >= MUS_SECTIONS || (h->held && !h->caught) || (h->ways & ~WAYS_KNOWN)
        || c->look >= SAVE_LOOKS || (c->look && h->engine == ENGINE_LOOP) || h->engine >= NENGINES || (h->engine != ENGINE_LOOP && h->ways))
        return 0;
    for (i = 0; i < NPARAM; i++)
        if (c->p[i] > 100u)
            return 0;
    for (i = 0; i < MUS_STEPS; i++)
        if (h->drop[i] > 15u || h->keep[i] > MUS_KEEP || (h->engine == ENGINE_LOOP && (h->hook[i].deg < 0 || h->hook[i].deg > 20 || h->hook[i].vel > 127u)))
            return 0;
    return h->engine == ENGINE_LOOP || band_unpack(h->mind, &mind);
}

void creation_fresh(creation_t *c, uint32_t feel)
{
    static music_t m;                    /* (main loop only) */
    phrase_t was = c->ph;
    uint32_t i;
    music_init(&m, was.seed);
    m.feel = (uint8_t)feel;
    if (was.engine == ENGINE_BAND) {     /* its first phrase already goes by who is up, and how far they may stray */
        m.engine = ENGINE_BAND;
        m.zoom = c->zoom;
        m.mood = c->mood;
        m.bed = was.bed;
        m.song = was.song;
        m.cheer_next = was.cheer;
        for (i = 0; i < NCHAOS; i++)
            m.chaos[i] = c->p[P_TANGLE + i];
        music_seed(&m, was.seed);
        music_take(&m, &c->ph);
        return;
    }
    m.ways = was.ways;
    music_seed(&m, was.seed);            /* again, in this feel, and its own ways */
    music_take(&m, &c->ph);
    c->ph.round = was.round;
    c->ph.song = was.song;
    c->ph.bed = was.bed;
    c->ph.cheer = was.cheer;
}

static void put(uint8_t **p, const creation_t *c)
{
    const phrase_t *h = &c->ph;
    uint32_t i;
    w32(p, h->seed);
    w32(p, h->round);
    w16(p, c->bpm10);
    w8(p, c->vibe);
    w8(p, c->zoom);
    w8(p, c->key);
    w8(p, c->mood);
    w8(p, c->swing);
    w8(p, (uint32_t)(c->octave + 2));
    w8(p, c->own | (uint32_t)h->caught << 1 | (uint32_t)h->held << 2 | (uint32_t)h->song << 3);
    w8(p, h->bed | (uint32_t)h->out << 4);
    w8(p, h->section);
    w8(p, h->cheer);
    w8(p, h->ways);                      /* WAYS_AT. Never 0 in a file that says version 2, always in one that says 1 */
    w8(p, h->engine);                    /* ENGINE_AT. Never 0 in a file that says version 3 */
    w8(p, c->look);                      /* LOOK_AT. Never 0 in a file that says version 4 */
    w8(p, 0);                            /* room for something nobody has thought of yet */
    for (i = 0; i < MUS_STEPS; i++) {    /* a loop's three bytes a step, or a mind's 96 as they come */
        w8(p, h->engine == ENGINE_LOOP ? (uint32_t)h->hook[i].deg : h->mind[3u * i]);
        w8(p, h->engine == ENGINE_LOOP ? h->hook[i].rank : h->mind[3u * i + 1u]);
        w8(p, h->engine == ENGINE_LOOP ? h->hook[i].vel : h->mind[3u * i + 2u]);
        w8(p, h->drop[i] | (uint32_t)h->keep[i] << 4);
    }
    for (i = 0; i < NPARAM; i++)
        w8(p, c->p[i]);
}

static int get(const uint8_t **p, creation_t *c)         /* 0: out of bounds, or in ways this build does not know: see newer() */
{
    phrase_t *h = &c->ph;
    uint32_t i, b, odd = 0;
    h->seed = r32(p);
    h->round = r32(p);
    c->bpm10 = r16(p);
    c->vibe = r8(p);
    c->zoom = r8(p);
    c->key = r8(p);
    c->mood = r8(p);
    c->swing = r8(p);
    c->octave = (int8_t)((int32_t)r8(p) - 2);
    b = r8(p);
    c->own = b & 1u;
    h->caught = b >> 1 & 1u;
    h->held = b >> 2 & 1u;
    h->song = b >> 3 & 1u;
    odd |= b >> 4;
    b = r8(p);
    h->bed = b & 15u;
    h->out = (uint8_t)(b >> 4);
    h->section = r8(p);
    h->cheer = r8(p);
    h->ways = r8(p);
    h->engine = r8(p);
    c->look = r8(p);
    odd |= r8(p);
    for (i = 0; i < MUS_STEPS; i++) {
        uint8_t a = r8(p), rank = r8(p), vel = r8(p);
        if (h->engine == ENGINE_LOOP) {
            h->hook[i].deg = (int8_t)a;
            h->hook[i].rank = rank;
            h->hook[i].vel = vel;
        } else {
            h->mind[3u * i] = a;
            h->mind[3u * i + 1u] = rank;
            h->mind[3u * i + 2u] = vel;
        }
        b = r8(p);
        h->drop[i] = b & 15u;
        h->keep[i] = (uint8_t)(b >> 4);
    }
    for (i = 0; i < NPARAM; i++)
        c->p[i] = r8(p);
    return !odd && creation_good(c);
}

#define WAYS_AT 20u                      /* where in a creation */
#define ENGINE_AT 21u
#define LOOK_AT 22u
#define VIBE_AT 10u
/* as old as it can be, so an older Zoomies opens what it can play, and says of the rest that it is from a later one */
static uint32_t version_of(const creation_t *c) { return c->look ? 4u : c->ph.engine ? 3u : c->ph.ways ? 2u : 1u; }
/* p: a creation, in something of that version. The band has no ways yet: with one, it is from a build after this.
 * A vibe or a look we don't have is too, from when there could be more of them */
static int newer(const uint8_t *p, uint32_t version)
{
    return (version >= 2u && (p[WAYS_AT] & ~WAYS_KNOWN)) || (version >= 3u && (p[ENGINE_AT] >= NENGINES || (p[ENGINE_AT] && p[WAYS_AT])))
        || (version >= 4u && (p[LOOK_AT] >= SAVE_LOOKS || p[VIBE_AT] >= SAVE_VIBES));
}

/* "ZM06": the struct as the compiler laid it out. It kept no velocities, no yarn and no round, so those come from the seed;
 * its caught loops had the song going on around them, and still do */
static int dev_get(const uint8_t *p, creation_t *c, prefs_t *pr, const uint8_t *feels)
{
    const uint8_t *q = p + 4;
    uint32_t i;
    c->ph.seed = r32(&q);
    c->bpm10 = r16(&q);
    c->vibe = p[10];
    c->zoom = p[11];
    c->key = p[13];
    c->mood = p[14];
    c->swing = p[15];
    c->own = p[16];
    c->octave = (int8_t)p[20];
    c->ph.round = 0;
    c->ph.cheer = 0;
    c->ph.ways = 0;
    c->ph.engine = ENGINE_LOOP;
    c->look = 0;
    c->ph.song = p[18];
    c->ph.bed = p[19];
    if (c->vibe >= SAVE_FIRST_VIBES || p[12] > 1u || p[17] > 1u)
        return 0;
    creation_fresh(c, feels[c->vibe]);
    c->ph.caught = p[17];
    for (i = 0; i < MUS_STEPS; i++) {
        c->ph.hook[i].deg = (int8_t)p[21u + i];
        c->ph.hook[i].rank = p[21u + MUS_STEPS + i];
    }
    for (i = 0; i < NPARAM; i++)
        c->p[i] = p[85u + i];
    if (pr) {
        pr->asleep = p[12];
        pr->moods_off = 0;
        pr->tried = (uint16_t)(p[118] | p[119] << 8);
    }
    return creation_good(c);
}

static uint32_t tag_of(const uint8_t *p, uint32_t n) { return n < 8u ? 0u : r32(&p); }

uint32_t file_write(const creation_t *c, uint8_t *to)
{
    uint8_t *p = to;
    w32(&p, TAG_FILE);
    w8(&p, version_of(c));
    w8(&p, 0);
    w16(&p, CREATION_BYTES);
    put(&p, c);
    w32(&p, save_crc(to, 8u + CREATION_BYTES));
    return (uint32_t)(p - to);
}

int file_read(const uint8_t *from, uint32_t n, creation_t *c)
{
    const uint8_t *p = from + 4;
    static creation_t t;
    uint32_t version, len;
    if (n < 12u)
        return SAVE_SHORT;
    if (tag_of(from, n) != TAG_FILE)
        return SAVE_FOREIGN;
    version = r8(&p);
    p++;
    len = r16(&p);
    if (n < 12u + len)
        return SAVE_SHORT;
    p = from + 8u + len;
    if (n != 12u + len || r32(&p) != save_crc(from, 8u + len))
        return SAVE_DAMAGED;
    if (version > SAVE_VERSION)
        return SAVE_NEWER;
    if (!version || from[5] || len != CREATION_BYTES)
        return SAVE_BOUNDS;
    p = from + 8;
    if (newer(p, version))
        return SAVE_NEWER;
    if (!get(&p, &t) || version != version_of(&t))
        return SAVE_BOUNDS;
    *c = t;
    return SAVE_OK;
}

uint32_t boxes_write(const creation_t *box, const uint8_t *full, uint8_t *to)
{
    uint8_t *p = to;
    uint32_t i, k, version = 1;
    for (i = 0; i < NBOXES; i++)
        if (full[i] && version_of(&box[i]) > version)
            version = version_of(&box[i]);
    w32(&p, TAG_BOXES);
    w8(&p, version);                     /* (the latest of them: an older one would take a box it cannot play for an empty one, and lose it) */
    w8(&p, NBOXES);
    w16(&p, CREATION_BYTES);
    for (i = 0; i < NBOXES; i++) {
        w8(&p, full[i] != 0u);
        if (full[i])
            put(&p, &box[i]);
        else
            for (k = 0; k < CREATION_BYTES; k++)
                w8(&p, 0);
    }
    return (uint32_t)(p - to);
}

int boxes_read(const uint8_t *from, uint32_t n, creation_t *box, uint8_t *full, const uint8_t *feels)
{
    const uint8_t *p;
    uint32_t i;
    for (i = 0; i < NBOXES; i++)
        full[i] = 0;
    if (n == NBOXES * DEV_BYTES && tag_of(from, n) != TAG_BOXES) {
        uint32_t odd = 0;
        for (i = 0; i < NBOXES; i++) {
            uint32_t tag = tag_of(from + i * DEV_BYTES, DEV_BYTES);
            odd += tag && tag != TAG_DEV;
            full[i] = tag == TAG_DEV && dev_get(from + i * DEV_BYTES, &box[i], 0, feels);
        }
        return odd == NBOXES ? SAVE_FOREIGN : SAVE_OK;
    }
    if (tag_of(from, n) != TAG_BOXES)
        return SAVE_FOREIGN;
    if (from[4] > SAVE_VERSION)
        return SAVE_NEWER;
    if (n != BOXES_BYTES || from[5] != NBOXES)
        return SAVE_SHORT;
    for (i = 0; i < NBOXES; i++) {      /* (nor do we: one like that, and none of them is touched) */
        p = from + 8u + i * (1u + CREATION_BYTES);
        if (*p == 1u && newer(p + 1, from[4]))
            return SAVE_NEWER;
    }
    for (i = 0; i < NBOXES; i++) {
        p = from + 8u + i * (1u + CREATION_BYTES);
        full[i] = r8(&p) == 1u && get(&p, &box[i]) && version_of(&box[i]) <= from[4];      /* (one bad box does not cost the others) */
    }
    return SAVE_OK;
}

uint32_t place_write(const creation_t *c, const prefs_t *pr, uint8_t *to)
{
    uint8_t *p = to;
    w32(&p, TAG_PLACE);
    w8(&p, version_of(c));
    w8(&p, pr->asleep);
    w16(&p, pr->tried);
    w8(&p, pr->moods_off);
    w8(&p, 0);
    w16(&p, 0);
    put(&p, c);
    return (uint32_t)(p - to);
}

int place_read(const uint8_t *from, uint32_t n, creation_t *c, prefs_t *pr, const uint8_t *feels)
{
    static creation_t t;
    prefs_t q;
    const uint8_t *p = from + 5;
    uint32_t tag = tag_of(from, n);
    if (tag == TAG_DEV && n == DEV_BYTES) {
        if (!dev_get(from, &t, &q, feels))
            return SAVE_BOUNDS;
        if (!t.ph.caught)                /* (it only noted a loop when that was caught: otherwise the seed's own) */
            creation_fresh(&t, feels[t.vibe]);
    } else {
        if (tag != TAG_PLACE)
            return SAVE_FOREIGN;
        if (from[4] > SAVE_VERSION)
            return SAVE_NEWER;
        if (n != PLACE_BYTES)
            return SAVE_SHORT;
        q.asleep = r8(&p);
        q.tried = r16(&p);
        q.moods_off = r8(&p);
        p = from + 12;
        if (newer(p, from[4]))
            return SAVE_NEWER;
        if (q.asleep > 1u || q.moods_off > 1u || !get(&p, &t) || version_of(&t) != from[4])
            return SAVE_BOUNDS;
    }
    *c = t;
    *pr = q;
    return SAVE_OK;
}

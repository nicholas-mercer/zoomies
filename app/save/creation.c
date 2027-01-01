/* SPDX-License-Identifier: GPL-3.0-only */
#include "creation.h"

#define TAG(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
#define TAG_FILE TAG('Z', 'O', 'O', 'M')
#define TAG_BOXES TAG('Z', 'B', 'O', 'X')
#define TAG_PLACE TAG('Z', 'S', 'E', 'T')
#define TAG_SOUND TAG('Z', 'S', 'N', 'D')
#define TAG_DEV 0x5A4D3036u              /* the builds before version 1 */
_Static_assert(BOXES_BYTES <= 3840u, "all the boxes are one object of flash (PLAT_STORE_MAX)");
_Static_assert(sizeof(creation_t) >= BOX_BYTES, "a box that can't be read is kept where a creation would be");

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
    uint32_t i;
    if (c->vibe >= SAVE_VIBES || c->zoom > 100u || c->bpm10 < 400u || c->bpm10 > 2200u || c->key > 11u || c->mood >= NMOODS || c->swing > 100u || c->own > 1u
        || c->octave < -2 || c->octave > 2)
        return 0;
    for (i = 0; i < NPARAM; i++)
        if (c->p[i] > 100u)
            return 0;
    return music_good(&c->ph);
}

void creation_fresh(creation_t *c, uint32_t world)
{
    static music_t m;                    /* (main loop only) */
    music_init(&m, c->ph.seed);
    m.feel = (uint8_t)world;
    m.bed = c->ph.bed;
    m.song = c->ph.song;
    m.cheer = c->ph.cheer;
    music_seed(&m, c->ph.seed);
    music_take(&m, &c->ph);
    c->p[P_TANGLE] = c->ph.tan[PAT_TUNE];        /* (what the two knobs say) */
    c->p[P_LEASH] = (uint8_t)(c->ph.len[PAT_TUNE] * 100u / music_most(PAT_TUNE));
}

/* 160 of steps, 8 of chords, 32 of knobs, and 38 of everything else */
static void put(uint8_t **p, const creation_t *c)
{
    const phrase_t *h = &c->ph;
    uint32_t i;
    w32(p, h->seed);
    w32(p, h->bars);
    w16(p, c->bpm10);
    w8(p, c->vibe);
    w8(p, c->zoom);
    w8(p, c->key | (uint32_t)c->mood << 4);
    w8(p, c->swing);
    w8(p, (uint32_t)(c->octave + 2) | (uint32_t)c->own << 3 | (uint32_t)h->caught << 4 | (uint32_t)h->held << 5 | (uint32_t)h->song << 6 | (uint32_t)h->mine << 7);
    w8(p, h->bed | (uint32_t)h->out << 4);
    w8(p, h->section | (uint32_t)h->left << 3 | (uint32_t)h->led << 7);
    w8(p, h->cheer);
    w8(p, h->zed | (uint32_t)h->g << 4);
    w8(p, h->dog | (uint32_t)h->made << 4);
    w8(p, h->cbar | (uint32_t)(h->pace == 4u ? 2u : h->pace - 1u) << 5);
    w8(p, h->chapter);
    for (i = 0; i < NPATS; i++) {
        w8(p, h->len[i]);
        w8(p, h->tan[i]);
    }
    for (i = 0; i < 3u; i++)
        w8(p, h->pos[i]);
    w8(p, h->gen[0] | (uint32_t)h->gen[1] << 4);
    w8(p, h->gen[2] | (uint32_t)h->gen[3] << 4);
    for (i = 0; i < 3u; i++)
        w8(p, 0);                        /* room for something nobody has thought of yet */
    for (i = 0; i < MUS_WAYS; i++)
        w8(p, h->way[i] | (uint32_t)h->away[i] << 4);
    for (i = 0; i < PAT_CELLS; i++)
        w8(p, h->cur[i]);
    for (i = 0; i < PAT_CELLS; i++)
        w8(p, h->home[i]);
    for (i = 0; i < NPARAM; i++)
        w8(p, c->p[i]);
}

static int get(const uint8_t **p, creation_t *c)         /* 0: out of bounds */
{
    phrase_t *h = &c->ph;
    uint32_t i, b, odd = 0;
    *c = (creation_t){0};                /* (so two that say the same are the same) */
    h->seed = r32(p);
    h->bars = r32(p);
    c->bpm10 = r16(p);
    c->vibe = r8(p);
    c->zoom = r8(p);
    b = r8(p);
    c->key = b & 15u;
    c->mood = (uint8_t)(b >> 4);
    c->swing = r8(p);
    b = r8(p);
    c->octave = (int8_t)((int32_t)(b & 7u) - 2);
    c->own = b >> 3 & 1u;
    h->caught = b >> 4 & 1u;
    h->held = b >> 5 & 1u;
    h->song = b >> 6 & 1u;
    h->mine = (uint8_t)(b >> 7);
    b = r8(p);
    h->bed = b & 15u;
    h->out = (uint8_t)(b >> 4);
    b = r8(p);
    h->section = b & 7u;
    h->left = b >> 3 & 15u;
    h->led = (uint8_t)(b >> 7);
    h->cheer = r8(p);
    b = r8(p);
    h->zed = b & 15u;
    h->g = (uint8_t)(b >> 4);
    b = r8(p);
    h->dog = b & 15u;
    h->made = (uint8_t)(b >> 4);
    b = r8(p);
    h->cbar = b & 31u;
    h->pace = (uint8_t)(1u << (b >> 5));
    h->chapter = r8(p);
    for (i = 0; i < NPATS; i++) {
        h->len[i] = r8(p);
        h->tan[i] = r8(p);
    }
    for (i = 0; i < 3u; i++)
        h->pos[i] = r8(p);
    b = r8(p);
    h->gen[0] = b & 15u;
    h->gen[1] = (uint8_t)(b >> 4);
    b = r8(p);
    h->gen[2] = b & 15u;
    h->gen[3] = (uint8_t)(b >> 4);
    for (i = 0; i < 3u; i++)
        odd |= r8(p);
    for (i = 0; i < MUS_WAYS; i++) {
        b = r8(p);
        h->way[i] = b & 15u;
        h->away[i] = (uint8_t)(b >> 4);
    }
    for (i = 0; i < PAT_CELLS; i++)
        h->cur[i] = r8(p);
    for (i = 0; i < PAT_CELLS; i++)
        h->home[i] = r8(p);
    for (i = 0; i < NPARAM; i++)
        c->p[i] = r8(p);
    return !odd && (!h->song || h->left) && creation_good(c);
}

static uint32_t tag_of(const uint8_t *p, uint32_t n) { return n < 8u ? 0u : r32(&p); }
static int whose(uint32_t version, uint32_t engine)      /* is that a version this one reads? Of the engine, only what a later build could mean by it */
{
    return version < SAVE_VERSION ? SAVE_OLDER : version > SAVE_VERSION || engine > SAVE_ENGINE ? SAVE_NEWER : engine < SAVE_ENGINE ? SAVE_BOUNDS : SAVE_OK;
}

uint32_t file_write(const creation_t *c, uint8_t *to)
{
    uint8_t *p = to;
    w32(&p, TAG_FILE);
    w8(&p, SAVE_VERSION);
    w8(&p, SAVE_ENGINE);
    w16(&p, CREATION_BYTES);
    put(&p, c);
    w32(&p, save_crc(to, 8u + CREATION_BYTES));
    return (uint32_t)(p - to);
}

int file_read(const uint8_t *from, uint32_t n, creation_t *c)
{
    const uint8_t *p = from + 6;
    static creation_t t;
    uint32_t len;
    int is;
    if (n < 12u)
        return SAVE_SHORT;
    if (tag_of(from, n) != TAG_FILE)
        return SAVE_FOREIGN;
    len = r16(&p);
    if (n < 12u + len)
        return SAVE_SHORT;
    p = from + 8u + len;
    if (n != 12u + len || r32(&p) != save_crc(from, 8u + len))
        return SAVE_DAMAGED;
    is = whose(from[4], from[5]);
    if (is != SAVE_OK)
        return from[4] ? is : SAVE_BOUNDS;
    if (len != CREATION_BYTES)
        return SAVE_BOUNDS;
    p = from + 8;
    if (!get(&p, &t))
        return SAVE_BOUNDS;
    *c = t;
    return SAVE_OK;
}

/* A sound note. Everything in it is checked before any of it is believed, as with a creation: one byte wrong and it is none of it */
_Static_assert(SOUND_KNOBS == 28u && SOUND_BYTES == 48u, "docs/contracts/sound-only.md has the bytes written out");
int sound_is(const uint8_t *from, uint32_t n) { return tag_of(from, n) == TAG_SOUND; }
uint32_t sound_sum(const uint8_t *p) { return save_crc(p, SOUND_KNOBS); }

uint32_t sound_write(const sound_ask_t *a, uint8_t *to)
{
    uint8_t *p = to;
    uint32_t i;
    w32(&p, TAG_SOUND);
    w8(&p, SOUND_VERSION);
    w8(&p, SAVE_ENGINE);
    w16(&p, SOUND_BYTES - 12u);
    w8(&p, a->world);
    w8(&p, a->flags);
    w16(&p, 0);
    w32(&p, a->base);
    for (i = 0; i < SOUND_KNOBS; i++)
        w8(&p, a->p[i]);
    w32(&p, save_crc(to, SOUND_BYTES - 4u));
    return (uint32_t)(p - to);
}

int sound_read(const uint8_t *from, uint32_t n, sound_ask_t *a)
{
    const uint8_t *p = from + 6;
    sound_ask_t t;
    uint32_t len, i;
    if (n < 12u)
        return SAVE_SHORT;
    if (!sound_is(from, n))
        return SAVE_FOREIGN;
    len = r16(&p);
    if (n < 12u + len)
        return SAVE_SHORT;
    p = from + 8u + len;
    if (n != 12u + len || r32(&p) != save_crc(from, 8u + len))
        return SAVE_DAMAGED;
    if (from[4] != SOUND_VERSION || from[5] != SAVE_ENGINE)       /* (a sound is the engine's: another engine's numbers are another sound) */
        return from[4] > SOUND_VERSION || from[5] > SAVE_ENGINE ? SAVE_NEWER : from[4] ? SAVE_OLDER : SAVE_BOUNDS;
    if (len != SOUND_BYTES - 12u)
        return SAVE_BOUNDS;
    p = from + 8;
    t.world = r8(&p);
    t.flags = r8(&p);
    if (t.world >= SAVE_VIBES || (t.flags & ~SOUND_KEEP) || r16(&p))
        return SAVE_BOUNDS;
    t.base = r32(&p);
    for (i = 0; i < SOUND_KNOBS; i++)
        if ((t.p[i] = r8(&p)) > 100u)
            return SAVE_BOUNDS;
    *a = t;
    return SAVE_OK;
}

int sound_fits(const sound_ask_t *a, const creation_t *now)
{
    return a->world != now->vibe ? SOUND_ELSEWHERE : a->base != sound_sum(now->p) ? SOUND_MOVED : SOUND_FITS;
}

uint32_t boxes_write(const creation_t *box, const uint8_t *full, uint8_t *to)
{
    uint8_t *p = to;
    uint32_t i, k;
    w32(&p, TAG_BOXES);
    w8(&p, SAVE_VERSION);
    w8(&p, NBOXES);
    w16(&p, CREATION_BYTES);
    for (i = 0; i < NBOXES; i++) {
        if (full[i] == BOX_ODD) {        /* just as it was found */
            const uint8_t *q = (const uint8_t *)&box[i];
            for (k = 0; k < BOX_BYTES; k++)
                w8(&p, q[k]);
            continue;
        }
        w8(&p, full[i] != 0u);
        if (full[i])
            put(&p, &box[i]);
        else
            for (k = 0; k < CREATION_BYTES; k++)
                w8(&p, 0);
    }
    return (uint32_t)(p - to);
}

int boxes_read(const uint8_t *from, uint32_t n, creation_t *box, uint8_t *full)
{
    const uint8_t *p;
    uint32_t i;
    for (i = 0; i < NBOXES; i++)
        full[i] = 0;
    if (tag_of(from, n) == TAG_DEV)
        return SAVE_OLDER;
    if (tag_of(from, n) != TAG_BOXES)
        return SAVE_FOREIGN;
    if (from[4] != SAVE_VERSION)
        return from[4] < SAVE_VERSION ? SAVE_OLDER : SAVE_NEWER;
    p = from + 6;
    if (n != BOXES_BYTES || from[5] != NBOXES || r16(&p) != CREATION_BYTES)
        return SAVE_SHORT;
    for (i = 0; i < NBOXES; i++) {
        p = from + 8u + i * (1u + CREATION_BYTES);
        full[i] = r8(&p) == 1u && get(&p, &box[i]);      /* (one bad box does not cost the others) */
        if (!full[i]) {
            uint8_t *q = (uint8_t *)&box[i];
            uint32_t k, any = 0;
            p = from + 8u + i * BOX_BYTES;
            for (k = 0; k < BOX_BYTES; k++)
                any |= q[k] = p[k];
            full[i] = any ? BOX_ODD : BOX_EMPTY;
        }
    }
    return SAVE_OK;
}

uint32_t place_write(const creation_t *c, const prefs_t *pr, uint8_t *to)
{
    uint8_t *p = to;
    w32(&p, TAG_PLACE);
    w8(&p, SAVE_VERSION);
    w8(&p, pr->asleep);
    w16(&p, pr->tried);
    w8(&p, pr->moods_off);
    w8(&p, SAVE_ENGINE);
    w8(&p, pr->notes);
    w8(&p, 0);
    put(&p, c);
    return (uint32_t)(p - to);
}

int place_read(const uint8_t *from, uint32_t n, creation_t *c, prefs_t *pr)
{
    static creation_t t;
    prefs_t q;
    const uint8_t *p = from + 5;
    int is;
    if (tag_of(from, n) == TAG_DEV)
        return SAVE_OLDER;
    if (tag_of(from, n) != TAG_PLACE)
        return SAVE_FOREIGN;
    if (n < 12u)
        return SAVE_SHORT;
    is = whose(from[4], from[4] == SAVE_VERSION ? from[9] : SAVE_ENGINE);
    if (is != SAVE_OK)
        return is;
    if (n != PLACE_BYTES)
        return SAVE_SHORT;
    q.asleep = r8(&p);
    q.tried = r16(&p);
    q.moods_off = r8(&p);
    p++;                                 /* (the engine: whose) */
    q.notes = r8(&p);
    p = from + 12;
    if (q.asleep > 1u || q.moods_off > 1u || q.notes >= NNOTES_IN || !get(&p, &t))
        return SAVE_BOUNDS;
    *c = t;
    *pr = q;
    return SAVE_OK;
}

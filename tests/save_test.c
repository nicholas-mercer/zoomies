/* SPDX-License-Identifier: GPL-3.0-only */
/* What is kept comes back: a caught loop plays the same notes, at the same loudness, at the same moments, by the same players,
 * after a file, a box or a restart; old saves still open; what is damaged never does; and a write cut short anywhere leaves
 * the old boxes or the new ones, whole. The flash is base/device/storage.c itself on a pretend chip. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/app.h"
#include "../app/vibes.h"
#include "../app/save/creation.h"
#include "../app/pets/pets.h"

static uint8_t nor[0x100000];
static int programs_left = -1;           /* the power goes after this many */
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off)
{
    if (programs_left == 0)
        return -9;
    memset(nor + off, 0xFF, 4096);
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    uint32_t i;
    if (programs_left == 0)
        return -9;
    programs_left -= programs_left > 0;
    for (i = 0; i < n; i++)
        nor[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
#include "../base/device/storage.c"

#define GOLDEN 0x658c63f3u
static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 15) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)

static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 4) % n; }

typedef struct { uint32_t t; mevent_t e; } heard_t;
#define MOST 30000u
static heard_t a[MOST], b[MOST];

static uint32_t cycle(const music_t *m)  /* steps until a caught loop is back where it was: its own length against eight bars */
{
    uint32_t len = music_length(m), n = len;
    while (n % 128u)
        n += len;
    return n;
}

static uint32_t tape(music_t *m, uint32_t steps, heard_t *to)
{
    uint32_t t, i, n = 0;
    for (t = 0; t < steps * MUS_TICKS; t++) {
        m->nev = 0;
        music_tick(m);
        for (i = 0; i < m->nev && n < MOST; i++)
            if (m->ev[i].kind != EV_BEAT) {
                memset(&to[n], 0, sizeof to[n]);
                to[n].t = t;
                to[n++].e = m->ev[i];
            }
    }
    return n;
}

static void controls(music_t *m, const creation_t *c)    /* as play_take does, without the sound */
{
    uint32_t i;
    m->feel = PROFILE[LOOK_FIRST][c->vibe].feel;
    m->bass = PROFILE[LOOK_FIRST][c->vibe].bass;
    m->zoom = c->zoom;
    m->octave = c->octave;
    m->root = (uint8_t)(c->key > 6u ? 36u + c->key : 48u + c->key);
    m->mood = c->mood;
    m->swing = c->swing;
    for (i = 0; i < NCHAOS; i++)
        m->chaos[i] = c->p[P_TANGLE + i];
}

static void load(music_t *m, const creation_t *c)
{
    controls(m, c);
    music_put(m, &c->ph);
}

static void some(creation_t *c, uint32_t n)      /* any creation at all */
{
    uint32_t i;
    memset(c, 0, sizeof *c);
    c->vibe = (uint8_t)(n % SAVE_FIRST_VIBES);
    c->zoom = (uint8_t)rnd(101);
    c->bpm10 = (uint16_t)(400u + rnd(1801));
    c->key = (uint8_t)rnd(12);
    c->mood = (uint8_t)rnd(NMOODS);
    c->swing = (uint8_t)rnd(101);
    c->own = (uint8_t)rnd(2);
    c->octave = (int8_t)((int32_t)rnd(5) - 2);
    for (i = 0; i < NPARAM; i++)
        c->p[i] = (uint8_t)rnd(101);
    if (n % 3u == 0u)
        c->p[P_LEASH] = 100;
    c->ph.seed = n * 7919u + 1u;
    c->ph.song = n % 4u != 3u;
    creation_fresh(c, PROFILE[LOOK_FIRST][c->vibe].feel);
}

/* play for a while with everybody at it, catch it, and compare what is heard with what comes back */
static void round_trips(void)
{
    static music_t m, other;
    creation_t c, got, bare;
    uint8_t f[FILE_BYTES];
    uint32_t n, i, t, na, nb, tunes = 0, seed_differs = 0, old_differs = 0, notes = 0, yarn = 0, longest = 0;
    for (n = 1; n <= 240u; n++) {
        uint32_t play;
        rs = n * 2654435761u | 1u;
        some(&c, n);
        c.ph.ways = n % 3u ? WAYS_NOW : 0;       /* old ones and new ones */
        creation_fresh(&c, PROFILE[LOOK_FIRST][c.vibe].feel);
        music_init(&m, 99);
        load(&m, &c);
        m.cheer_next = (uint8_t)rnd(256);
        play = (20u * 16u + rnd(60u * 16u)) * MUS_TICKS;         /* whole steps, not whole bars */
        for (t = 0; t < play; t++) {
            if (t % 211u == 0u) {
                uint32_t what = rnd(12);
                if (what < 3u)
                    music_drop(&m, rnd(16));
                else if (what == 3u)
                    music_call(&m, rnd(4));
                else if (what == 4u && n % 5u == 0u)
                    music_charge(&m);
                else if (what == 5u)
                    m.cheer_next = (uint8_t)rnd(256);
            }
            m.nev = 0;
            music_tick(&m);
        }
        music_catch(&m, 1);
        if (n % 2u) {                            /* and yarn thrown into the caught loop: that stays */
            music_drop(&m, rnd(16));
            for (t = 0; t < 3u * MUS_TICKS; t++) {
                m.nev = 0;
                music_tick(&m);
            }
            music_drop(&m, rnd(16));
        }
        if (n % 7u == 0u)
            music_charge(&m);                    /* the dog comes and goes; the loop is as it was after him */
        tape(&m, 160, a);                        /* what is in the air lands, what is stirred up settles */
        for (t = 0; t < cycle(&m) && m.now % (cycle(&m) * MUS_TICKS); t++)
            tape(&m, 1, a);                      /* the boundary: the top of the loop */
        c.ph.bed = m.bed;
        music_take(&m, &c.ph);
        c.zoom = m.zoom;
        t = cycle(&m);
        na = tape(&m, t, a);
        nb = tape(&m, t, b);
        NEED(na == nb && !memcmp(a, b, na * sizeof a[0]), "creation %u: a caught loop did not stand still", n);
        NEED(file_write(&c, f) == FILE_BYTES, "a file is not FILE_BYTES");
        NEED(file_read(f, sizeof f, &got) == SAVE_OK, "creation %u does not come back", n);
        music_init(&other, n * 31u);             /* somewhere else entirely, with things going on */
        other.song = n & 1u;
        other.bed = 5;
        music_drop(&other, 3);
        tape(&other, 37, b);
        load(&other, &got);
        music_top(&other);
        nb = tape(&other, t, b);
        NEED(na == nb && !memcmp(a, b, na * sizeof a[0]), "creation %u: not what was heard (%u events, %u back)", n, na, nb);
        tunes++;
        notes += na;
        longest = t > longest ? t : longest;
        for (i = 0; i < MUS_STEPS; i++)
            yarn += c.ph.keep[i] != 0;
        bare = c;                                /* a seed is not a creation: from the seed alone it is another tune */
        creation_fresh(&bare, PROFILE[LOOK_FIRST][c.vibe].feel);
        bare.ph.caught = bare.ph.held = 1;
        bare.ph.out = c.ph.out;
        bare.ph.section = c.ph.section;
        load(&other, &bare);
        music_top(&other);
        nb = tape(&other, t, b);
        seed_differs += na != nb || memcmp(a, b, na * sizeof a[0]);
        for (i = 0; i < MUS_STEPS; i++) {        /* nor were the old saves' pitches and ranks enough */
            bare.ph.hook[i].deg = c.ph.hook[i].deg;
            bare.ph.hook[i].rank = c.ph.hook[i].rank;
        }
        load(&other, &bare);
        music_top(&other);
        nb = tape(&other, t, b);
        old_differs += na != nb || memcmp(a, b, na * sizeof a[0]);
    }
    NEED(seed_differs * 10u > tunes * 9u, "only %u of %u differ from their seed: this test proves nothing", seed_differs, tunes);
    printf("  %u caught loops come back event for event (%u events, %u stitches of yarn, loops of up to %u bars)\n", tunes, notes, yarn, longest / 16u);
    printf("  from the seed alone %u of them would be another tune, from what was kept before %u\n", seed_differs, old_differs);
}

/* CATCH and the song: the part is held with the loop, goes on when it is let go, and arranges the loop when asked to */
static void held_parts(void)
{
    static music_t m;
    uint32_t n, t, moved;
    for (n = 1; n <= 40u; n++) {
        uint32_t part, out;
        music_init(&m, n);
        music_song(&m, 1);
        tape(&m, (n * 5u) * 16u, a);
        for (t = 0; t < 16u && m.charge; t++)
            tape(&m, 16, a);
        part = m.section;
        out = m.out;
        music_catch(&m, 1);
        tape(&m, 40u * 16u, a);
        NEED(m.section == part && m.out == out && !m.charge, "song %u: the part moved under a caught loop", n);
        music_charge(&m);                        /* he may be called: afterwards it is as it was */
        tape(&m, 8u * 16u, a);
        NEED(m.out == out && m.section == part, "song %u: after the dog it was not the same", n);
        music_catch(&m, 0);
        for (t = 0, moved = 0; t < 12u; t++) {
            tape(&m, 16, a);
            moved |= m.section != part;
        }
        NEED(moved, "song %u: let go, the song did not go on", n);
        music_catch(&m, 1);
        music_song(&m, 1);
        part = m.section;
        for (t = 0, moved = 0; t < 12u; t++) {
            tape(&m, 16, a);
            moved |= m.section != part;
        }
        NEED(moved && m.caught, "song %u: asked for, it did not arrange the caught loop", n);
    }
}

/* a change to how a seed sounds would change everyone's boxes without a word: this fails first. If you meant to, raise
 * SAVE_VERSION and keep the old way for the old saves */
static void golden(void)
{
    static music_t m;
    creation_t c;
    uint32_t i, n, h = 0;
    rs = 77;
    for (i = 0; i < 24u; i++) {
        some(&c, i);
        c.ph.caught = c.ph.held = 1;
        c.ph.round = i * 3u;
        c.ph.cheer = (uint8_t)(i * 37u);
        music_init(&m, 1);
        load(&m, &c);
        music_top(&m);
        n = tape(&m, 256, a);
        h ^= save_crc((const uint8_t *)a, n * sizeof a[0]) + i;
    }
    NEED(h == GOLDEN, "saved creations would sound different now (%08x): see golden() in this file", h);
}

static void bad_files(void)
{
    creation_t c, got;
    uint8_t f[FILE_BYTES + 8], g[FILE_BYTES + 8];
    uint32_t n, i, bounds = 0;
    rs = 5;
    some(&c, 11);
    c.ph.caught = c.ph.held = 1;
    file_write(&c, f);
    memset(&got, 0x5A, sizeof got);
    for (n = 0; n < FILE_BYTES; n++)
        NEED(file_read(f, n, &got) != SAVE_OK, "a file of %u bytes was taken", n);
    memcpy(g, f, sizeof f);
    NEED(file_read(g, FILE_BYTES + 1u, &got) != SAVE_OK, "a file with something behind it was taken");
    for (n = 0; n < FILE_BYTES * 8u; n++) {
        memcpy(g, f, sizeof f);
        g[n / 8u] ^= (uint8_t)(1u << n % 8u);
        NEED(file_read(g, FILE_BYTES, &got) != SAVE_OK, "bit %u wrong, and taken", n);
    }
    for (n = 0; n < 60000u; n++) {               /* nonsense with a good checksum: turned away, or good */
        uint32_t crc, k = 1u + rnd(3);
        memcpy(g, f, sizeof f);
        while (k--)
            g[8u + rnd(CREATION_BYTES)] = (uint8_t)rnd(256);
        crc = save_crc(g, 8u + CREATION_BYTES);
        for (i = 0; i < 4u; i++)
            g[8u + CREATION_BYTES + i] = (uint8_t)(crc >> (8u * i));
        got = c;
        if (file_read(g, FILE_BYTES, &got) == SAVE_OK)
            NEED(creation_good(&got), "nonsense was taken");
        else {
            bounds++;
            NEED(!memcmp(&got, &c, sizeof c), "turned away, and yet something changed");
        }
    }
    memcpy(g, f, sizeof f);
    g[4] = SAVE_VERSION + 1u;
    n = save_crc(g, 8u + CREATION_BYTES);
    for (i = 0; i < 4u; i++)
        g[8u + CREATION_BYTES + i] = (uint8_t)(n >> (8u * i));
    NEED(file_read(g, FILE_BYTES, &got) == SAVE_NEWER, "a later version is not told apart");
    NEED(file_read((const uint8_t *)"not a song at all", 17, &got) == SAVE_FOREIGN, "anything goes");
    printf("  %u damaged files turned away, and %u with nonsense under a good checksum\n", FILE_BYTES * 9u, bounds);
}

static uint32_t seal(uint8_t *f)         /* good again, whatever is in it */
{
    uint32_t i, crc = save_crc(f, 8u + CREATION_BYTES);
    for (i = 0; i < 4u; i++)
        f[8u + CREATION_BYTES + i] = (uint8_t)(crc >> (8u * i));
    return FILE_BYTES;
}

/* docs/implementation/COMPATIBILITY.md: how it is played is in the creation. One made as v1.1.0-beta1 made them is written as it wrote them;
 * with a way this build does not know, nothing is opened, nothing is changed, and nothing takes it for an empty box */
static void its_ways(const uint8_t *feels)
{
    static creation_t box[NBOXES], got[NBOXES];
    static uint8_t b[BOXES_BYTES];
    uint8_t f[FILE_BYTES], full[NBOXES] = {0}, back[NBOXES];
    const uint32_t at = 8u + 20u;
    creation_t c, d, was;
    prefs_t p = {0, 0, 0}, q;
    uint32_t i, n, bit;
    rs = 21;
    some(&c, 4);
    c.ph.ways = 0;
    file_write(&c, f);
    NEED(f[4] == 1u && !f[at], "an old tune is not written as version 1");
    f[at] = 1;
    NEED(file_read(f, seal(f), &d) == SAVE_BOUNDS, "version 1 with ways was taken");
    f[at] = 0;
    f[4] = 2;
    NEED(file_read(f, seal(f), &d) == SAVE_BOUNDS, "version 2 without any was taken");
    c.ph.ways = WAYS_NOW;
    file_write(&c, f);
    NEED(f[4] == 2u && f[at] == WAYS_NOW && file_read(f, FILE_BYTES, &d) == SAVE_OK && d.ph.ways == WAYS_NOW, "a new tune does not come back with its ways");
    memset(&was, 0x5A, sizeof was);
    for (bit = 0; bit < 8u; bit++) {
        if (WAYS_KNOWN >> bit & 1u)
            continue;
        file_write(&c, f);
        f[at] |= (uint8_t)(1u << bit);
        d = was;
        NEED(file_read(f, seal(f), &d) == SAVE_NEWER && !memcmp(&d, &was, sizeof d), "way %u is not told apart, or something changed", bit);
        n = place_write(&c, &p, b);
        b[12u + 20u] |= (uint8_t)(1u << bit);
        NEED(place_read(b, n, &d, &q, feels) == SAVE_NEWER && !memcmp(&d, &was, sizeof d), "your place, in way %u, is not told apart", bit);
    }
    file_write(&c, f);
    for (i = at + 1u; i < at + 4u; i++) {
        f[i] = 1;
        NEED(file_read(f, seal(f), &d) == SAVE_BOUNDS, "spare byte %u is not looked at", i);
        f[i] = 0;
    }
    for (i = 0; i < NBOXES; i++) {
        some(&box[i], i);
        full[i] = i % 5u != 1u;
    }
    n = boxes_write(box, full, b);
    NEED(b[4] == 1u, "only old tunes, and yet the boxes are not version 1");
    box[1].ph.ways = WAYS_NOW;                   /* (nothing is in that one) */
    boxes_write(box, full, b);
    NEED(b[4] == 1u, "an empty box made them version 2");
    box[7].ph.ways = WAYS_NOW;
    boxes_write(box, full, b);
    NEED(b[4] == 2u, "one new tune, and the boxes still say version 1: v1.1.0-beta1 would throw it away");
    NEED(boxes_read(b, n, got, back, feels) == SAVE_OK && !memcmp(full, back, sizeof full), "old and new do not lie side by side");
    for (i = 0; i < NBOXES; i++)
        NEED(!full[i] || got[i].ph.ways == (i == 7u ? WAYS_NOW : 0u), "box %u has other ways now", i);
    b[8u + 7u * (1u + CREATION_BYTES) + 1u + 20u] |= 0x80u;
    NEED(boxes_read(b, n, got, back, feels) == SAVE_NEWER, "a box in a later way is not told apart");
    for (i = 0; i < NBOXES; i++)
        NEED(!back[i], "box %u is open all the same", i);
}

static uint32_t slurp(const char *name, uint8_t *to, uint32_t max)
{
    char path[200];
    FILE *f;
    uint32_t n;
    snprintf(path, sizeof path, "tests/fixtures/%s", name);
    f = fopen(path, "rb");
    if (!f) {
        NEED(0, "no %s (run from the repository)", path);
        return 0;
    }
    n = (uint32_t)fread(to, 1, max, f);
    fclose(f);
    return n;
}

/* saves written by the build before this format (commit 04a3626, in the simulator) */
static void old_saves(const uint8_t *feels)
{
    static creation_t box[NBOXES];
    uint8_t f[4000], full[NBOXES];
    creation_t c;
    prefs_t p;
    uint32_t n = slurp("dev0-settings.bin", f, sizeof f), i, k, count = 0;
    NEED(place_read(f, n, &c, &p, feels) == SAVE_OK, "the old settings do not open");
    NEED(c.vibe == f[10] && c.zoom == f[11] && c.bpm10 == (f[8] | f[9] << 8) && c.octave == 1 && c.ph.caught == 1 && !c.ph.held && c.ph.bed == f[19]
         && !memcmp(c.p, f + 85, NPARAM) && p.tried == (f[118] | f[119] << 8), "the old settings came back changed");
    for (i = 0; i < MUS_STEPS; i++)
        NEED(c.ph.hook[i].deg == (int8_t)f[21 + i] && c.ph.hook[i].rank == f[53 + i] && c.ph.hook[i].vel, "stitch %u of the old loop", i);
    f[10] = 77;
    NEED(place_read(f, n, &c, &p, feels) != SAVE_OK, "an old save with no such vibe was taken");
    n = slurp("dev0-boxes.bin", f, sizeof f);
    NEED(boxes_read(f, n, box, full, feels) == SAVE_OK, "the old boxes do not open");
    for (i = 0; i < NBOXES; i++) {
        count += full[i];
        for (k = 0; full[i] && k < MUS_STEPS; k++)
            NEED(box[i].ph.hook[k].deg == (int8_t)f[i * 120u + 21u + k], "box %u changed", i);
    }
    NEED(count == 2u && full[0] && full[9], "%u old boxes, not 2", count);
}

static void flash(const uint8_t *feels)
{
    static creation_t one[NBOXES], two[NBOXES], got[NBOXES];
    static uint8_t f1[4000], f2[4000], in[4000];
    static const uint32_t MAP[OBJ_NOBJ] = APP_STORE_MAP;
    uint8_t full[NBOXES], back[NBOXES], pb[PETS_BYTES];
    prefs_t p = {1, 1, 0x1234}, q;
    pets_t pets = {{1, 40, 999, 7}, 123456, 3, 2, 1, 9}, pets2;
    creation_t c, d;
    uint32_t i, k, n, cut, olds = 0, news = 0;
    memset(nor, 0xFF, sizeof nor);
    for (i = 0; i < OBJ_NOBJ; i++) {
        NEED(MAP[i] % 4096u == 0u && ((MAP[i] >= PLAT_DATA_LO && MAP[i] + 8192u <= PLAT_DATA_HI) || MAP[i] == 0xFC000u), "object %u is not where objects may be", i);
        for (k = 0; k < i; k++)
            NEED(MAP[i] >= MAP[k] + 8192u || MAP[k] >= MAP[i] + 8192u, "objects %u and %u share flash", i, k);
    }
    NEED(BOXES_BYTES <= PLAT_STORE_MAX && PLACE_BYTES <= PLAT_STORE_MAX, "too big for flash");
    rs = 3;
    for (i = 0; i < NBOXES; i++) {
        some(&one[i], i);
        some(&two[i], i + 50u);
        full[i] = i != 4u;
    }
    n = boxes_write(one, full, f1);
    NEED(n == BOXES_BYTES && boxes_write(two, full, f2) == n, "the boxes are not BOXES_BYTES");
    NEED(st_save(OBJ_BOXES, f1, n) == 0, "the boxes were not saved");
    for (cut = 0; cut <= 14u; cut++) {           /* the power goes at every page of the next save */
        int len;
        memset(nor + MAP[OBJ_BOXES], 0xFF, 8192);
        st_save(OBJ_BOXES, f1, n);
        programs_left = (int)cut;
        st_save(OBJ_BOXES, f2, n);
        programs_left = -1;
        len = st_load(OBJ_BOXES, in, sizeof in);
        NEED(len == (int)n && (!memcmp(in, f1, n) || !memcmp(in, f2, n)), "power gone after %u pages: neither the old boxes nor the new", cut);
        olds += !memcmp(in, f1, n);
        news += !memcmp(in, f2, n);
        NEED(boxes_read(in, (uint32_t)len, got, back, feels) == SAVE_OK && !memcmp(back, full, sizeof full), "and they do not open");
    }
    NEED(olds && news, "the power was never cut in the middle (%u old, %u new)", olds, news);
    f1[8u + 3u * (1u + CREATION_BYTES) + 1u + 10u] = 200;       /* one bad box does not cost the others */
    NEED(boxes_read(f1, n, got, back, feels) == SAVE_OK && !back[3] && back[2] && back[5], "one bad box spoiled the rest");
    f1[4] = SAVE_VERSION + 1u;
    NEED(boxes_read(f1, n, got, back, feels) == SAVE_NEWER, "a later version's boxes are not told apart");
    some(&c, 9);
    n = place_write(&c, &p, in);
    NEED(n == PLACE_BYTES && place_read(in, n, &d, &q, feels) == SAVE_OK && q.asleep && q.moods_off && q.tried == 0x1234u, "your place does not come back");
    file_write(&c, f1);
    file_write(&d, f2);
    NEED(!memcmp(f1, f2, FILE_BYTES), "your place came back changed");
    pets_write(&pets, pb);
    NEED(pets_read(pb, sizeof pb, &pets2) == 1 && !memcmp(&pets, &pets2, sizeof pets), "they do not know you any more");
    printf("  the power cut at every page of a save: the old boxes %u times, the new ones %u, never anything else\n", olds, news);
    printf("  in flash: your place %u bytes, the boxes %u, the household %u, of %u each\n", PLACE_BYTES, BOXES_BYTES, PETS_BYTES, PLAT_STORE_MAX);
}

int main(void)
{
    uint8_t feels[SAVE_FIRST_VIBES];
    uint32_t i;
    for (i = 0; i < SAVE_FIRST_VIBES; i++)
        feels[i] = PROFILE[LOOK_FIRST][i].feel;
    round_trips();
    held_parts();
    golden();
    bad_files();
    old_saves(feels);
    its_ways(feels);
    flash(feels);
    printf(fails ? "saves: %d FAILED\n" : "saves: all come back\n", fails);
    return fails != 0;
}

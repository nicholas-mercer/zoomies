/* SPDX-License-Identifier: GPL-3.0-only */
/* What is kept comes back: everything in it, and it plays the same notes, as loud, at the same moments, after a file, a box or a restart. What an older
 * Zoomies kept is called that, and changes nothing; what is damaged never opens; and a write cut short anywhere leaves the old boxes or the new ones,
 * whole. The flash is base/device/storage.c itself on a pretend chip. And the trial's rub-out in small bites (docs/performance/TRIAL.md): the base's own
 * driver on a chip that takes its time, with the power gone at any moment of it. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/app.h"
#include "../app/vibes.h"
#include "../app/save/creation.h"
#include "../app/pets/pets.h"

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 15) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)

static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 4) % n; }

static uint8_t nor[0x100000] __attribute__((aligned(4)));
static int programs_left = -1;           /* the power goes after this many */
#include "chip.h"
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    if (chip.how)
        return fl_read(off, dst, n);
    memcpy(dst, nor + off, n);
    return 0;
}
static int st_erase(uint32_t off)
{
    if (chip.how)                        /* (as base/device/unity.c st_erase, and main_fm1.c data_erase) */
        return chip.how == IN_BITES ? fl_erase4k_sliced(off, &chip.took, chip.sound, 8) : fl_erase4k(off, &chip.took);
    if (programs_left == 0)
        return -9;
    memset(nor + off, 0xFF, 4096);
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    uint32_t i;
    if (chip.how)
        return fl_write(off, src, n);
    if (programs_left == 0)
        return -9;
    programs_left -= programs_left > 0;
    for (i = 0; i < n; i++)
        nor[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
#include "../base/device/storage.c"


typedef struct { uint32_t t; mevent_t e; } heard_t;
#define MOST 30000u
static heard_t a[MOST], b[MOST];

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
    m->feel = c->vibe;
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
    c->vibe = (uint8_t)(n % NVIBES);
    c->zoom = (uint8_t)rnd(101);
    c->bpm10 = (uint16_t)(400u + rnd(1801));
    c->key = (uint8_t)rnd(12);
    c->mood = (uint8_t)rnd(NMOODS);
    c->swing = (uint8_t)rnd(101);
    c->own = (uint8_t)rnd(2);
    c->octave = (int8_t)((int32_t)rnd(5) - 2);
    for (i = 0; i < NPARAM; i++)
        c->p[i] = (uint8_t)rnd(101);
    c->ph.seed = n * 7919u + 1u;
    c->ph.song = n % 4u != 3u;
    creation_fresh(c, c->vibe);
}

/* play for a while with everybody at it, keep it at any moment, and what comes back is all of it, and goes on the same: caught or free */
static void round_trips(void)
{
    static music_t m, other;
    creation_t c, got, bare;
    uint8_t f[FILE_BYTES];
    uint32_t n, t, na, nb, tunes = 0, seed_differs = 0, notes = 0, odd = 0;
    for (n = 1; n <= 240u; n++) {
        uint32_t play;
        rs = n * 2654435761u | 1u;
        some(&c, n);
        music_init(&m, 99);
        load(&m, &c);
        m.cheer_next = (uint8_t)rnd(256);
        play = (20u * 16u + rnd(60u * 16u)) * MUS_TICKS;         /* whole steps, not whole bars */
        for (t = 0; t < play; t++) {
            if (t % 211u == 0u) {
                uint32_t what = rnd(14);
                if (what < 3u)
                    music_drop(&m, rnd(16), 40u + rnd(80));
                else if (what == 3u)
                    music_call(&m, rnd(4));
                else if (what == 4u && n % 5u == 0u)
                    music_charge(&m);
                else if (what == 5u)
                    m.cheer_next = (uint8_t)rnd(256);
                else if (what == 6u)
                    music_leash(&m, rnd(4), 1u + rnd(32));
                else if (what == 7u)
                    music_tangle(&m, rnd(5), rnd(101));
            }
            m.nev = 0;
            music_tick(&m);
        }
        if (n % 2u) {
            music_catch(&m, 1);
            music_drop(&m, rnd(16), 100);        /* and yarn thrown into what is caught: that stays */
        }
        music_take(&m, &c.ph);
        NEED(file_write(&c, f) == FILE_BYTES, "a file is not FILE_BYTES");
        NEED(file_read(f, sizeof f, &got) == SAVE_OK, "creation %u does not come back", n);
        NEED(!memcmp(&got.ph, &c.ph, sizeof c.ph) && got.bpm10 == c.bpm10 && got.vibe == c.vibe && got.zoom == c.zoom && got.key == c.key && got.mood == c.mood && got.swing == c.swing
             && got.own == c.own && got.octave == c.octave && !memcmp(got.p, c.p, sizeof c.p), "creation %u comes back, and something in it is otherwise", n);
        music_init(&other, n);                   /* the same place, and somewhere else entirely, with things going on */
        other.cheer_next = c.ph.cheer;
        load(&other, &c);
        music_top(&other);
        na = tape(&other, 48u * 16u, a);
        music_init(&other, n * 31u);
        other.song = n & 1u;
        other.bed = 5;
        music_drop(&other, 3, 100);
        tape(&other, 37, b);
        load(&other, &got);
        other.cheer_next = c.ph.cheer;
        music_top(&other);
        nb = tape(&other, 48u * 16u, b);
        NEED(na == nb && !memcmp(a, b, na * sizeof a[0]), "creation %u: not what was kept (%u events, %u back)", n, na, nb);
        if (n % 2u) {                            /* caught: and it stands still. After as many bars as it takes, the same again */
            load(&other, &got);
            tape(&other, 200u * 16u, b);
            NEED(!memcmp(other.cur, got.ph.cur, sizeof other.cur) && !memcmp(other.way, got.ph.way, sizeof other.way), "creation %u: caught, and it changed", n);
        }
        tunes++;
        notes += na;
        odd += got.ph.len[0] % 16u || got.ph.len[1] % 16u || got.ph.len[2] % 16u;
        bare = c;                                /* a seed is not a creation: from the seed alone it is another tune */
        creation_fresh(&bare, c.vibe);
        load(&other, &bare);
        music_top(&other);
        nb = tape(&other, 48u * 16u, b);
        seed_differs += na != nb || memcmp(a, b, na * sizeof a[0]);
    }
    NEED(seed_differs * 10u > tunes * 9u, "only %u of %u differ from their seed: this test proves nothing", seed_differs, tunes);
    printf("  %u creations come back whole and go on event for event (%u events, %u of them with a length of their own); from the seed alone %u would be another tune\n", tunes, notes, odd,
           seed_differs);
}

/* CATCH and the song: the part is held with the patterns, goes on when it is let go, and arranges what is caught when asked to */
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
        NEED(m.section == part && m.out == out && !m.charge, "song %u: the part moved under what is caught", n);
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
        NEED(moved && m.caught, "song %u: asked for, it did not arrange what is caught", n);
    }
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
    g[4] = SAVE_VERSION;
    g[5] = SAVE_ENGINE + 1u;
    n = save_crc(g, 8u + CREATION_BYTES);
    for (i = 0; i < 4u; i++)
        g[8u + CREATION_BYTES + i] = (uint8_t)(n >> (8u * i));
    NEED(file_read(g, FILE_BYTES, &got) == SAVE_NEWER, "an engine that isn't there yet is not told apart");
    NEED(file_read((const uint8_t *)"not a song at all", 17, &got) == SAVE_FOREIGN, "anything goes");
    printf("  %u damaged files turned away, and %u with nonsense under a good checksum\n", FILE_BYTES * 9u, bounds);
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

/* What the versions before this one wrote (the builds' own files: 1.1.0-beta1's, and those before version 1): each is called older, and nothing is changed by looking.
 * They can't be played by this engine, and nobody but the owner had any: docs/implementation/COMPATIBILITY.md */
static void old_saves(void)
{
    static const char *const FILES[8] = {"v1/calm.zoomies", "v1/playful.zoomies", "v1/warm.zoomies", "v1/wild.zoomies", "v1/vibe1-caught.zoomies", "v1/vibe5-caught.zoomies",
        "v1/vibe6-wandering.zoomies", "v1/vibe7-caught.zoomies"};
    static creation_t box[NBOXES];
    uint8_t f[4000], full[NBOXES];
    creation_t c, was;
    prefs_t p = {1, 1, NOTES_ALL, 77}, q = p;
    uint32_t n, i, v;
    memset(&c, 0x5A, sizeof c);
    was = c;
    for (i = 0; i < 8u; i++) {
        n = slurp(FILES[i], f, sizeof f);
        NEED(file_read(f, n, &c) == SAVE_OLDER, "%s is not called older", FILES[i]);
        for (v = 1; v < SAVE_VERSION; v++) {     /* and as versions 2 to 4 would have it, which only differ in what is in them */
            uint32_t k, crc;
            f[4] = (uint8_t)v;
            crc = save_crc(f, n - 4u);
            for (k = 0; k < 4u; k++)
                f[n - 4u + k] = (uint8_t)(crc >> (8u * k));
            NEED(file_read(f, n, &c) == SAVE_OLDER, "version %u is not called older", v);
        }
        f[20] ^= 1u;
        NEED(file_read(f, n, &c) == SAVE_DAMAGED, "%s, damaged, is called something else", FILES[i]);
    }
    n = slurp("dev0-settings.bin", f, sizeof f);
    NEED(place_read(f, n, &c, &p) == SAVE_OLDER, "the first builds' settings are not called older");
    n = slurp("dev0-boxes.bin", f, sizeof f);
    NEED(boxes_read(f, n, box, full) == SAVE_OLDER, "the first builds' boxes are not called older");
    for (v = 1; v < SAVE_VERSION; v++) {
        memset(f, 0, sizeof f);
        memcpy(f, "ZBOX", 4);
        f[4] = (uint8_t)v;
        NEED(boxes_read(f, 3832, box, full) == SAVE_OLDER, "boxes of version %u are not called older", v);
        memcpy(f, "ZSET", 4);
        NEED(place_read(f, 250, &c, &p) == SAVE_OLDER, "settings of version %u are not called older", v);
    }
    for (i = 0; i < NBOXES; i++)
        NEED(!full[i], "box %u is open all the same", i);
    NEED(!memcmp(&c, &was, sizeof c) && !memcmp(&p, &q, sizeof p), "looking at an older save changed something");
}

static void flash(void)
{
    static creation_t one[NBOXES], two[NBOXES], got[NBOXES];
    static uint8_t f1[4000], f2[4000], in[4000];
    static const uint32_t MAP[OBJ_NOBJ] = APP_STORE_MAP;
    uint8_t full[NBOXES], back[NBOXES], pb[PETS_BYTES];
    prefs_t p = {1, 1, NOTES_NONE, 0x1234}, q;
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
    for (cut = 0; cut <= 18u; cut++) {           /* the power goes at every page of the next save */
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
        NEED(boxes_read(in, (uint32_t)len, got, back) == SAVE_OK && !memcmp(back, full, sizeof full), "and they do not open");
    }
    NEED(olds && news, "the power was never cut in the middle (%u old, %u new)", olds, news);
    f1[8u + 3u * (1u + CREATION_BYTES) + 1u + 10u] = 200;       /* one bad box does not cost the others */
    NEED(boxes_read(f1, n, got, back) == SAVE_OK && back[3] == BOX_ODD && back[4] == BOX_EMPTY && back[2] == BOX_FULL && back[5] == BOX_FULL, "one bad box spoiled the rest, or is called empty");
    NEED(boxes_write(got, back, f2) == n && !memcmp(f1, f2, n), "a box that can't be read is not written back as it was found");
    for (cut = 0; cut < 256u; cut++) {           /* whatever its first byte says, and whatever is in an empty one: nothing is dropped */
        f1[8u + 4u * BOX_BYTES] = (uint8_t)cut;
        f1[8u + 4u * BOX_BYTES + 100u] = (uint8_t)(cut == 0u);
        NEED(boxes_read(f1, n, got, back) == SAVE_OK && back[4] == BOX_ODD && boxes_write(got, back, f2) == n && !memcmp(f1, f2, n), "a box that begins with %u is dropped", cut);
    }
    f1[4] = SAVE_VERSION + 1u;
    NEED(boxes_read(f1, n, got, back) == SAVE_NEWER, "a later version's boxes are not told apart");
    some(&c, 9);
    n = place_write(&c, &p, in);
    NEED(n == PLACE_BYTES && place_read(in, n, &d, &q) == SAVE_OK && q.asleep && q.moods_off && q.notes == p.notes && q.tried == 0x1234u, "your place does not come back");
    in[10] = NNOTES_IN;
    NEED(place_read(in, n, &d, &q) == SAVE_BOUNDS, "notes in from nowhere are taken for a place");
    in[10] = NOTES_JACK;                         /* (0, as every place kept before there was a choice) */
    NEED(place_read(in, n, &d, &q) == SAVE_OK && q.notes == NOTES_JACK, "a place from before does not open");
    file_write(&c, f1);
    file_write(&d, f2);
    NEED(!memcmp(f1, f2, FILE_BYTES), "your place came back changed");
    pets_write(&pets, pb);
    NEED(pets_read(pb, sizeof pb, &pets2) == 1 && !memcmp(&pets, &pets2, sizeof pets), "they do not know you any more");
    printf("  the power cut at every page of a save: the old boxes %u times, the new ones %u, never anything else\n", olds, news);
    printf("  in flash: your place %u bytes, the boxes %u, the household %u, of %u each\n", PLACE_BYTES, BOXES_BYTES, PETS_BYTES, PLAT_STORE_MAX);
}

/* The boxes packed again, and it goes off somewhere in it: at some 500 moments all through the save, in the rub-out, between two bites of it, in a page or in the header. Off: the chip forgets
 * what it was at. A restart: it doesn't, and may be left in the middle of a rub-out, paused. Then it is switched on, and the boxes are the old ones or the new ones, whole; and
 * the next two saves, which go over both copies, are kept. Both ways of rubbing out, and chips that don't do as they are told */
enum { OFF, RESTART, RESTART_OLD, NENDS };       /* (the last: into a build that knows nothing of pauses, as the release) */
static int boxes_in_flash(const uint8_t *const *f, uint32_t n)           /* which, -1 none of them */
{
    static uint8_t in[4000];
    static creation_t got[NBOXES];
    uint8_t full[NBOXES];
    int i, len = st_load(OBJ_BOXES, in, sizeof in);
    for (i = 0; i < 4; i++)
        if (len == (int)n && !memcmp(in, f[i], n) && boxes_read(in, n, got, full) == SAVE_OK)
            return i;
    return -1;
}
static void switched_off(void)
{
    static const char *const PART[NPARTS] = {"does as it's told", "won't pause", "doesn't say it paused", "forgets how far it was", "never goes on"};
    static const uint32_t MAP[OBJ_NOBJ] = APP_STORE_MAP;
    static uint8_t f[4][4000], before[8192];
    static creation_t box[NBOXES];
    const uint8_t *const all[4] = {f[0], f[1], f[2], f[3]};
    uint8_t full[NBOXES];
    uint32_t i, k, n = 0, how, end;
    int part;
    rs = 17;
    for (k = 0; k < 4u; k++) {
        for (i = 0; i < NBOXES; i++) {
            some(&box[i], i + 20u * k);
            full[i] = i % 5u != k;
        }
        n = boxes_write(box, full, f[k]);
    }
    for (how = WHOLE; how <= IN_BITES; how++)
        for (part = 0; part < NPARTS; part++) {
            uint32_t whole, held, gaps, bite, cuts = 0, paused = 0, refused = 0, are[2] = {0, 0};
            volatile uint32_t cut, step;
            if (how == WHOLE && part)
                continue;                /* (nobody asks it to pause) */
            memset(nor, 0xFF, sizeof nor);
            chip_on(how, part);
            NEED(!st_save(OBJ_BOXES, f[0], n) && !st_save(OBJ_BOXES, f[1], n) && boxes_in_flash(all, n) == 1, "a chip that %s: two saves are not kept", PART[part]);
            memcpy(before, nor + MAP[OBJ_BOXES], sizeof before);         /* both copies full, and f[2] goes over f[0] */
            chip_on(how, part);
            NEED(!st_save(OBJ_BOXES, f[2], n) && boxes_in_flash(all, n) == 2, "a chip that %s: a save is not kept", PART[part]);
            whole = chip.now, held = chip.held, gaps = chip.gaps, bite = chip.longest;
            if (how == IN_BITES && part == PART_GOOD)
                NEED(!held && gaps >= 16u && bite < 2300u, "in bites: held %u, %u pauses, off for %u us", held, gaps, bite);
            if (part == PART_DEAF || part == PART_FORGETS || part == PART_STOPS)
                NEED(held, "a chip that %s, and it wasn't noticed", PART[part]);
            step = whole / (part == PART_FORGETS ? 40u : 500u) + 1u;     /* (that one takes a second for each) */
            for (end = OFF; end < NENDS; end++)
                for (cut = 1u + end * 7u; cut < whole; cut += step) {
                    int is, rc;
                    memcpy(nor + MAP[OBJ_BOXES], before, sizeof before);
                    chip_on(how, part);
                    chip.cut = cut;
                    if (!setjmp(chip.gone))
                        st_save(OBJ_BOXES, f[2], n);
                    cuts++;
                    memset(st_buf, 0xA5, sizeof st_buf);
                    chip.cut = 0;
                    paused += chip.paused;
                    if (end == OFF)
                        chip.busy = chip.paused = chip.wel = 0;
                    else if (end == RESTART)     /* (the start can only see that it is paused if the chip says so) */
                        NEED(fls_boot_resume() == 0 && (!chip.paused || part == PART_MUTE), "the start leaves it paused");
                    else
                        chip.how = WHOLE;
                    chip_ready();
                    is = boxes_in_flash(all, n);
                    NEED(is == 1 || is == 2, "%s, a chip that %s, gone after %u us: neither the old boxes nor the new", how == WHOLE ? "whole" : "in bites", PART[part], cut);
                    are[is == 2]++;
                    rc = st_save(OBJ_BOXES, f[3], n);
                    refused += rc != 0;
                    NEED(rc ? (end == RESTART_OLD || part == PART_MUTE) && boxes_in_flash(all, n) == is : boxes_in_flash(all, n) == 3, "gone after %u us, and the next save says %d and isn't so", cut, rc);
                    if (rc) {            /* off and on, and it saves again */
                        chip.busy = chip.paused = chip.wel = 0;
                        NEED(!st_save(OBJ_BOXES, f[3], n) && boxes_in_flash(all, n) == 3, "gone after %u us, off and on, and it still doesn't save", cut);
                    }
                    NEED(!st_save(OBJ_BOXES, f[0], n) && boxes_in_flash(all, n) == 0, "gone after %u us, and the save after the next isn't kept", cut);
                }
            NEED(are[0] && (are[1] || part == PART_FORGETS), "never cut in the middle (%u old, %u new)", are[0], are[1]);
            NEED(how == WHOLE || part == PART_DEAF || paused, "never cut while paused");
            printf("  rubbed out %s, a chip that %s: interrupts off for %.1f ms at most, %u pauses, held %u. Off or restarted at %u moments (%u paused): old boxes %u, new %u, nothing else%s\n",
                   how == WHOLE ? "whole" : "in bites", PART[part], (double)bite / 1000.0, gaps, held, cuts, paused, are[0], are[1], refused ? "; some next saves refused until off and on, none lost" : "");
        }
    chip.how = 0;
}

/* Version 5's own: four creations kept from the build that began it, and what they play for 64 bars (a number for every event). A build that opens them otherwise,
 * or plays them otherwise, has changed what people keep: then it is another SAVE_ENGINE, or it is put right. The numbers are never just written anew */
static void kept(void)
{
    static const struct { const char *name; uint32_t plays; } KEPT[4] = {{"calm", 0x7CD83C8Au}, {"playful", 0x80658084u}, {"warm", 0x0E479591u}, {"wild", 0xC1E76164u}};
    static music_t m;
    uint32_t i, t;
    for (i = 0; i < 4u; i++) {
        uint8_t f[FILE_BYTES + 1u], again[FILE_BYTES];
        char name[40];
        creation_t c;
        uint32_t n, h = 2166136261u;
        snprintf(name, sizeof name, "v5/%s.zoomies", KEPT[i].name);
        n = slurp(name, f, sizeof f);
        NEED(file_read(f, n, &c) == SAVE_OK, "%s does not open", name);
        file_write(&c, again);
        NEED(!memcmp(f, again, FILE_BYTES), "%s is written otherwise than it was", name);
        music_init(&m, 1);
        load(&m, &c);
        music_top(&m);
        n = tape(&m, 64u * 16u, a);
        for (t = 0; t < n * sizeof a[0]; t++)
            h = (h ^ ((const uint8_t *)a)[t]) * 16777619u;
        NEED(h == KEPT[i].plays, "%s plays otherwise: 0x%08Xu", name, h);
    }
    printf("  the four kept from this version's beginning open, and play as they did\n");
}

/* A sound note (docs/explore/CONTRACT.md): what is written is read back the same; any byte of it changed, and it is not read and what was there is untouched;
 * and whether it fits is a matter of the place and of the sound it was made against, never of the tune */
static void sound_notes(void)
{
    uint8_t f[SOUND_BYTES + 4u], g[sizeof f];
    sound_ask_t a = {0}, b, none;
    creation_t c;
    uint32_t i, k, n;
    for (i = 0; i < SOUND_KNOBS; i++)
        a.p[i] = (uint8_t)(i * 37u % 101u);
    a.world = 6;
    a.flags = SOUND_KEEP;
    a.base = 0xC0FFEE42u;
    n = sound_write(&a, f);
    NEED(n == SOUND_BYTES && sound_is(f, n), "a sound note is %u bytes", n);
    memset(&b, 0xEE, sizeof b);
    NEED(sound_read(f, n, &b) == SAVE_OK && b.world == a.world && b.flags == a.flags && b.base == a.base && !memcmp(b.p, a.p, SOUND_KNOBS), "a sound note comes back otherwise");
    memset(&none, 0xEE, sizeof none);
    for (i = 0; i < n; i++)
        for (k = 0; k < 8u; k++) {
            memcpy(g, f, n);
            g[i] ^= (uint8_t)(1u << k);
            b = none;
            NEED(sound_read(g, n, &b) != SAVE_OK && !memcmp(&b, &none, sizeof b), "bit %u of byte %u changed, and it was read", k, i);
        }
    for (i = 0; i < n + 4u; i++)
        if (i != n)
            NEED(sound_read(f, i, &b) != SAVE_OK, "%u bytes of it were read as one", i);
    some(&c, 3);
    NEED(!sound_is((const uint8_t *)"ZOOM\5\3\0\0", 8) && sound_read((const uint8_t *)"ZOOM\5\3\0\0\0\0\0\0", 12, &b) == SAVE_FOREIGN, "a creation is taken for a sound note");
    c.vibe = a.world;
    a.base = sound_sum(c.p);
    NEED(sound_fits(&a, &c) == SOUND_FITS, "a note made against this sound in this place does not fit");
    c.ph.seed ^= 0x5555u, c.bpm10 = 900, c.key = 3, c.p[P_LEAP] ^= 1u, c.p[P_LEASH] ^= 1u;
    NEED(sound_fits(&a, &c) == SOUND_FITS, "the tune, the tempo or the mischief keep a sound off");
    c.p[P_PICKLES] ^= 1u;
    NEED(sound_fits(&a, &c) == SOUND_MOVED, "a sound goes on over one that was changed meanwhile");
    c.p[P_PICKLES] ^= 1u, c.vibe = 5;
    NEED(sound_fits(&a, &c) == SOUND_ELSEWHERE, "a sound goes on in another place");
    printf("  a sound note: read back the same, refused for any bit changed, and fits by place and sound alone\n");
}

int main(void)
{
    sound_notes();
    kept();
    round_trips();
    held_parts();
    bad_files();
    old_saves();
    flash();
    switched_off();
    printf(fails ? "saves: %d FAILED\n" : "saves: all come back\n", fails);
    return fails != 0;
}

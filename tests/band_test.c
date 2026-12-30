/* SPDX-License-Identifier: GPL-3.0-only */
/* The living band (app/music/band.h): what is caught stays exactly as it was, what is kept comes back and goes on as it would have, whoever sleeps
 * is not heard, and nothing anybody does to it makes it stop, stumble, or play a note that isn't in the mood. Says nothing of whether it is any good:
 * that is tools/listen. */
#include <stddef.h>
#include "../app/ui/heard.h"
#include "../tools/listen/tune.h"

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 20) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 4) % n; }

#define PHRASE (8u * BAR)
#define MOST 6000u
typedef struct { uint32_t t; mevent_t e; uint8_t len; } heard_t;
static heard_t a[MOST], b[MOST];
static uint32_t overflows;

static uint32_t tape(music_t *m, uint32_t ticks, heard_t *to)
{
    uint32_t t, i, n = 0, pad = 0;
    for (t = 0; t < ticks; t++) {
        m->nev = 0;
        music_tick(m);
        overflows += m->nev >= MUS_EVENTS;
        for (i = 0; i < m->nev && n < MOST; i++) {
            pad |= m->ev[i].kind == EV_CHORD;            /* (the pad let go before there was one here: that was another phrase's) */
            if (m->ev[i].kind != EV_BEAT && (pad || m->ev[i].kind != EV_LIFT)) {
                memset(&to[n], 0, sizeof to[n]);
                to[n].t = t;
                to[n].e = m->ev[i];
                to[n++].len = m->ev_len[i];
            }
        }
    }
    return n;
}
static int same(uint32_t na, uint32_t nb) { return na == nb && !memcmp(a, b, na * sizeof a[0]); }
static void to_phrase(music_t *m) { while ((m->now / MUS_TICKS - m->from) % BAND_PHRASE || m->now % MUS_TICKS) { m->nev = 0; music_tick(m); } }

static void some(creation_t *c, uint32_t n)      /* any tune, with the knobs anywhere */
{
    tune_creation(c, n * 2654435761u + 5u, n % NVIBES, ENGINE_BAND, n / NVIBES % NLOOKS);
    c->zoom = (uint8_t)(n % 3u ? rnd(101) : c->zoom);
    c->mood = (uint8_t)rnd(NMOODS);
    c->swing = (uint8_t)rnd(101);
    if (n % 4u == 1u)
        c->p[P_TANGLE] = (uint8_t)rnd(101);
    if (n % 4u == 2u)
        c->p[P_LEAP] = c->p[P_TRIP] = (uint8_t)rnd(101);
    if (n % 6u == 5u)
        c->p[P_LEASH] = (uint8_t)rnd(101);
    c->ph.song = n % 5u != 4u;
    c->ph.bed = (uint8_t)(n % 3u ? 0u : rnd(15));
    creation_fresh(c, profile(c->look, c->vibe)->feel);
}

static void caught(void)
{
    static music_t m, other;
    static passes_t log;
    creation_t c, got;
    uint8_t f[FILE_BYTES];
    uint32_t n, k, na, nb, moved = 0, yarn = 0;
    for (n = 0; n < 200u; n++) {
        pass_t was;
        phrase_t ph;
        rs = n * 7919u + 1u;
        some(&c, n);
        tune_begin(&m, &c);
        memset(&log, 0, sizeof log);
        m.log = &log;
        tape(&m, (2u + rnd(30)) * PHRASE, a);
        while (m.charge != CHARGE_NO || m.surge)
            tape(&m, PHRASE, a);
        /* the phrase before, as it was heard, and then that very one again from what was written down */
        to_phrase(&m);
        k = log.done;
        na = tape(&m, PHRASE, a);
        tape(&m, BAR, b);
        if (log.done > k && log.pass[log.at ^ 1u].turn == m.turns - 1u) {
            was = log.pass[log.at ^ 1u];
            other = m;
            other.log = 0;
            music_pass(&other, &was, &ph);
            music_put(&other, &ph);
            music_top(&other);
            nb = tape(&other, PHRASE, b);
            NEED(same(na, nb), "tune %u: the time before is not what was heard (%u events, %u)", n, na, nb);
        }
        /* somewhere in the middle of one: caught, and round it goes, all of it */
        tape(&m, rnd(PHRASE - BAR), b);
        music_catch(&m, 1);
        if (n % 2u) {
            music_drop(&m, rnd(16));
            tape(&m, 30, b);
            music_drop(&m, rnd(16));
        }
        if (n % 7u == 0u)
            music_charge(&m);
        tape(&m, 6u * PHRASE, b);
        to_phrase(&m);
        for (k = 0; k < MUS_STEPS; k++)
            yarn += m.keep[k];
        na = tape(&m, PHRASE, a);
        for (k = 0; k < 3u; k++) {
            nb = tape(&m, PHRASE, b);
            NEED(same(na, nb), "tune %u: caught, and it did not stand still (%u events, %u)", n, na, nb);
        }
        c.ph.bed = m.bed;
        music_take(&m, &c.ph);
        NEED(file_write(&c, f) == FILE_BYTES && f[4] == (c.look ? 4u : 3u) && file_read(f, FILE_BYTES, &got) == SAVE_OK, "tune %u: does not come back", n);
        music_init(&other, n + 3u);              /* somewhere else entirely */
        other.bed = 5;
        tape(&other, 777, b);
        tune_controls(&other, &got);
        music_put(&other, &got.ph);
        music_top(&other);
        nb = tape(&other, PHRASE, b);
        NEED(same(na, nb), "tune %u: kept, and not what was heard (%u events, %u)", n, na, nb);
        music_catch(&m, 0);                      /* and let go, it goes on */
        tape(&m, 6u * PHRASE, b);
        nb = tape(&m, PHRASE, b);
        moved += !same(na, nb);
    }
    NEED(moved == 200u, "let go, and %u of 200 stayed where they were", 200u - moved);
    printf("  200 phrases caught, kept and opened again, event for event, everyone's part (%u stitches of yarn in them); let go, they all move on\n", yarn);
}

/* opened again it is in the same phrase, from its first bar, and what comes after is what would have come */
static void goes_on(void)
{
    static music_t m, other;
    creation_t c, got;
    uint8_t f[FILE_BYTES];
    uint32_t n, k;
    for (n = 0; n < 120u; n++) {
        rs = n * 104729u + 1u;
        some(&c, n);
        tune_begin(&m, &c);
        for (k = rnd(60); k; k--)
            tape(&m, PHRASE, a);
        to_phrase(&m);
        other = m;                               /* (as it would have gone) */
        tape(&m, rnd(PHRASE), a);
        music_take(&m, &c.ph);
        file_write(&c, f);
        NEED(file_read(f, FILE_BYTES, &got) == SAVE_OK, "tune %u: not read", n);
        if (m.charge != CHARGE_NO || other.charge != CHARGE_NO || other.surge)
            continue;                            /* (a dog on his way isn't kept: music.h) */
        music_init(&m, 1);
        tune_controls(&m, &got);
        music_put(&m, &got.ph);
        music_top(&m);
        for (k = 0; k < 12u; k++) {
            uint32_t na = tape(&other, PHRASE, a), nb = tape(&m, PHRASE, b);
            NEED(same(na, nb), "tune %u: opened again, %u phrases later it is another one (%u events, %u)", n, k, na, nb);
            if (!same(na, nb))
                break;
        }
    }
    printf("  opened again: the same phrase from its first bar, and the same twelve after it\n");
}

/* everyone's own notes, and only of those who are up; in the mood, in range, never too many; and never nothing, unless they all sleep */
static void manners(void)
{
    static music_t m;
    creation_t c;
    uint32_t n, t, i, longest = 0, most = 0, heard[4] = {0};
    for (n = 0; n < 16u * 24u; n++) {
        uint32_t bed = n % 16u, quiet = 0, voices = 0;
        rs = n + 1u;
        some(&c, n / 16u * 5u + 1u);
        c.zoom = (uint8_t)(n / 16u % 4u == 0u ? 0u : n / 16u % 4u == 1u ? 100u : c.zoom);
        c.p[P_TRIP] = 0;
        c.p[P_LEASH] = 100;                      /* (pulled short, it may cut off all there is. That is what it is for) */
        c.ph.bed = (uint8_t)bed;
        creation_fresh(&c, profile(c.look, c.vibe)->feel);
        tune_begin(&m, &c);
        for (t = 0; t < 40u * PHRASE; t++) {
            m.nev = 0;
            music_tick(&m);
            overflows += m.nev >= MUS_EVENTS;
            quiet++;
            for (i = 0, voices = 0; i < m.nev; i++) {
                const mevent_t *e = &m.ev[i];
                int32_t who = e->kind == EV_NOTE ? WHO_PANCAKE : e->kind == EV_SPARK ? WHO_ZED : e->kind == EV_BASS ? WHO_G : e->kind == EV_CHORD ? WHO_PICKLES : -1;
                if (who < 0)
                    continue;
                quiet = 0;
                heard[who]++;
                voices += who < 2;
                NEED(!(bed >> who & 1u) || (who == WHO_PANCAKE && m.charge != CHARGE_NO), "tune %u: %d is in bed, and plays", n, (int)who);
                NEED(who == WHO_PICKLES || who == WHO_G ? band_in_scale(m.mood, (int32_t)e->note - m.root) : music_in_mood(&m, e->note), "tune %u: %d plays %u, not in the mood", n, (int)who, e->note);
                NEED(e->note >= 24u && e->note <= 108u && e->vel >= 1u && e->vel <= 127u, "tune %u: %d plays note %u at %u", n, (int)who, e->note, e->vel);
            }
            most = voices > most ? voices : most;
            if (bed != 15u && quiet > longest)
                longest = quiet;
        }
    }
    NEED(longest <= 4u * BAR + 24u, "%u bars without a note, and somebody is up", (unsigned)(longest / BAR));
    NEED(most <= 5u && !overflows, "%u notes at once, %u full lists", most, overflows);
    printf("  16 ways of being in bed, 40 phrases each, 24 tunes: only who is up plays, at most %u notes of the tune at once, longest wait for one %u.%u bars\n", most, longest / BAR, longest % BAR * 10u / BAR);
}

static void looked_at(void)              /* the screen uses up nobody's luck, and the same inputs give the same music */
{
    static music_t m, other, copy;
    static phrase_t ph;
    creation_t c;
    uint32_t n, t, i;
    for (n = 0; n < 40u; n++) {
        some(&c, n);
        tune_begin(&m, &c);
        tune_begin(&other, &c);
        for (t = 0; t < 20u * PHRASE; t++) {
            if (t % 501u == 0u)
                music_drop(&m, t / 501u % 16u), music_drop(&other, t / 501u % 16u);
            if (t % 9001u == 0u)
                m.zoom = other.zoom = (uint8_t)(t % 101u);
            if (t % 37u == 0u) {
                copy = m;
                music_take(&copy, &ph);
                music_put(&copy, &ph);
                for (i = 0; i < MUS_STEPS; i++)
                    (void)music_stitch(&m, i), (void)music_degree(&m, i);
            }
            m.nev = other.nev = 0;
            music_tick(&m);
            music_tick(&other);
            if (m.nev != other.nev || memcmp(m.ev, other.ev, m.nev * sizeof m.ev[0])) {
                NEED(0, "tune %u: looked at, it went another way at bar %u", n, (unsigned)(t / BAR));
                break;
            }
        }
    }
    printf("  drawn, copied and put away thirty times a beat: it plays the same\n");
}

static void rough_hands(void)            /* anything, at any moment, for hours; the counters go round; whatever a file says */
{
    static music_t m;
    static passes_t log;
    creation_t c, d;
    uint8_t mind[MIND_BYTES];
    mind_t x;
    uint32_t n, t, i, taken = 0;
    for (n = 0; n < 60u; n++) {
        uint32_t t0 = 0, plays = 0;
        rs = n * 31u + 9u;
        some(&c, n);
        if (n % 3u == 0u) {                      /* a very old tune */
            c.ph.round = 0xFFFFFFF0u;
            c.ph.mind[85] = 0xFE;
            c.ph.mind[86] = 0xFF;
        }
        memset(&log, 0, sizeof log);
        music_init(&m, 1);
        tune_controls(&m, &c);
        m.log = &log;
        music_put(&m, &c.ph);
        if (n % 3u == 1u)
            m.now = 0xFFFFFFFFu / BAR * BAR - 40u * BAR;         /* (260 days in: once round, nobody minds a hiccup, only a stop) */
        for (t = 0; t < 60u * PHRASE; t++) {
            if (t - t0 > 11u && rnd(20) == 0u) {
                t0 = t;
                switch (rnd(16)) {
                case 0: case 1: case 2: case 3: music_drop(&m, rnd(16)); break;
                case 4: music_catch(&m, rnd(2)); break;
                case 5: music_song(&m, rnd(2)); break;
                case 6: music_call(&m, rnd(4)); break;
                case 7: music_charge(&m); break;
                case 8: music_toy(&m, rnd(32)); break;
                case 9: m.zoom = (uint8_t)rnd(101); break;
                case 10: m.mood = (uint8_t)rnd(NMOODS); break;
                case 11: m.feel = (uint8_t)rnd(NFEELS); m.bass = (uint8_t)rnd(NBASSES); break;
                case 12: m.chaos[rnd(NCHAOS)] = (uint8_t)rnd(101); break;
                case 13: music_take(&m, &d.ph); music_put(&m, &d.ph); break;
                case 14: music_top(&m); break;
                default: m.cheer_next = (uint8_t)rnd(256);
                }
            }
            m.nev = 0;
            music_tick(&m);
            for (i = 0; i < m.nev; i++) {
                NEED(m.ev[i].kind == EV_BEAT || m.ev[i].kind >= EV_RISE || (m.ev[i].note >= 12u && m.ev[i].note < 128u), "note %u", m.ev[i].note);
                plays += m.ev[i].kind == EV_NOTE;
            }
        }
        NEED(plays > 300u, "tune %u: after all that hardly a note (%u)", n, plays);
    }
    some(&c, 3);
    for (n = 0; n < 300000u; n++) {              /* a mind with anything in it: turned away, or it plays */
        uint32_t k = 1u + rnd(3);
        memcpy(mind, c.ph.mind, sizeof mind);
        while (k--)
            mind[rnd(MIND_BYTES)] = (uint8_t)rnd(256);
        if (!band_unpack(mind, &x))
            continue;
        taken++;
        {
            uint8_t again[MIND_BYTES];
            band_pack(&x, again);
            NEED(!memcmp(mind, again, sizeof again), "a mind is written another way than it was read");
        }
        if (taken % 97u == 0u) {
            d = c;
            memcpy(d.ph.mind, mind, sizeof mind);
            tune_begin(&m, &d);
            tape(&m, 9u * PHRASE, a);
        }
    }
    printf("  60 tunes handled roughly for 480 bars each; of 300000 odd minds %u made sense, and played\n", taken);
}

/* what you throw is a tune of theirs from the next phrase on: heard in it, still there a good while later, and none of that if you throw nothing */
static uint32_t has(const music_t *m, const uint8_t *at, uint32_t n)      /* that rhythm, in one of the bars of the two we are in */
{
    uint32_t b, i, ok = 0;
    for (b = 0; b < 2u; b++) {
        for (i = 0; i < n && m->page.tune[b * 16u + at[i]].rank < 46u; i++)
            ;
        ok |= i == n;
    }
    return ok;
}
static void listens(void)
{
    static const uint8_t AT[4] = {0, 3, 5, 9}, KEY[4] = {2, 4, 3, 6};
    static music_t m;
    creation_t c;
    uint32_t n, who, t, k, next[2] = {0}, later[2] = {0};
    for (n = 0; n < 120u; n++)
        for (who = 0; who < 2u; who++) {         /* 1: somebody plays */
            uint32_t in = 0, after = 0;
            tune_creation(&c, n * 7717u + 1u, n % NVIBES, ENGINE_BAND, n / NVIBES % NLOOKS);
            tune_begin(&m, &c);
            for (t = 0; t < 40u * PHRASE; t++) {
                for (k = 0; k < 4u; k++)
                    if (who && t == PHRASE + 2u * BAR + AT[k] * MUS_TICKS)
                        music_drop(&m, KEY[k]);
                m.nev = 0;
                music_tick(&m);
                if (t % (2u * BAR) == BAR && t >= 2u * PHRASE) {
                    in |= t < 3u * PHRASE && has(&m, AT, 4);
                    after |= t > 8u * PHRASE && has(&m, AT, 4);
                }
            }
            next[who] += in;
            later[who] += after;
        }
    NEED(next[1] > 100u && next[1] > next[0] * 3u, "what you threw is in the next phrase %u times of 120 (%u without)", next[1], next[0]);
    NEED(later[1] > later[0] + 30u, "and is remembered %u times of 120 (%u without)", later[1], later[0]);
    printf("  four notes thrown once: their rhythm is in the next phrase in %u of 120 (by chance %u), and again more than eight phrases on in %u (%u)\n", next[1], next[0], later[1], later[0]);
}

static void newcomers(void)              /* an older Zoomies says "later", never "empty"; old tunes are written as they were */
{
    static creation_t box[NBOXES], got[NBOXES];
    static uint8_t f[BOXES_BYTES];
    uint8_t full[NBOXES] = {0}, back[NBOXES], feels[NVIBES];
    creation_t c, d;
    prefs_t p = {0, 0, 0}, q;
    uint32_t n, i;
    for (i = 0; i < NVIBES; i++)
        feels[i] = PROFILE[LOOK_FIRST][i].feel;
    rs = 4;
    some(&c, 8);
    n = file_write(&c, f);
    f[8u + 21u] = NENGINES;
    i = save_crc(f, 8u + CREATION_BYTES);
    f[n - 4u] = (uint8_t)i, f[n - 3u] = (uint8_t)(i >> 8), f[n - 2u] = (uint8_t)(i >> 16), f[n - 1u] = (uint8_t)(i >> 24);
    NEED(file_read(f, n, &d) == SAVE_NEWER, "an engine from a later build is not told apart");
    n = place_write(&c, &p, f);
    NEED(f[4] == (c.look ? 4u : 3u) && place_read(f, n, &d, &q, feels) == SAVE_OK && !memcmp(d.ph.mind, c.ph.mind, MIND_BYTES), "your place does not come back");
    f[12u + 20u] = 1;
    NEED(place_read(f, n, &d, &q, feels) == SAVE_NEWER, "the band with ways is from later, and is not told apart");
    tune_creation(&box[2], 9, 2, ENGINE_LOOP, LOOK_FIRST);
    full[2] = 1;
    boxes_write(box, full, f);
    NEED(f[4] == 2u, "only a loop with ways, and the boxes say %u", f[4]);
    some(&box[5], 5);
    full[5] = 1;
    n = boxes_write(box, full, f);
    NEED(f[4] == 3u && boxes_read(f, n, got, back, feels) == SAVE_OK && back[2] && back[5] && !back[0] && got[2].ph.engine == ENGINE_LOOP && got[2].ph.ways == WAYS_NOW
         && !memcmp(got[2].ph.hook, box[2].ph.hook, MIND_BYTES) && got[5].ph.engine == ENGINE_BAND, "a loop and the band do not lie side by side");
    f[8u + 5u * (1u + CREATION_BYTES) + 1u + 21u] = NENGINES;
    NEED(boxes_read(f, n, got, back, feels) == SAVE_NEWER && !back[2], "a box from a later build is not told apart");
    /* a look that came after the first: version 4, and the first stays version 3, as the build that made it wrote it */
    tune_creation(&c, 77, VIBE_3AM, ENGINE_BAND, LOOK_FIRST);
    file_write(&c, f);
    NEED(f[4] == 3u && !f[8u + 22u], "the band's first look is not written as it was");
    tune_creation(&c, 77, VIBE_3AM, ENGINE_BAND, LOOK_OWN);
    n = file_write(&c, f);
    NEED(f[4] == 4u && f[8u + 22u] == LOOK_OWN && file_read(f, n, &d) == SAVE_OK && d.look == LOOK_OWN && d.vibe == VIBE_3AM && !memcmp(d.ph.mind, c.ph.mind, MIND_BYTES), "a look does not come back");
    for (i = 0; i < 3u; i++) {
        uint32_t at = i == 1u ? 10u : 22u, crc;          /* a look, a vibe we don't have; version 4 without a look */
        file_write(&c, f);
        f[8u + at] = (uint8_t)(i == 0u ? NLOOKS : i == 1u ? NVIBES : 0u);
        crc = save_crc(f, 8u + CREATION_BYTES);
        f[n - 4u] = (uint8_t)crc, f[n - 3u] = (uint8_t)(crc >> 8), f[n - 2u] = (uint8_t)(crc >> 16), f[n - 1u] = (uint8_t)(crc >> 24);
        NEED(file_read(f, n, &d) == (i < 2u ? SAVE_NEWER : SAVE_BOUNDS), "look and vibe, %u: taken for something else", i);
    }
    c.ph.engine = ENGINE_LOOP;
    NEED(!creation_good(&c), "a loop with a look");
    c.ph.engine = ENGINE_BAND;
    box[7] = c;
    full[7] = 1;
    n = boxes_write(box, full, f);
    NEED(f[4] == 4u && boxes_read(f, n, got, back, feels) == SAVE_OK && back[2] && back[5] && back[7] && got[7].look == LOOK_OWN && got[2].ph.engine == ENGINE_LOOP && got[2].look == LOOK_FIRST
         && got[5].look == box[5].look && got[2].ph.ways == WAYS_NOW, "looks do not lie side by side");
    printf("  versions 3 and 4: a loop and the band side by side, later ones told apart, old ones written as they were\n");
}

/* What was made with an earlier look plays as it did. The numbers are from the builds that had it as their newest (5435f35 and d8de7c0), made with their own
 * code: if one is wrong, a tune somebody kept has changed. Put it back and make another look */
static void earlier_looks(void)
{
    static const uint32_t MUSIC[2][SAVE_FIRST_VIBES] = {
        {0x0CC2D712u, 0xAFA8DAB4u, 0x0E5FBA41u, 0xFCADCA72u, 0xDDB688C2u, 0xF64DA1C5u, 0xBC68757Bu, 0x3A0B51C3u},
        {0xF5F551A2u, 0x7EBCB865u, 0x2A4E7FEFu, 0x9DCC8CE2u, 0xB1CD7621u, 0x94E23653u, 0x6F42FB1Eu, 0xC3D393CDu}},
                          SOUND[2][SAVE_FIRST_VIBES] = {
        {0xC67168DAu, 0x769F6E54u, 0x8291005Au, 0x88CA0D47u, 0xC95E8756u, 0x8EBC88B2u, 0xDAE1A7B4u, 0x59CDE91Cu},
        {0x9C4FC2CFu, 0x0F3AFD49u, 0xDC7C8AEBu, 0xE5100D3Cu, 0x2A5C20B2u, 0x16182D1Eu, 0xEAF6C6A3u, 0x8A189980u}};
    static const snd_vibe_t WAS = {1.0f, 1.0f, 1.0f, SND_AS_BEFORE};
    static const uint8_t NONE[sizeof(snd_vibe_t) - offsetof(snd_vibe_t, voice)];
    static music_t m;
    uint32_t v, t, i, h, look;
#define IN(x) (h = (h ^ (uint32_t)(x)) * 16777619u)
    for (look = LOOK_FIRST; look <= LOOK_OWN; look++)
        for (v = 0; v < SAVE_FIRST_VIBES; v++) {
            const profile_t *p = profile(look, v);
            snd_vibe_t s = p->snd;
            creation_t c;
            tune_creation(&c, v * 7919u + 3u, v, ENGINE_BAND, look);
            tune_begin(&m, &c);
            for (h = 2166136261u, t = 0; t < 64u * BAR; t++) {
                m.nev = 0;
                music_tick(&m);
                for (i = 0; i < m.nev; i++)
                    if (m.ev[i].kind != EV_BEAT)
                        IN(t), IN(m.ev[i].kind), IN(m.ev[i].note), IN(m.ev[i].vel);
            }
            NEED(h == MUSIC[look][v], "%s, look %u, plays something else: 0x%08X", VIBES[v].name, look, h);
            h = 2166136261u;
            IN(p->bpm10), IN(p->mood), IN(p->key), IN(p->zoom), IN(p->swing), IN(p->feel), IN(p->bass);
            if (look == LOOK_FIRST) {
                IN(s.cutoff + 0.5f), IN(s.trim * 1000 + 0.5f), IN(s.bass_saw * 1000 + 0.5f);
                s.cutoff = s.trim = s.bass_saw = 1.0f;
                NEED(!memcmp(&s, &WAS, sizeof s), "%s, as it first was, has something new behind the knobs", VIBES[v].name);
            } else {
                for (i = 0; i < offsetof(snd_vibe_t, voice) / 4u; i++) {                 /* (what there was then, to the last bit) */
                    memcpy(&t, (const char *)&s + 4u * i, 4);
                    IN(t);
                }
                NEED(!memcmp(&s.voice, NONE, sizeof NONE), "%s, look %u, has something new behind the knobs", VIBES[v].name, look);
            }
            for (i = 0; i < NPARAM; i++)
                IN(p->p[i]);
            NEED(h == SOUND[look][v], "%s, look %u, is set another way: 0x%08X", VIBES[v].name, look, h);
        }
    printf("  the first two looks: all eight play what they did, set as they were\n");
}

/* A name that went to another is a way to lose a tune: TOY BOX is TOY BOX still, wherever one was kept, and the one that took its place has a number of its own */
static void the_shelf(void)
{
    uint32_t l, i, k, v;
    creation_t c;
    for (l = 0; l < NLOOKS; l++) {
        uint32_t on = 0;
        for (i = 0; i < NSHELF; i++) {
            v = SHELF[l][i];
            on |= 1u << v;
            NEED(look_of(l, v) == l, "look %u has %s on its shelf, and didn't know it", l, VIBES[v].name);
            NEED(shelf_next(l, v, 1) == SHELF[l][(i + 1u) % NSHELF] && shelf_next(l, v, -1) == SHELF[l][(i + NSHELF - 1u) % NSHELF], "PRESETS loses its way at %s, look %u", VIBES[v].name, l);
        }
        for (k = 0; on; on &= on - 1u)
            k++;
        NEED(k == NSHELF, "look %u: a vibe is on the shelf twice", l);
    }
    NEED(shelf_next(LOOK_NOW, VIBE_TOY_BOX, 1) == VIBE_RAINY_WINDOW && shelf_next(LOOK_NOW, VIBE_TOY_BOX, -1) == VIBE_3AM, "from an old TOY BOX, PRESETS goes somewhere odd");
    NEED(!strcmp(VIBES[VIBE_TOY_BOX].name, "TOY BOX") && profile(LOOK_NOW, VIBE_TOY_BOX) == profile(LOOK_OWN, VIBE_TOY_BOX), "TOY BOX is something else now");
    tune_creation(&c, 5, VIBE_SOFA, ENGINE_BAND, LOOK_NOW);
    NEED(creation_good(&c), "the newest vibe is not a creation");
    c.look = LOOK_OWN;
    NEED(!creation_good(&c), "a vibe in a look from before there was one");
    printf("  the shelf: eight in every look, each once, and TOY BOX is still what it was\n");
}

/* Where the tune is G's: he has it, low and one at a time, and leaves room; Pancake has it when he can't */
static void g_has_it(void)
{
    static music_t m;
    uint32_t s, t, i, g = 0, his = 0, bars = 0, low_ = 127, high = 0, empty = 0, bed = 0, took = 0;
    for (s = 1; s <= 12u; s++) {
        creation_t c;
        uint32_t here = 0;
        tune_creation(&c, s * 7919u, VIBE_SOFA, ENGINE_BAND, LOOK_NOW);
        tune_begin(&m, &c);
        for (t = 1; t <= 128u * BAR; t++) {
            m.nev = 0;
            music_tick(&m);
            for (i = 0; i < m.nev; i++) {
                const mevent_t *e = &m.ev[i];
                if (!m.page.led)
                    continue;
                if (e->kind == EV_BASS)
                    g++, here++, low_ = e->note < low_ ? e->note : low_, high = e->note > high ? e->note : high;
                his += e->kind == EV_NOTE;
            }
            if (t % BAR == 0u) {
                bars += m.page.led;
                empty += m.page.led && !here;
                here = 0;
            }
        }
        /* put to bed in the middle of it: Pancake goes on with the tune at once */
        tune_begin(&m, &c);
        for (t = 0; t < 9u * BAR; t++)
            m.nev = 0, music_tick(&m);
        if (m.page.led) {
            uint32_t n = 0, b = 0;
            music_call(&m, WHO_G);
            for (t = 0; t < 6u * BAR; t++) {
                m.nev = 0;
                music_tick(&m);
                for (i = 0; i < m.nev; i++)
                    n += m.ev[i].kind == EV_NOTE, b += m.ev[i].kind == EV_BASS;
            }
            NEED(!b, "G plays in his sleep");
            bed++;
            took += n >= 6u;
        }
    }
    NEED(bars > 12u * 60u && g > bars * 2u && his * 2u < g && low_ >= 33u && high <= 60u, "G leads in %u bars with %u notes, %u .. %u; Pancake has %u", bars, g, low_, high, his);
    NEED(empty * 100u > bars * 3u && empty * 100u < bars * 40u, "G leaves %u of %u bars empty", empty, bars);
    NEED(bed > 6u && took == bed, "with G put to bed, the tune goes on in %u of %u", took, bed);
    printf("  where G leads: %u bars of 1536, %u notes a bar from %u to %u, %u bars left to the others; in bed, Pancake has the tune\n", bars, g / bars, low_, high, empty);
}

/* What moves in a room is what sounded: a note of G's or Zed's is seen in the tick it is played, swing and all, and nothing is seen that wasn't */
static void seen_as_heard(void)
{
    static const uint8_t WHERE[] = {VIBE_BIG_ROOM, VIBE_3AM, VIBE_RAINY_WINDOW, VIBE_SOFA};
    static music_t m;
    uint32_t w, s, t, i, n = 0, late = 0, never = 0;
    for (w = 0; w < sizeof WHERE; w++)
        for (s = 1; s <= 8u; s++) {
            creation_t c;
            tune_creation(&c, s * 7919u, WHERE[w], ENGINE_BAND, LOOK_NOW);
            tune_begin(&m, &c);
            for (t = 0; t < 128u * BAR; t++) {
                uint32_t g = 0, z = 0;
                lately_t h;
                m.nev = 0;
                music_tick(&m);
                h = heard(&m);
                for (i = 0; i < m.nev; i++)
                    g |= m.ev[i].kind == EV_BASS, z |= m.ev[i].kind == EV_SPARK;
                n += g + z;
                late += (g && h.g != 1u) + (z && h.zed != 1u);
                never += (!g && h.g == 1u) + (!z && h.zed == 1u);
            }
        }
    NEED(n > 10000u && late * 100u <= n && never * 100u <= n, "of %u notes the room misses %u, and shows %u nobody played", n, late, never);
    printf("  the rooms: of %u notes, %u not seen at once, %u seen that weren't played\n", n, late, never);
}

/* The tables of vibes.h and manners.h: whole, in bounds, and no two the same thing under another name */
static void profiles(void)
{
    uint32_t v, w, i, l, same_tune = 0, tunes = 0;
    NEED(band_manner_wrong() < 0, "manners.h, row %d", (int)band_manner_wrong());
    for (l = 0; l < NLOOKS; l++)
        for (v = 0; v < NVIBES; v++) {
            const profile_t *p = profile(l, v);
            creation_t c;
            if (look_of(l, v) != l)
                continue;
            tune_creation(&c, 5, v, ENGINE_BAND, l);
            NEED(creation_good(&c), "%s, look %u: not a creation", VIBES[v].name, l);
            NEED(l == LOOK_FIRST ? p->feel < NFEELS && p->bass < 4u : p->feel >= NFEELS && p->feel < MANNERS && p->bass == p->feel, "%s, look %u: its manner", VIBES[v].name, l);
            NEED(p->snd.cutoff >= 100 && p->snd.cutoff <= 6000 && p->snd.trim >= 0.3f && p->snd.trim <= 2 && p->snd.lead.hold >= 0 && p->snd.lead.hold <= 1 && p->snd.lead.cut >= 0 && p->snd.lead.cut <= 1
                 && p->snd.chord.cut >= 100 && p->snd.chord.reso > 0 && p->snd.dark > 0 && p->snd.dark <= 1, "%s, look %u: its sound", VIBES[v].name, l);
            NEED(p->p[0] == 50 && p->p[1] == 50 && p->p[2] == 50 && p->p[3] == 50, "%s, look %u: BRIGHT, FUZZY, BOUNCY, DREAMY begin in the middle, with room both ways", VIBES[v].name, l);
        }
    for (v = 0; v < NVIBES; v++)
        for (w = v + 1u; w < NVIBES; w++) {
            NEED(profile(LOOK_NOW, v)->feel != profile(LOOK_NOW, w)->feel, "%s and %s have one manner", VIBES[v].name, VIBES[w].name);
            for (i = 0; i < 50u; i++, tunes++) {         /* PRESETS keeps the seed: it must not be the same tune in other clothes */
                creation_t c, d;
                mind_t x, y;
                tune_creation(&c, i * 7919u + 1u, v, ENGINE_BAND, LOOK_NOW);
                tune_creation(&d, i * 7919u + 1u, w, ENGINE_BAND, LOOK_NOW);
                band_unpack(c.ph.mind, &x);
                band_unpack(d.ph.mind, &y);
                same_tune += !memcmp(&x.subj[SUBJ_HOME], &y.subj[SUBJ_HOME], sizeof x.subj[0]);
            }
        }
    NEED(same_tune * 100u <= tunes, "%u of %u seeds give two vibes one tune", same_tune, tunes);
    printf("  the vibes: whole and in bounds, each with its own manner; of %u pairs with one seed %u have one tune\n", tunes, same_tune);
}

/* What somebody chose a vibe for has to be there still after ten minutes: the calm ones stay calm, the quick ones quick, and nobody leaves the room empty */
static void stays_itself(void)
{
    static const struct { uint8_t vibe, least, most; } IS[] = {{VIBE_RAINY_WINDOW, 1, 3}, {VIBE_BLACK_FUR, 1, 3}, {VIBE_3AM, 2, 7}, {VIBE_BIG_ROOM, 3, 8}, {VIBE_TOY_BOX, 5, 9}, {VIBE_LASER, 8, 14}, {VIBE_RUST_CLAWS, 5, 11}};
    static music_t m;
    uint32_t k, s, t, i;
    for (k = 0; k < sizeof IS / sizeof IS[0]; k++)
        for (s = 1; s <= 8u; s++) {
            creation_t c;
            uint32_t notes = 0, spell = 0, odd = 0, spells = 0;
            tune_creation(&c, s * 104729u, IS[k].vibe, ENGINE_BAND, LOOK_NOW);
            tune_begin(&m, &c);
            for (t = 1; t <= 10u * c.bpm10 / 40u * BAR; t++) {
                m.nev = 0;
                music_tick(&m);
                for (i = 0; i < m.nev; i++)
                    spell += m.ev[i].kind == EV_NOTE;
                if (t % (16u * BAR) == 0u) {
                    odd += spell < 16u * IS[k].least / 2u || spell > 16u * IS[k].most * 3u / 2u;
                    notes += spell, spell = 0, spells++;
                }
            }
            notes = notes * 2u / (spells * 16u);         /* (halves) */
            NEED(notes >= 2u * IS[k].least && notes <= 2u * IS[k].most && odd * 5u <= spells, "%s, seed %u: %u.%u notes a bar over ten minutes, and %u of %u spells unlike it", VIBES[IS[k].vibe].name, s, notes / 2u, notes % 2u * 5u, odd, spells);
        }
    printf("  ten minutes of eight tunes: the calm ones stay calm, the quick ones quick\n");
}

int main(void)
{
    earlier_looks();
    the_shelf();
    g_has_it();
    seen_as_heard();
    profiles();
    stays_itself();
    caught();
    goes_on();
    manners();
    looked_at();
    rough_hands();
    listens();
    newcomers();
    if (fails)
        printf("band: %d FAILED\n", fails);
    else
        printf("band: they remember\n");
    return fails != 0;
}

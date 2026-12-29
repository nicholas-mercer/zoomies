/* SPDX-License-Identifier: GPL-3.0-only */
#include "pets.h"

#define AGAIN_S 15u
#define ENGAGED_S 45u
#define A_MINUTE 2u                      /* the most bond a minute */

/* how each of them takes it: what it does to the mood, and whether it brings you closer. Pancake, Zed, G, Mr. Pickles */
static const struct { int8_t mood[NHOUSE]; uint8_t bond; } LIKES[NPET_ACTS] = {
    [PET_YARN] = {{14, 0, 0, 3}, 1u << WHO_PANCAKE},
    [PET_TONE] = {{3, 0, 7, 3}, 1u << WHO_G},                            /* attention. Finally */
    [PET_CREW + WHO_PANCAKE] = {{14, 0, 0, 0}, 1u << WHO_PANCAKE},
    [PET_CREW + WHO_ZED] = {{0, 14, 0, 0}, 1u << WHO_ZED},
    [PET_CREW + WHO_G] = {{0, 0, 14, 0}, 1u << WHO_G},
    [PET_CREW + WHO_PICKLES] = {{0, 0, -4, 14}, 1u << WHO_PICKLES},
    [PET_CATCH] = {{3, 24, 2, 3}, 1u << WHO_ZED},                        /* just so */
    [PET_KEEP] = {{14, 14, 14, 14}, 15u},
    [PET_NEW] = {{12, -12, 0, 5}, 1u << WHO_PANCAKE},                    /* Zed liked the old one */
    [PET_DROP] = {{12, -4, 10, 28}, 1u << WHO_PICKLES},                  /* G will not be outdone by a dog */
    [PET_TOY] = {{10, 0, 0, 6}, 1u << WHO_PANCAKE},
    [PET_CALM] = {{0, 12, 14, 0}, 1u << WHO_ZED | 1u << WHO_G},
    [PET_WILD] = {{8, 0, 0, 14}, 1u << WHO_PICKLES},
};

static void more(uint16_t *v) { *v = (uint16_t)(*v < 0xFFFFu ? *v + 1u : 0xFFFFu); }

void pets_hello(pets_now_t *n)
{
    uint8_t *b = (uint8_t *)n;
    uint32_t i;
    for (i = 0; i < sizeof *n; i++)
        b[i] = 0;
    for (i = 0; i < NHOUSE; i++)
        n->mood[i] = 56;                 /* you're back! However long it was */
    n->idle = 255;
}

void pets_did(pets_t *p, pets_now_t *n, uint32_t act)
{
    uint32_t i;
    if (act >= NPET_ACTS)
        return;
    if (act != PET_CALM && act != PET_WILD)
        n->idle = 0;
    if (act == PET_KEEP)                 /* (every box counts as kept, however quick) */
        more(&p->kept);
    if (n->wait[act])
        return;
    n->wait[act] = AGAIN_S;
    n->news = 1;
    if (act == PET_YARN)
        more(&p->yarn);
    if (act == PET_CATCH)
        more(&p->caught);
    if (act == PET_DROP)
        more(&p->drops);
    for (i = 0; i < NHOUSE; i++) {
        int32_t m = n->mood[i] + LIKES[act].mood[i];
        n->mood[i] = (uint8_t)(m < 35 ? 35 : m > 100 ? 100 : m);
        if ((LIKES[act].bond >> i & 1u) && n->got[i] < A_MINUTE && p->bond[i] < PET_BOND_MAX) {
            p->bond[i]++;
            n->got[i]++;
        }
    }
}

void pets_second(pets_t *p, pets_now_t *n, int playing, uint32_t zoom)
{
    uint32_t i, with = playing && n->idle < ENGAGED_S;
    n->tick = (uint8_t)((n->tick + 1u) % 60u);
    for (i = 0; i < NPET_ACTS; i++)
        n->wait[i] -= n->wait[i] != 0u;
    if (n->tick % 4u == 0u)              /* and back to how they always are */
        for (i = 0; i < NHOUSE; i++)
            n->mood[i] = (uint8_t)(n->mood[i] + (n->mood[i] < 50u) - (n->mood[i] > 50u));
    if (!n->tick)
        for (i = 0; i < NHOUSE; i++)
            n->got[i] = 0;
    if (with) {
        if (p->secs < 0xFFFFFFFFu)
            p->secs++;
        n->news = 1;
        n->calm = (uint8_t)(zoom <= 25u ? n->calm + 1u : 0u);
        n->wild = (uint8_t)(zoom >= 75u ? n->wild + 1u : 0u);
        if (n->calm >= 20u) {            /* a quiet stretch, or a wild one: twenty seconds of it */
            n->calm = 0;
            pets_did(p, n, PET_CALM);
        }
        if (n->wild >= 20u) {
            n->wild = 0;
            pets_did(p, n, PET_WILD);
        }
    }
    n->idle += n->idle < 255u;
}

uint32_t pets_level(const pets_t *p, uint32_t who)
{
    static const uint16_t AT[PET_LEVELS - 1u] = {8, 40, 120, 300};
    uint32_t l = 0;
    while (l < PET_LEVELS - 1u && p->bond[who] >= AT[l])
        l++;
    return l;
}

uint32_t pets_feel(const pets_now_t *n, uint32_t who)
{
    uint32_t m = n->mood[who];
    return m >= 90u ? 3u : m >= 76u ? 2u : m >= 62u ? 1u : 0u;
}

uint32_t pets_cheer(const pets_now_t *n)
{
    uint32_t i, c = 0;
    for (i = 0; i < NHOUSE; i++)
        c |= pets_feel(n, i) << (2u * i);
    return c;
}

void pets_write(const pets_t *p, uint8_t *to)
{
    static const uint8_t HEAD[8] = {'Z', 'P', 'E', 'T', 1, 0, 0, 0};
    const uint16_t v[8] = {p->bond[0], p->bond[1], p->bond[2], p->bond[3], p->yarn, p->caught, p->kept, p->drops};
    uint32_t i;
    for (i = 0; i < PETS_BYTES; i++)
        to[i] = i < 8u ? HEAD[i] : 0;
    for (i = 0; i < 4u; i++)
        to[8u + i] = (uint8_t)(p->secs >> (8u * i));
    for (i = 0; i < 8u; i++) {
        to[12u + 2u * i] = (uint8_t)v[i];
        to[13u + 2u * i] = (uint8_t)(v[i] >> 8);
    }
}

int pets_read(const uint8_t *from, uint32_t n, pets_t *p)
{
    uint16_t v[8];
    uint32_t i, ours = n >= 8u && from[0] == 'Z' && from[1] == 'P' && from[2] == 'E' && from[3] == 'T';
    for (i = 0; i < NHOUSE; i++)
        p->bond[i] = 0;
    p->secs = 0;
    p->yarn = p->caught = p->kept = p->drops = 0;
    if (ours && from[4] > 1u)
        return -1;
    if (!ours || n != PETS_BYTES)
        return 0;
    for (i = 0; i < 4u; i++)
        p->secs |= (uint32_t)from[8u + i] << (8u * i);
    for (i = 0; i < 8u; i++)
        v[i] = (uint16_t)(from[12u + 2u * i] | from[13u + 2u * i] << 8);
    for (i = 0; i < NHOUSE; i++)
        p->bond[i] = (uint16_t)(v[i] > PET_BOND_MAX ? PET_BOND_MAX : v[i]);
    p->yarn = v[4];
    p->caught = v[5];
    p->kept = v[6];
    p->drops = v[7];
    return 1;
}

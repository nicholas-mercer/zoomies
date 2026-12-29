/* SPDX-License-Identifier: GPL-3.0-only */
/* The room: window, shelves, the household, the yarn, and the four knobs along the bottom. It only looks at the
 * music (music/music.h), it never changes it. */
#pragma once
#include "sprites.h"
#include "../vibes.h"

#define FLOOR_Y 196                      /* the household sits here; the knobs' names are below */
#define DECK_Y 202
#define STRIP_H 120                      /* the screen goes out in two strips */

typedef struct { uint16_t coat, mark, patch, eye, muzzle, chest, feet, rim; } coat_t;
enum { G, PANCAKE, ZED, PICKLES, NPETS };
static const char *const *const PET_SPR[NPETS] = {SPR_G, SPR_PANCAKE, SPR_ZED, SPR_PICKLES};
static const coat_t PET_COAT[NPETS] = {
    {RGB(38, 34, 52), 0, 0, RGB(255, 200, 40), RGB(52, 47, 70), RGB(38, 34, 52), RGB(52, 47, 70), RGB(112, 104, 160)},
    {RGB(166, 124, 82), RGB(88, 60, 40), 0, RGB(150, 220, 110), RGB(240, 220, 190), RGB(226, 200, 164),
     RGB(240, 220, 190), RGB(70, 46, 34)},
    {RGB(108, 88, 76), RGB(54, 42, 40), RGB(232, 138, 62), RGB(150, 230, 170), RGB(244, 232, 214), RGB(244, 232, 214),
     RGB(244, 232, 214), RGB(46, 34, 36)},
    {RGB(30, 30, 38), 0, 0, RGB(150, 92, 48), RGB(58, 58, 70), RGB(236, 236, 240), RGB(236, 236, 240), RGB(100, 116, 136)},
};
static const int16_t PET_X[NPETS] = {10, 66, 122, 182};

static int pet_solid(const char *const *s, int32_t x, int32_t y)
{
    return x >= 0 && x < SPR_W && y >= 0 && y < SPR_H && s[y][x] != '.';
}

static void pet_draw(uint32_t who, int32_t oy, int32_t top, int blink)
{
    const char *const *s = PET_SPR[who];
    const coat_t *c = &PET_COAT[who];
    int32_t x, y, px = PET_X[who];
    for (y = -1; y <= SPR_H; y++)
        for (x = -1; x <= SPR_W; x++) {
            uint16_t k;
            if (!pet_solid(s, x, y)) {   /* a rim one pixel wide, so black fur reads on a dark room */
                if (pet_solid(s, x - 1, y) || pet_solid(s, x + 1, y) || pet_solid(s, x, y - 1) || pet_solid(s, x, y + 1))
                    cv_rect(px + 2 * x, top + 2 * y - oy, 2, 2, c->rim);
                continue;
            }
            switch (s[y][x]) {
            case 's': k = c->mark; break;
            case 'o': k = c->patch; break;
            case 'i': k = RGB(214, 130, 140); break;
            case 'e': k = blink ? c->rim : c->eye; break;
            case 'p': k = blink ? c->rim : C_BLACK; break;
            case 'n': k = who == PICKLES ? C_BLACK : RGB(226, 120, 130); break;
            case 'm': k = c->muzzle; break;
            case 'c': k = c->chest; break;
            case 'f': k = c->feet; break;
            case 't': k = RGB(240, 110, 130); break;
            default: k = c->coat;
            }
            cv_rect(px + 2 * x, top + 2 * y - oy, 2, 2, k);
        }
}

static void yarn_draw(const mball_t *b, uint32_t now, int32_t oy)
{
    static const uint16_t YARN[5] = {RGB(255, 96, 110), RGB(255, 190, 70), RGB(96, 214, 170), RGB(104, 170, 255),
                                     RGB(208, 130, 255)};
    static const uint8_t HALF[6] = {2, 4, 5, 5, 6, 6};   /* a round ball, half widths from the top */
    int32_t x, y, i, turn;
    music_place(b, now, &x, &y);
    y -= oy;
    if (y < -8 || y > STRIP_H + 8)
        return;
    if (now - b->hit_t < 9u)                             /* a puff where it lands */
        cv_rect(x - 10, y + 6, 20, 2, C_WHITE);
    for (i = 0; i < 12; i++) {
        int32_t w = HALF[i < 6 ? i : 11 - i];
        cv_rect(x - w, y - 6 + i, 2 * w, 1, YARN[b->degree % 5u]);
    }
    turn = b->dur ? (int32_t)((now - b->t0) / 6u % 4u) : 0;   /* the wound thread turns as it flies */
    if (turn & 1) {
        cv_line(x - 4, y + 2, x + 3, y - 3, C_WHITE);
        cv_line(x - 2, y + 4, x + 4, y, C_WHITE);
    } else {
        cv_line(x - 4, y - 2, x + 3, y + 3, C_WHITE);
        cv_line(x - 2, y - 4, x + 4, y, C_WHITE);
    }
}

typedef struct {
    const char *title;                   /* the vibe, or what just happened */
    const char *big, *small;             /* a control being turned: its name, and what it is */
    const char *knob[4];                 /* the page's four */
    uint8_t value[4], lit;               /* 0..100; which one is being turned, 4 none */
} deck_t;

static void centred(int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text((240 - text_w(f, s)) / 2, y, f, s, c);
}

static void shelf(int32_t x0, int32_t x1, int32_t y, uint16_t c)
{
    cv_rect(x0, y, x1 - x0, 4, c);
    cv_rect(x0 + 6, y + 4, 4, 5, c);
    cv_rect(x1 - 10, y + 4, 4, 5, c);
}

static void room_draw(const music_t *m, const vibe_t *v, const deck_t *d)
{
    uint32_t ms = plat_ms(), i;
    int32_t oy;
    for (oy = 0; oy < 240; oy += STRIP_H) {
        cv_begin(240, STRIP_H, v->wall);
        cv_rect(80, 46 - oy, 80, 52, RGB(14, 16, 40));                 /* the window */
        for (i = 0; i < 12u; i++)                                      /* stars */
            cv_rect(83 + (int32_t)(i * 53u % 73u), 50 + (int32_t)((i * i * 7u + i * 11u) % 43u) - oy, 2, 2, RGB(150, 150, 210));
        cv_rect(138, 54 - oy, 12, 12, RGB(255, 236, 180));             /* the moon */
        cv_rect(76, 44 - oy, 4, 54, v->rug);
        cv_rect(160, 44 - oy, 4, 54, v->rug);
        cv_rect(76, 42 - oy, 88, 4, v->rug);
        cv_rect(118, 46 - oy, 4, 52, v->rug);
        shelf(76, 164, MUS_SURF[SURF_SILL].y + 6 - oy, v->rug);
        shelf(2, 68, MUS_SURF[SURF_LEFT].y + 6 - oy, v->rug);
        shelf(172, 238, MUS_SURF[SURF_RIGHT].y + 6 - oy, v->rug);
        cv_rect(0, 172 - oy, 240, 30, v->floor);
        cv_rect(6, 188 - oy, 228, 12, v->rug);
        cv_rect(10, 191 - oy, 220, 2, v->glow);
        for (i = 0; i < NPETS; i++) {
            int asleep = !m->playing || i == PICKLES || (i == PANCAKE && m->zoom < 5u) || (i == ZED && m->zoom < 35u);
            int32_t hop = 0;
            if (i < (uint32_t)NCATS) {
                uint32_t t = m->now - m->cat_t[i];
                if (i == G)
                    asleep = !m->playing || t > 96u;                   /* up for a beat when it moves the bass */
                if (t < 20u)
                    hop = (int32_t)(t * (20u - t)) / (i == G ? 40 : 9);
            }
            pet_draw(i, oy, FLOOR_Y - 2 * SPR_H - hop, asleep || (ms + i * 1300u) % (3700u + i * 500u) < 130u);
            if (asleep) {
                int32_t up = (int32_t)((ms / 60u + i * 9u) % 24u);
                cv_text(PET_X[i] + 34 + up / 4, FLOOR_Y - 46 - up / 2 - oy, &FONT_XS, "Z", v->glow);
            }
        }
        for (i = 0; i < MUS_BALLS; i++)
            if (m->ball[i].live)
                yarn_draw(&m->ball[i], m->now, oy);
        if (d->big) {
            centred(2 - oy, &FONT_M, d->big, C_WHITE);
            centred(25 - oy, &FONT_XS, d->small, v->glow);
        } else {
            centred(10 - oy, &FONT_B, d->title, v->glow);
        }
        cv_rect(0, DECK_Y - oy, 240, 240 - DECK_Y, RGB(12, 11, 18));
        for (i = 0; i < 4u; i++) {
            int32_t x = 4 + (int32_t)i * 59;
            uint16_t c = d->lit == i ? C_WHITE : v->glow;
            cv_text(x + (55 - text_w(&FONT_XS, d->knob[i])) / 2, DECK_Y + 5 - oy, &FONT_XS, d->knob[i], c);
            cv_rect(x + 4, DECK_Y + 25 - oy, 47, 6, RGB(50, 46, 62));
            cv_rect(x + 4, DECK_Y + 25 - oy, d->value[i] * 47 / 100, 6, c);
        }
        cv_blit(0, (uint32_t)oy);
    }
}

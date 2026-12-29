/* SPDX-License-Identifier: GPL-3.0-only */
/* The room: night window, rug, the household, and yarn. M0 draws it; nothing here makes music yet. */
#pragma once
#include "sprites.h"

#define FLOOR_Y 222
#define MAX_BALLS 6u
#define STRIP_H 120                      /* the screen goes out in two strips */

typedef struct { int32_t y, vy; int16_t x; uint8_t live, colour, bounces; } ball_t;   /* y, vy in 1/256 pixel */
static ball_t ball[MAX_BALLS];
static uint32_t ball_next;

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
static uint32_t pet_perk;                /* until when the ears are up: yarn just dropped */

static void ball_drop(uint32_t white)    /* white key 0..15 */
{
    ball_t *b = &ball[ball_next++ % MAX_BALLS];
    b->x = (int16_t)(12 + white * 216u / 15u);
    b->y = 24 * 256;
    b->vy = 0;
    b->bounces = 0;
    b->colour = (uint8_t)(white % 5u);
    b->live = 1;
    pet_perk = plat_ms() + 400u;
}

static int room_step(void)               /* one step of 1/60 s; 1 when something moved */
{
    uint32_t i;
    int moved = 0;
    for (i = 0; i < MAX_BALLS; i++) {
        ball_t *b = &ball[i];
        if (!b->live)
            continue;
        moved = 1;
        b->vy += 70;
        b->y += b->vy;
        if (b->y > (FLOOR_Y - 6) * 256) {
            b->y = (FLOOR_Y - 6) * 256;
            b->vy = -b->vy * 5 / 8;
            if (++b->bounces > 6u)
                b->live = 0;
        }
    }
    return moved;
}

static uint32_t room_balls(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < MAX_BALLS; i++)
        n += ball[i].live;
    return n;
}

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

static void yarn_draw(const ball_t *b, int32_t oy)
{
    static const uint16_t YARN[5] = {RGB(255, 96, 110), RGB(255, 190, 70), RGB(96, 214, 170), RGB(104, 170, 255),
                                     RGB(208, 130, 255)};
    static const uint8_t HALF[6] = {2, 4, 5, 5, 6, 6};   /* a round ball, half widths from the top */
    int32_t cy = b->y / 256 - oy, i;
    for (i = 0; i < 12; i++) {
        int32_t w = HALF[i < 6 ? i : 11 - i];
        cv_rect(b->x - w, cy - 6 + i, 2 * w, 1, YARN[b->colour]);
    }
    cv_line(b->x - 4, cy - 2, b->x + 3, cy + 3, C_WHITE);   /* the wound thread */
    cv_line(b->x - 2, cy - 4, b->x + 4, cy, C_WHITE);
}

static void room_draw(const char *big)
{
    uint32_t now = plat_ms(), i;
    int32_t oy;
    for (oy = 0; oy < 240; oy += STRIP_H) {
        cv_begin(240, STRIP_H, RGB(46, 34, 72));                       /* the wall */
        cv_rect(76, 40 - oy, 88, 76, RGB(120, 84, 84));                /* the window */
        cv_rect(80, 44 - oy, 80, 68, RGB(20, 22, 56));
        for (i = 0; i < 12u; i++)                                      /* stars */
            cv_rect(82 + (int32_t)(i * 31u % 74u), 46 + (int32_t)(i * 25u % 62u) - oy, 2, 2, RGB(150, 150, 210));
        cv_rect(134, 52 - oy, 14, 14, RGB(255, 236, 180));             /* the moon */
        cv_rect(118, 44 - oy, 4, 68, RGB(120, 84, 84));
        cv_rect(80, 76 - oy, 80, 4, RGB(120, 84, 84));
        cv_rect(0, 196 - oy, 240, 44, RGB(92, 58, 58));                /* the floor and the rug */
        cv_rect(6, FLOOR_Y - 8 - oy, 228, 16, RGB(150, 70, 96));
        cv_rect(10, FLOOR_Y - 5 - oy, 220, 2, RGB(214, 120, 130));
        for (i = 0; i < NPETS; i++) {
            int blink = (now + i * 1300u) % (3700u + i * 500u) < 130u;
            int32_t hop = now < pet_perk ? 2 : 0;
            pet_draw(i, oy, FLOOR_Y - 2 * SPR_H - hop, blink);
        }
        for (i = 0; i < MAX_BALLS; i++)
            if (ball[i].live)
                yarn_draw(&ball[i], oy);
        cv_text((240 - text_w(&FONT_B, big)) / 2, 10 - oy, &FONT_B, big, RGB(255, 214, 160));
        cv_blit(0, (uint32_t)oy);
    }
}

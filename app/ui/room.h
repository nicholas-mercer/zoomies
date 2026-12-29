/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen. Every page is the same three things, so there is one thing to learn:
 *   the top     your four knobs, in the order they are on the FM-1, each a ball on a thread
 *   the middle  a picture of what they do, drawn from the sound itself
 *   the foot    where you are, or the words for what you are touching
 * Two colours a vibe: soft for what is at rest, yarn for what sounds or is set. White only for what is being touched or
 * is sounding this moment. Fur is the only other colour. It looks at the music, it never changes it. */
#pragma once
#include "fastmath.h"
#include "sprites.h"
#include "../vibes.h"

#define KNOBS_H 38
#define FLOOR_Y 199                      /* the household sits here */
#define STRIP_H 120                      /* the screen goes out in two strips */
#define STEP_X(s) (12 + (int32_t)(s) * 7)
#define DEG_Y(d) (152 - (int32_t)(d) * 6)        /* a note's height: 0..17 */

enum { PAGE_ROOM, PAGE_TONE, PAGE_CLAWS, PAGE_TOUCH, PAGE_WIGGLE, PAGE_SPACE, PAGE_CREW, PAGE_MISCHIEF, PAGE_BAND, NPAGES, PAGE_BOXES = NPAGES, PAGE_HELP };     /* (the boxes: from SAVE only; help: GLO, twice) */
#define NBOXES 16u

typedef struct { uint16_t coat, mark, patch, eye, muzzle, chest, feet, rim; } coat_t;
enum { G, PANCAKE, ZED, PICKLES, NPETS };
static const char *const *const PET_SPR[NPETS] = {SPR_G, SPR_PANCAKE, SPR_ZED, SPR_PICKLES};
static const coat_t PET_COAT[NPETS] = {
    {RGB(38, 34, 52), RGB(38, 34, 52), RGB(38, 34, 52), RGB(255, 200, 40), RGB(52, 47, 70), RGB(38, 34, 52), RGB(52, 47, 70),
     RGB(112, 104, 160)},
    {RGB(166, 124, 82), RGB(88, 60, 40), RGB(166, 124, 82), RGB(150, 220, 110), RGB(240, 220, 190), RGB(226, 200, 164),
     RGB(240, 220, 190), RGB(70, 46, 34)},
    {RGB(108, 88, 76), RGB(54, 42, 40), RGB(232, 138, 62), RGB(150, 230, 170), RGB(244, 232, 214), RGB(244, 232, 214),
     RGB(244, 232, 214), RGB(46, 34, 36)},
    {RGB(30, 30, 38), RGB(30, 30, 38), RGB(30, 30, 38), RGB(150, 92, 48), RGB(58, 58, 70), RGB(236, 236, 240),
     RGB(236, 236, 240), RGB(100, 116, 136)},
};

struct help_s;
typedef struct {
    const music_t *m;
    const vibe_t *v;
    uint32_t page;
    const char *knob[4];                 /* the page's four */
    uint8_t value[4], lit;               /* 0..100; which one is being turned, 4 none */
    const char *big, *right, *small;     /* the foot: a name, its value, and what it is in other words */
    const uint8_t *p;                    /* every control, 0..100 */
    uint32_t bpm;
    const char *key, *mood;
    const uint8_t *box;                  /* NBOXES: the vibe in each cardboard box + 1, 0 an empty one */
    uint32_t box_at, love;               /* the one last opened or packed; ms since something was kept */
    int zooming;                         /* ALGORITHM is being turned */
    const struct help_s *help;           /* help.h: what is being asked about */
    int led;                             /* following a clock */
    int8_t scope[SND_SCOPE];
} view_t;

static uint16_t mix(uint16_t a, uint16_t b, uint32_t t)          /* t 0..16: from a to b */
{
    uint32_t r = ((a >> 11) * (16u - t) + (b >> 11) * t) >> 4, g = ((a >> 5 & 63u) * (16u - t) + (b >> 5 & 63u) * t) >> 4,
             l = ((a & 31u) * (16u - t) + (b & 31u) * t) >> 4;
    return (uint16_t)(r << 11 | g << 5 | l);
}

static uint32_t root_of(uint32_t n)
{
    uint32_t r = 0;
    while ((r + 1u) * (r + 1u) <= n)
        r++;
    return r;
}

static int32_t watching = -1, groove;    /* what the awake ones look at (x), and how far they dip on the beat */

/* ----------------------------------------------------------------- fur --- */
static char fur_at(const char *const *a, int32_t na, const char *const *b, int32_t w, int32_t h, int32_t x, int32_t y)
{
    if (x < 0 || x >= w || y < 0 || y >= h)
        return '.';
    return y < na ? a[y][x] : b[y - na][x];
}

static void fur_draw(const char *const *a, int32_t na, const char *const *b, int32_t w, int32_t h, uint32_t who, int32_t px,
                     int32_t top, int blink)
{
    const coat_t *c = &PET_COAT[who];
    int32_t x, y;
    if (top - 2 + cv_oy >= STRIP_H || top + 2 * h + 2 + cv_oy < 0 || px >= 240 || px + 2 * w < 0)
        return;                          /* not in this strip */
    for (y = -1; y <= h; y++)
        for (x = -1; x <= w; x++) {
            char t = fur_at(a, na, b, w, h, x, y);
            uint16_t k;
            if ((t == 'e' || t == 'p') && watching >= 0 && a != SPR_RUN && a != SPR_DOG) {      /* the pupil goes to the side it looks to */
                int left = fur_at(a, na, b, w, h, x + 1, y) == 'e' || fur_at(a, na, b, w, h, x + 1, y) == 'p';
                if (t == 'p' || fur_at(a, na, b, w, h, x + (left ? 1 : -1), y) == 'p')
                    t = (watching < px + w) == left ? 'p' : 'e';
            }
            switch (t) {
            case '.':                    /* a rim one pixel wide, so black fur reads on a dark room */
                if (fur_at(a, na, b, w, h, x - 1, y) == '.' && fur_at(a, na, b, w, h, x + 1, y) == '.'
                    && fur_at(a, na, b, w, h, x, y - 1) == '.' && fur_at(a, na, b, w, h, x, y + 1) == '.')
                    continue;
                k = c->rim;
                break;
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
            cv_rect(px + 2 * x, top + 2 * y, 2, 2, k);
        }
}

static void sit(uint32_t who, int32_t x, int32_t foot, int asleep, uint16_t zs)
{
    uint32_t ms = plat_ms();
    if (asleep)                                          /* curled up, breathing */
        fur_draw(who == PICKLES ? SPR_DOG_NAP : SPR_NAP, NAP_H, 0, NAP_W, NAP_H, who, x - 4,
                 foot - 2 * NAP_H + ((ms + who * 700u) % 2800u < 1300u ? 1 : 0), 1);
    else
        fur_draw(PET_SPR[who], SPR_H, 0, SPR_W, SPR_H, who, x, foot - 2 * SPR_H + groove,
                 (ms + who * 1300u) % (3700u + who * 500u) < 130u);
    if (asleep) {
        int32_t up = (int32_t)((ms / 70u + who * 9u) % 24u);
        cv_text(x + 33 + up / 5, foot - 32 - up / 2, &FONT_XS, "Z", zs);
    }
}

static void run(uint32_t who, int32_t x, int32_t foot, uint32_t stride)
{
    static const uint8_t LEGS[4] = {0, 1, 2, 1};
    uint32_t k = LEGS[stride & 3u];
    fur_draw(who == PICKLES ? SPR_DOG : SPR_RUN, RUN_BODY, SPR_LEGS[k], RUN_W, RUN_H, who, x, foot - 2 * RUN_H - (k == 0u ? 5 : 0), 0);
}

/* ---------------------------------------------------------------- yarn --- */
static void dot(int32_t x, int32_t y, int32_t r, uint16_t c)
{
    int32_t i;
    for (i = -r; i <= r; i++) {
        int32_t w = (int32_t)root_of((uint32_t)(r * r + r - i * i));
        cv_rect(x - w, y + i, 2 * w + 1, 1, c);
    }
}

static void yarn(int32_t x, int32_t y, int32_t r, uint16_t c, uint16_t wind, uint32_t roll)      /* a wound ball */
{
    dot(x, y, r, c);
    if (r < 4)
        return;
    if (roll & 1u) {
        cv_line(x - r + 2, y + 2, x + r - 3, y - r + 2, wind);
        cv_line(x - r / 2, y + r - 1, x + r - 1, y, wind);
    } else {
        cv_line(x - r + 2, y - 2, x + r - 3, y + r - 2, wind);
        cv_line(x - r / 2, y - r + 1, x + r - 1, y, wind);
    }
}

static void strand(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)           /* two pixels thick */
{
    cv_line(x0, y0, x1, y1, c);
    cv_line(x0, y0 + 1, x1, y1 + 1, c);
}

static void centred(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x - text_w(f, s) / 2, y, f, s, c);
}

/* ---------------------------------------------------------- the middles --- */
/* where the ball is: it goes from each stitch that plays to the next, in time */
static void ball_at(const music_t *m, int32_t *x, int32_t *y, int32_t *land)
{
    uint32_t len = music_length(m), s = music_at(m, m->now / MUS_TICKS), t = s * MUS_TICKS + m->now % MUS_TICKS, a = s, b = s + 1u, i;
    int32_t from, to, y0, y1, d, h;
    for (i = 0; i < len && !music_plays(m, &m->hook[a % len]); i++)
        a += len - 1u;
    for (i = 0; i < len && !music_plays(m, &m->hook[b % len]); i++)
        b++;
    from = (int32_t)(s * MUS_TICKS) - (int32_t)((s + len - a % len) % len * MUS_TICKS);
    to = (int32_t)(b * MUS_TICKS);
    y0 = DEG_Y(music_degree(m, a % len)) - 7;
    y1 = DEG_Y(music_degree(m, b % len)) - 7;
    d = to - from;
    h = d / 5 > 30 ? 30 : 6 + d / 6;
    *x = STEP_X(0) + (int32_t)t * 7 / MUS_TICKS;
    t = (uint32_t)((int32_t)t - from);
    *y = y0 + (y1 - y0) * (int32_t)t / d - 4 * h * (int32_t)t / d * (d - (int32_t)t) / d;
    *land = (int32_t)t;
    if (*y < KNOBS_H + 8)
        *y = KNOBS_H + 8;
}

static void heart(int32_t x, int32_t y, uint16_t c)
{
    cv_rect(x + 1, y, 3, 2, c);
    cv_rect(x + 6, y, 3, 2, c);
    cv_rect(x, y + 1, 10, 3, c);
    cv_rect(x + 1, y + 4, 8, 2, c);
    cv_rect(x + 3, y + 6, 4, 1, c);
    cv_rect(x + 4, y + 7, 2, 1, c);
}

static int32_t swing_of(float t, int32_t r) { return (int32_t)(fm_sin_turns(t - fm_floorf(t)) * (float)r); }

/* where each vibe is: faint, behind everything, and moving a little. Gives what there is to look at, -1 for the yarn */
static int32_t backdrop(const view_t *w)
{
    const vibe_t *v = w->v;
    uint16_t dim = mix(v->ground, v->soft, 3), low = mix(v->ground, v->soft, 5);
    uint32_t ms = plat_ms(), i;
    float t = (float)(ms % 64000u) / 64000.0f;
    int32_t x, y;
    switch ((uint32_t)(v - VIBES)) {
    case 0:                                              /* a big room: beams, sweeping */
        for (i = 0; i < 5u; i++) {
            x = 24 + (int32_t)i * 48;
            y = x + swing_of(t * 5.0f + (float)i * 0.17f, 60);
            strand(x, KNOBS_H + 2, y, FLOOR_Y, dim);
            strand(x + 2, KNOBS_H + 2, y + 9, FLOOR_Y, dim);
        }
        break;
    case 1:                                              /* a moon, and not much else */
        dot(188, 82, 27, dim);
        dot(179, 75, 5, v->ground);
        dot(196, 90, 7, v->ground);
        dot(193, 69, 3, v->ground);
        break;
    case 2:                                              /* two wheels that turn each other */
        for (i = 0; i < 9u; i++) {
            float a = (float)i / 9.0f;
            x = 62 + swing_of(a + t * 4.0f, 28);
            y = 96 + swing_of(a + t * 4.0f + 0.25f, 28);
            dot(x, y, 5, dim);
            x = 121 + swing_of(a + 0.055f - t * 4.0f, 28);
            y = 116 + swing_of(a + 0.055f - t * 4.0f + 0.25f, 28);
            dot(x, y, 5, dim);
        }
        dot(62, 96, 25, dim);
        dot(62, 96, 9, v->ground);
        dot(121, 116, 25, dim);
        dot(121, 116, 9, v->ground);
        break;
    case 3:                                              /* the sun */
        dot(54, 86, 18, dim);
        for (i = 0; i < 12u; i++) {
            float a = (float)i / 12.0f + t;
            strand(54 + swing_of(a, 24), 86 + swing_of(a + 0.25f, 24), 54 + swing_of(a, i & 1u ? 32 : 38), 86 + swing_of(a + 0.25f, i & 1u ? 32 : 38), dim);
        }
        break;
    case 4:                                              /* the clock, and stars */
        for (i = 0; i < 26u; i++)
            if ((ms / 260u + i * 7u) % 23u)
                cv_rect(8 + (int32_t)(i * 89u % 226u), 44 + (int32_t)(i * 53u % 92u), 1 + (i % 3u == 0u), 1 + (i % 3u == 0u), low);
        cv_text(152, 58, &FONT_L, ms / 1000u & 1u ? "3:00" : "3 00", low);
        break;
    case 5:                                              /* balloons */
        for (i = 0; i < 4u; i++) {
            x = 36 + (int32_t)i * 56 + swing_of(t * 6.0f + (float)i * 0.3f, 5);
            y = 78 + (int32_t)(i * 37u % 30u) + swing_of(t * 9.0f + (float)i * 0.21f, 7);
            dot(x, y, 13, dim);
            dot(x, y + 5, 10, dim);
            cv_rect(x - 2, y + 15, 5, 3, dim);
            cv_line(x, y + 18, 36 + (int32_t)i * 56, y + 52, dim);
        }
        break;
    case 6:                                              /* the window, and rain down it */
        cv_rect(119, KNOBS_H + 2, 3, 128, dim);
        cv_rect(0, 104, 240, 3, dim);
        for (i = 0; i < 34u; i++) {
            x = (int32_t)(i * 71u % 238u);
            y = KNOBS_H + 2 + (int32_t)((ms / (7u + i % 4u) + i * 97u) % 150u);
            cv_rect(x, y, 1, 5 + (int32_t)(i % 5u), low);
        }
        break;
    default:                                             /* the dot. THE dot */
        x = 120 + swing_of(t * 23.0f, 70) + swing_of(t * 61.0f, 34);
        y = 104 + swing_of(t * 31.0f, 30) + swing_of(t * 83.0f, 18);
        dot(x, y, 6, mix(v->ground, v->yarn, 5));
        dot(x, y, 3, v->yarn);
        cv_rect(x - 1, y - 1, 2, 2, C_WHITE);
        return x;
    }
    return -1;
}

/* the shelf: a cardboard box for each white key, eight and eight. If there is a song in it, somebody is in it */
static void middle_boxes(const view_t *w)
{
    static const uint8_t WHO[NVIBES] = {PANCAKE, G, ZED, PANCAKE, ZED, PANCAKE, G, ZED};
    const vibe_t *v = w->v;
    uint32_t i;
    for (i = 0; i < NBOXES; i++) {
        int32_t x = 8 + (int32_t)(i % 8u) * 28, y = i < 8u ? 84 : 150, r, c;
        int at = i == w->box_at;
        uint16_t card = RGB(188, 142, 96), edge = RGB(134, 96, 62);
        if (!w->box[i]) {                                /* flat, and waiting */
            cv_rect(x, y + 17, 26, 1, mix(v->ground, v->soft, 8));
            cv_rect(x, y + 1, 1, 16, mix(v->ground, v->soft, 5));
            cv_rect(x + 25, y + 1, 1, 16, mix(v->ground, v->soft, 5));
            continue;
        }
        if (at && w->m->playing)
            y += groove;
        for (r = 0; r < 12; r++)                         /* a head, small, with a rim round it */
            for (c = 0; c < SPR_W; c++)
                if (PET_SPR[WHO[w->box[i] - 1u]][r][c] != '.')
                    cv_rect(x + 2 + c, y - 11 + r, 3, 3, PET_COAT[WHO[w->box[i] - 1u]].rim);
        for (r = 0; r < 12; r++)
            for (c = 0; c < SPR_W; c++) {
                char t = PET_SPR[WHO[w->box[i] - 1u]][r][c];
                const coat_t *k = &PET_COAT[WHO[w->box[i] - 1u]];
                if (t != '.')
                    cv_rect(x + 3 + c, y - 10 + r, 1, 1, t == 's' ? k->mark : t == 'o' ? k->patch : t == 'e' ? k->eye : t == 'p' ? C_BLACK
                            : t == 'i' || t == 'n' ? RGB(214, 130, 140) : t == 'm' ? k->muzzle : k->coat);
            }
        cv_rect(x - 2, y, 30, 3, edge);                  /* the flaps, the box, and a stripe of its yarn */
        cv_rect(x, y + 2, 26, 16, card);
        cv_rect(x, y + 8, 26, 4, VIBES[w->box[i] - 1u].yarn);
        if (at)
            cv_rect(x, y + 21, 26, 2, C_WHITE);
    }
    centred(120, 44, &FONT_XS, "white keys: tap to pack or open", v->soft);
    centred(120, 180, &FONT_XS, "hold one to pack over it", v->soft);
}

static void middle_room(const view_t *w)
{
    const music_t *m = w->m;
    const vibe_t *v = w->v;
    uint16_t faint = mix(v->ground, v->soft, 4), thread = mix(v->ground, v->yarn, 8);
    uint32_t s, i, len = music_length(m), since = m->now - m->bat_t, slam = m->now - m->slam_t;
    int32_t px = -1, py = 0, bx, by, land;
    int up = m->playing, charging = up && m->charge == CHARGE_BUILD, landed = up && slam < 192u;
    int zed_up = up && music_awake(m, WHO_ZED) && !m->caught && m->stir >= 10u && since < 40u;
    int32_t look = backdrop(w);
    uint16_t note = music_awake(m, WHO_PANCAKE) ? v->yarn : mix(v->ground, v->soft, 8);
    for (s = 0; s <= MUS_STEPS; s += 4u)                 /* the beats, and the bar */
        cv_rect(STEP_X(s) - 4, 154, s % 16u ? 2 : 3, s % 16u ? 2 : 5, faint);
    if (len < MUS_STEPS)                                 /* LEASH: where it starts over */
        cv_rect(STEP_X(len) - 4, KNOBS_H + 8, 1, 112, mix(v->ground, v->soft, 9));
    for (s = 0; s < len; s++) {                          /* the thread through the hook: it shakes with the sound */
        int32_t x = STEP_X(s), y;
        if (!music_plays(m, &m->hook[s]))
            continue;
        y = DEG_Y(music_degree(m, s));
        if (px >= 0) {
            int32_t lx = px, ly = py, k, n = (x - px) / 3 + 1;
            for (k = 1; k <= n; k++) {
                int32_t f = k * 256 / n, cx = px + (x - px) * k / n, sag = f * (256 - f) / 4096 * (x - px) / 40;
                int32_t cy = py + (y - py) * k / n + sag + (k < n && m->playing ? w->scope[cx & 255] * 18 / 127 : 0);
                cv_line(lx, ly, cx, cy, thread);
                lx = cx;
                ly = cy;
            }
        }
        px = x;
        py = y;
    }
    for (s = 0; s < MUS_STEPS; s++) {
        int32_t x = STEP_X(s), y = DEG_Y(m->hook[s].deg);
        uint32_t ago = m->now - m->hit_t[s];
        if (s < len && music_awake(m, WHO_ZED) && m->spark[s].rank != 255u && music_plays(m, &m->spark[s])) {
            int32_t sy = DEG_Y(m->spark[s].deg + 1);     /* Zed's: little crosses, above */
            cv_rect(x - 2, sy, 5, 1, v->soft);
            cv_rect(x, sy - 2, 1, 5, v->soft);
        }
        if (s < len && music_plays(m, &m->hook[s])) {
            y = DEG_Y(music_degree(m, s));
            dot(x, y, ago < 12u ? 5 : 3, ago < 12u ? C_WHITE : note);
        } else {
            cv_rect(x, y, 2, 2, faint);                  /* a ghost: ZOOMIES brings it in */
        }
        if (m->keep[s]) {                                /* yours: a ring that wears thin */
            y = DEG_Y(m->drop[s]);
            dot(x, y, 4, m->keep[s] > 2u ? C_WHITE : v->soft);
            dot(x, y, 2, v->ground);
        }
    }
    if (up) {
        ball_at(m, &bx, &by, &land);
        watching = look >= 0 ? look : bx;
    }
    if (landed && slam < 60u)                            /* everyone is in the air */
        run(G, 6, FLOOR_Y - (int32_t)(slam * (60u - slam)) / 16, 0);
    else
        sit(G, 6, FLOOR_Y, !up || !music_awake(m, WHO_G), v->soft);
    if (landed)                                          /* he comes through .. */
        run(PICKLES, 100 + (int32_t)slam * 3 / 2 - (slam > 100u ? 300 : 0), FLOOR_Y + 2, m->now / 6u);
    else if (charging)                                   /* .. having heard something .. */
        sit(PICKLES, 100 + (int32_t)(m->now / 4u % 3u) - 1, FLOOR_Y, 0, v->soft);
    else                                                 /* .. in his sleep, which is where the chords come from */
        sit(PICKLES, 100, FLOOR_Y, !up || music_awake(m, WHO_PICKLES), v->soft);
    if (zed_up) {                                        /* she goes up for the stitch, and it moves */
        int32_t t = (int32_t)since, x = STEP_X(m->bat), y = DEG_Y(m->hook[m->bat].deg);
        int32_t foot = FLOOR_Y - (FLOOR_Y - y - 26) * 4 * t / 40 * (40 - t) / 40;
        run(ZED, x - 40 < 0 ? 0 : x - 40, foot, 0);
        if (t < 24)
            dot(x, y, 6, C_WHITE);
    } else {
        sit(ZED, 194, FLOOR_Y, !up || !music_awake(m, WHO_ZED), v->soft);
    }
    if (up) {
        i = m->now / 8u;
        if (music_awake(m, WHO_PANCAKE)) {
            run(PANCAKE, bx - 52, FLOOR_Y + 2, i);       /* he never quite gets it */
            run(PANCAKE, bx - 52 + 7 * MUS_STEPS + 24, FLOOR_Y + 2, i);
            yarn(bx, by, 6, C_WHITE, v->yarn, m->now / 10u);
        } else {
            sit(PANCAKE, 52, FLOOR_Y, 1, v->soft);
        }
        for (s = 0; s < MUS_BOUNCES; s++) {              /* and what you dropped */
            const bounce_t *b = &m->bounce[s];
            int32_t t = (int32_t)(m->now - b->from * MUS_TICKS), d = (int32_t)((b->to - b->from) * MUS_TICKS), h;
            if (!b->live || !d || t < 0 || t > d)
                continue;
            h = (int32_t)(b->to - b->from) * 11;
            yarn(bx, DEG_Y(b->deg) - 4 * h * t / d * (d - t) / d, 5, v->yarn, C_WHITE, m->now / 7u);
        }
    } else {
        sit(PANCAKE, 52, FLOOR_Y, 1, v->soft);
    }
}

#define PIC_X0 14
#define PIC_X1 226
#define PIC_Y 100

static float setting(const view_t *w, uint32_t p) { return (float)w->p[p] / 100.0f; }

/* a curve as a thread, from a function of 0..1 giving -1..1 */
typedef float (*curve_t)(const view_t *w, float x);
static void plot(const view_t *w, curve_t f, int32_t y, int32_t h, uint16_t c)
{
    int32_t x, py = 0;
    for (x = PIC_X0; x <= PIC_X1; x += 2) {
        int32_t cy = y - (int32_t)(f(w, (float)(x - PIC_X0) / (float)(PIC_X1 - PIC_X0)) * (float)h);
        if (x > PIC_X0)
            strand(x - 2, py, x, cy, c);
        py = cy;
    }
}

static float curve_tone(const view_t *w, float x) { return snd_wave(x * 2.0f, setting(w, P_SHAPE)); }
static float curve_wide(const view_t *w, float x)
{
    return snd_wave(x * 2.0f * (1.0f + 0.12f * setting(w, P_WIDE)) + 0.12f * setting(w, P_WIDE), setting(w, P_SHAPE));
}
static float curve_chonk(const view_t *w, float x) { (void)w; return fm_sin_turns(x); }
static float curve_claws(const view_t *w, float x)
{
    static uint32_t n = 1;
    float y = snd_curl(snd_wave(x * 2.0f, setting(w, P_SHAPE)), setting(w, P_GROWL), setting(w, P_GRIT)) * 1.3f;
    float ring = fm_sin_turns(x * 2.0f * 7.0f) * fm_expf(-6.0f * (x * 2.0f - fm_floorf(x * 2.0f)));
    n = n * 1664525u + 1013904223u;
    return fm_clampf(y + setting(w, P_SQUELCH) * 0.4f * ring + setting(w, P_AIR) * ((float)(n >> 20) / 2048.0f - 1.0f) * 0.5f, -1.2f, 1.2f);
}
static float curve_level(const view_t *w, float x)       /* three seconds would be too small to read: the axis is bent */
{
    float t = x * x * 2.2f, tail = 0.06f + 0.5f * setting(w, P_TAIL);
    float a = 1.0f - fm_expf(-t / (0.004f * fm_exp2f(setting(w, P_SOFT) * 7.0f)));
    return a * ((1.0f - tail) * fm_expf(-t / (0.045f * fm_exp2f(setting(w, P_LENGTH) * 4.8f)))
                + tail * fm_expf(-t / (0.15f * fm_exp2f(setting(w, P_TAIL) * 4.3f))));
}
static float curve_snap(const view_t *w, float x)
{
    return setting(w, P_SNAP) * fm_expf(-x * x * 2.2f / (0.045f * fm_exp2f(setting(w, P_LENGTH) * 4.8f)));
}
static float curve_wiggle(const view_t *w, float x)
{
    return fm_sin_turns(x * (0.7f + 7.0f * setting(w, P_SPEED) * setting(w, P_SPEED))) * (0.05f + 0.95f * setting(w, P_AMOUNT));
}

static void middle_space(const view_t *w)
{
    static const uint8_t GAPS[6] = {12, 16, 24, 36, 48, 72};             /* pixels: 48 a beat */
    const vibe_t *v = w->v;
    int32_t gap = GAPS[w->p[P_GAP] * 599u / 10000u], x = 26, i, r = 11;
    uint32_t fade = 16, haze = w->p[P_ROOMY];
    for (i = 0; i < (int32_t)haze; i++)                                  /* the room: dust, more of it further away */
        cv_rect(20 + i * 67 % 208, 56 + (i * i * 13 + i * 29) % 92, 2, 2, mix(v->ground, v->soft, 3u + (uint32_t)i % 6u));
    for (i = 0; i < 12 && x < 232 && fade > 1u && r > 1; i++) {          /* the ball, and its echoes */
        int32_t y = 118 - r;
        yarn(x, y, r, mix(v->ground, i ? v->yarn : C_WHITE, fade), mix(v->ground, i ? v->ground : v->yarn, fade), (uint32_t)i);
        if (!i && w->p[P_ECHO] < 4u)
            break;
        x += gap;
        r = r * (60 + (int32_t)w->p[P_ECHO] * 35 / 100) / 100;
        fade = fade * (50u + w->p[P_ECHO] * 42u / 100u) / 100u;
    }
    for (i = 0; i < 4; i++) {                                            /* PUMP: how far each beat ducks */
        int32_t k, d = (int32_t)w->p[P_PUMP] * 16 / 100, x0 = 24 + i * 48, py = 128 + d;
        for (k = 4; k <= 48; k += 4) {
            int32_t cy = 128 + d * (48 - k) / 48 * (48 - k) / 48;
            strand(x0 + k - 4, py, x0 + k, cy, mix(v->ground, v->yarn, 9));
            py = cy;
        }
    }
}

static void middle_crew(const view_t *w)
{
    static const uint8_t WHO[4] = {PANCAKE, ZED, G, PICKLES};
    uint32_t i;
    int32_t y;
    for (i = 0; i < 4u; i++) {                                           /* each on a pile of yarn as high as they are loud */
        int32_t x = 30 + (int32_t)i * 60, top = FLOOR_Y - 8 - (int32_t)w->value[i] * 88 / 100;
        for (y = FLOOR_Y - 4; y > top; y -= 7)
            yarn(x + ((FLOOR_Y - y) / 7 % 2 ? 4 : -4), y, 6, w->lit == i ? C_WHITE : w->v->yarn, w->v->ground, (uint32_t)y / 7u);
        sit(WHO[i], x - 20, (w->value[i] ? y + 8 : FLOOR_Y), !w->value[i] || !w->m->playing, w->v->soft);
    }
}

static const char *digits(uint32_t v)
{
    static char t[8];
    uint32_t n = 7;
    t[7] = 0;
    do {
        t[--n] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v && n);
    return t + n;
}

static void middle_band(const view_t *w)
{
    const vibe_t *v = w->v;
    uint32_t beat = w->m->now / (4u * MUS_TICKS) % 4u, in = w->m->now % (4u * MUS_TICKS), i;
    centred(76, 62, &FONT_L, digits(w->bpm), w->lit == 0u ? C_WHITE : v->yarn);
    centred(76, 98, &FONT_XS, "beats a minute", v->soft);
    centred(180, 62, &FONT_L, w->key, w->lit == 1u ? C_WHITE : v->yarn);
    centred(180, 98, &FONT_XS, w->mood, w->lit == 2u ? C_WHITE : v->soft);
    for (i = 0; i < 4u; i++) {                                           /* the count: a ball on each beat */
        int32_t late = (int32_t)w->value[3] / 12;
        int now = w->m->playing && i == beat;
        yarn(48 + (int32_t)i * 48, 134 - (now ? (int32_t)(in * (96u - in)) / 200 : 0), 6, now ? C_WHITE : mix(v->ground, v->yarn, 9), v->ground, i);
        dot(72 + (int32_t)i * 48 + late, 136, 2, v->soft);               /* and where SWING puts what is between */
    }
    centred(120, 156, &FONT_XS, w->led ? "following the clock that comes in" : "tap any white key in time: that's the tempo", v->soft);
}

/* ------------------------------------------------------------- the rest --- */
static void knobs(const view_t *w)
{
    uint32_t i;
    if (w->zooming) {                                    /* ALGORITHM: one long thread, with both its ends named */
        int32_t at = 14 + (int32_t)w->m->zoom * 212 / 100;
        cv_text(10, 3, &FONT_S, "CALM", w->v->soft);
        centred(120, 3, &FONT_S, "ZOOMIES", C_WHITE);
        cv_text(230 - text_w(&FONT_S, "CHAOS"), 3, &FONT_S, "CHAOS", w->v->soft);
        cv_rect(14, 28, 212, 1, mix(w->v->ground, w->v->soft, 7));
        cv_rect(14, 27, at - 14, 3, C_WHITE);
        yarn(at, 28, 6, C_WHITE, w->v->yarn, (uint32_t)at / 5u);
        return;
    }
    for (i = 0; i < 4u; i++) {
        int32_t x = 30 + (int32_t)i * 60, at = x - 22 + (int32_t)w->value[i] * 44 / 100;
        int lit = w->lit == i;
        centred(x, 3, &FONT_S, w->knob[i], lit ? C_WHITE : w->v->soft);
        cv_rect(x - 22, 28, 45, 1, mix(w->v->ground, w->v->soft, 7));
        cv_rect(x - 22, 27, at - x + 22, 3, lit ? C_WHITE : w->v->yarn);
        dot(at, 28, 4, lit ? C_WHITE : w->v->yarn);
    }
}

static void paw(int32_t x, int32_t y, uint16_t c)        /* a print, 11 across */
{
    cv_rect(x + 3, y + 5, 5, 4, c);
    cv_rect(x + 2, y + 6, 7, 2, c);
    cv_rect(x, y + 3, 2, 3, c);
    cv_rect(x + 3, y, 2, 3, c);
    cv_rect(x + 6, y, 2, 3, c);
    cv_rect(x + 9, y + 3, 2, 3, c);
}

static void foot(const view_t *w)
{
    const vibe_t *v = w->v;
    uint32_t i;
    int32_t room = 224 - (w->right ? text_w(&FONT_M, w->right) + 8 : 0);
    const felucca_font_t *f = text_w(&FONT_M, w->big) <= room ? &FONT_M : &FONT_B;
    cv_text(8, f == &FONT_M ? 200 : 204, f, w->big, w->lit < 4u ? C_WHITE : v->yarn);
    if (w->right)
        cv_text(232 - text_w(&FONT_M, w->right), 200, &FONT_M, w->right, C_WHITE);
    cv_text(8, 223, &FONT_XS, w->small, v->soft);
    if (text_w(&FONT_XS, w->small) > 155 || w->lit < 4u)
        return;
    if (w->page == PAGE_ROOM)
        for (i = 0; i < 5u; i++)                         /* ZOOMIES */
            paw(168 + (int32_t)i * 13, 226, w->m->zoom >= 10u + i * 20u ? v->yarn : mix(v->ground, v->soft, 5));
    else if (w->page < NPAGES)
        for (i = 0; i < NPAGES; i++)                     /* which page */
            dot(176 + (int32_t)i * 7, 231, i == w->page ? 3 : 1, i == w->page ? v->yarn : v->soft);
}

static void hearts(const view_t *w)      /* something was kept */
{
    uint32_t i;
    for (i = 0; i < 6u && w->love < 1500u; i++) {
        int32_t t = (int32_t)w->love - (int32_t)i * 90;
        if (t > 0 && t < 1050)
            heart(20 + (int32_t)i * 38 + ((t / 130 & 1) ? 2 : 0), 160 - t / 10, i & 1u ? C_WHITE : w->v->yarn);
    }
}

static void help_draw(const struct help_s *h, const view_t *w);

static void screen_draw(const view_t *w)
{
    static const uint8_t HOST[NPAGES] = {0, PANCAKE, ZED, G, ZED, PANCAKE, 0, 0, 0};
    const vibe_t *v = w->v;
    uint32_t slam = w->m->now - w->m->slam_t;
    int32_t oy, shake = w->m->playing && slam < 28u ? ((slam / 4u & 1u) ? 3 : -3) : 0;       /* he is not a small dog */
    watching = -1;
    groove = w->m->playing && w->m->now % (4u * MUS_TICKS) < 30u ? 2 : 0;
    for (oy = 0; oy < 240; oy += STRIP_H) {
        cv_begin(240, STRIP_H, v->ground);
        cv_oy = shake - oy;                                     /* everything below is in screen rows */
        switch (w->page) {
        case PAGE_ROOM: case PAGE_MISCHIEF: middle_room(w); break;
        case PAGE_TONE:
            if (w->p[P_CHONK] > 3u)
                plot(w, curve_chonk, PIC_Y, 4 + w->p[P_CHONK] * 40 / 100, mix(v->ground, v->soft, 8));
            if (w->p[P_WIDE] > 3u)
                plot(w, curve_wide, PIC_Y, 36, mix(v->ground, v->yarn, 6));
            plot(w, curve_tone, PIC_Y, 36, v->yarn);
            break;
        case PAGE_CLAWS: plot(w, curve_claws, PIC_Y, 36, v->yarn); break;
        case PAGE_TOUCH:
            plot(w, curve_snap, 146, 84, mix(v->ground, v->soft, 9));
            plot(w, curve_level, 146, 84, v->yarn);
            break;
        case PAGE_WIGGLE: plot(w, curve_wiggle, PIC_Y, 40, v->yarn); break;
        case PAGE_SPACE: middle_space(w); break;
        case PAGE_CREW: middle_crew(w); break;
        case PAGE_BOXES: middle_boxes(w); break;
        case PAGE_HELP: help_draw(w->help, w); break;
        default: middle_band(w); break;
        }
        if (w->page >= PAGE_TONE && w->page <= PAGE_SPACE)
            sit(HOST[w->page], 100, FLOOR_Y, !w->m->playing, v->soft);
        hearts(w);
        cv_rect(0, FLOOR_Y, 240, 41, v->ground);         /* (paws end at the floor) */
        cv_rect(0, FLOOR_Y, 240, 1, mix(v->ground, v->soft, 5));
        if (w->page != PAGE_HELP)
            knobs(w);
        foot(w);
        cv_oy = 0;
        cv_blit(0, (uint32_t)oy);
    }
}

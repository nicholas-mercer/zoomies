/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen. Every page is the same three things, so there is one thing to learn:
 *   the top     your four knobs, in the order they are on the FM-1, each a ball on a thread
 *   the middle  a picture of what they do, drawn from the sound itself
 *   the foot    where you are, or the words for what you are touching
 * A vibe has two colours: yarn for what sounds or is set, soft for scenery. Words are ink, which is soft taken most of the
 * way to white, so they read the same in every vibe. White only for what is being touched or is sounding this moment. Fur
 * is the only other colour, and red for what went wrong. It looks at the music, it never changes it. */
#pragma once
#include "fastmath.h"
#include "heard.h"
#include "sprites.h"
#include "type.h"
#include "../vibes.h"

/* Where things go, top to bottom. For words these are the top row of a capital's ink, not of its cell: AT() turns one into
 * the other. 4 pixels between things that belong together, 8 at the edge */
#define INSET 8
#define NEAR 4
#define LABEL_Y 6                        /* the knobs' names */
#define TRACK_Y 27                       /* .. and their threads */
#define KNOBS_H 36
#define STATUS_Y 39                      /* kept for not saved, following clock, caught: each has its own place */
#define STATUS_H 15
#define FLOOR_Y 191                      /* a ledge, FLOOR_H thick: the household sits on it, and the foot is under it */
#define FLOOR_H 2
#define NAME_Y 199
#define SMALL_Y 221
#define AT(y, F) ((y) - F##_TOP)
#define COLUMN_W 58
#define COLUMN(i) (33 + (int32_t)(i) * COLUMN_W)     /* the middle of a knob's: even, and the longest name clears the glass */
_Static_assert(NAME_Y - (FLOOR_Y + FLOOR_H) >= NEAR, "the title touches the floor");
_Static_assert(SMALL_Y - (NAME_Y + UI_TITLE_CAP) >= NEAR, "the foot's two lines touch");
_Static_assert(240 - (SMALL_Y + UI_TEXT_CAP) >= INSET, "the foot is on the edge");
_Static_assert(TRACK_Y - 4 - (LABEL_Y + UI_LABEL_CAP) >= NEAR && KNOBS_H > TRACK_Y + 6, "a knob's name touches its ball");

#define PAWS_X 169                       /* ROOM's five paws, right of the small words */
#define PAGES_X 170                      /* the page dots, right of the title */
#define LED_X 74
#define HELP_CHIPS_Y 155                 /* the same three on a help card, in two rows */
#define SAYS_UNSAVED "not saved"
#define SAYS_LED "following clock"
#define SAYS_CAUGHT "caught"

#define STRIP_H 120                      /* the screen goes out in two strips */
#define STEP_X(s) (12 + (int32_t)(s) * 7)
#define DEG_Y(d) (148 - (int32_t)(d) * 11 / 2)   /* a note's height: 0..17 */

#define BOX_SHUT 255u
enum { PAGE_ROOM, PAGE_TONE, PAGE_CLAWS, PAGE_TOUCH, PAGE_WIGGLE, PAGE_SPACE, PAGE_CREW, PAGE_MISCHIEF, PAGE_BAND, NPAGES, PAGE_BOXES = NPAGES, PAGE_HELP, PAGE_PETS, PAGE_RULES, PAGE_PAWS, ALL_PAGES };     /* (the boxes: from SAVE only; help: GLO, twice; the household: SEL, twice; the rules: three times; paws on: FX, twice, or for as long as black key 11 is held) */

typedef struct { uint16_t coat, mark, patch, eye, muzzle, chest, feet, rim; } coat_t;
enum { G, PANCAKE, ZED, PICKLES, NPETS };
static const char *const *const PET_SPR[NPETS] = {SPR_G, SPR_PANCAKE, SPR_ZED, SPR_PICKLES};
static const coat_t PET_COAT[NPETS] = {
    {RGB(38, 34, 52), RGB(38, 34, 52), RGB(38, 34, 52), RGB(222, 226, 140), RGB(52, 47, 70), RGB(38, 34, 52), RGB(52, 47, 70),
     RGB(112, 104, 160)},
    {RGB(154, 116, 78), RGB(70, 48, 36), RGB(214, 142, 80), RGB(214, 206, 96), RGB(230, 182, 132), RGB(248, 242, 232),
     RGB(248, 242, 232), RGB(60, 40, 30)},
    {RGB(124, 102, 82), RGB(60, 48, 42), RGB(224, 134, 66), RGB(184, 218, 96), RGB(244, 234, 222), RGB(232, 184, 128),
     RGB(222, 178, 126), RGB(48, 36, 38)},
    {RGB(32, 31, 38), RGB(150, 146, 156), RGB(32, 31, 38), RGB(158, 92, 48), RGB(92, 88, 98), RGB(248, 242, 232),
     RGB(248, 242, 232), RGB(104, 118, 138)},
};

struct help_s;
typedef struct {
    const music_t *m;
    const vibe_t *v;
    uint32_t page;
    const char *knob[4];                 /* the page's four */
    uint8_t value[4], lit;               /* 0..100; which one is being turned, 4 none */
    const char *word[4];                 /* .. in words, where a number says nothing */
    const char *next;                    /* the button that goes on from here, and to what. 0: the page dots */
    uint8_t lean[4];                     /* PAWS ON: the key held for each, 1..4, 0 none */
    uint8_t in_time;                     /* .. PULSE and SWELL, 1, or WOBBLE and SHINE */
    uint8_t woven;                       /* .. and in the tune, to stay */
    uint8_t yours, hold;                 /* notes of yours in the air; a hold being counted, 0..100 */
    const char *big, *right, *small;     /* the foot: a name, its value, and what it is in other words */
    const uint8_t *p;                    /* every control, 0..100 */
    uint32_t bpm;
    const char *key, *mood;
    const uint8_t *box;                  /* NBOXES: the vibe in each cardboard box + 1, 0 an empty one, BOX_SHUT one that can't be read */
    const char *boxes, *boxes_do;        /* what is the matter with them, 0 nothing; and what to do about it */
    uint32_t box_at, love;               /* the one last opened or packed; ms since something was kept */
    int zooming;                         /* ALGORITHM is being turned */
    uint8_t pat;                         /* whose pattern is looked at: PAT_TUNE, but while a pet's key is held at MISCHIEF */
    const char *notes;                   /* whose notes from outside count, and how to change it */
    uint8_t only;                        /* the knobs that do something for whoever is held, a bit each */
    const struct help_s *help;           /* help.h: what is being asked about */
    uint32_t huff;                       /* ms since something was changed that Zed liked as it was */
    uint32_t lap, here;                  /* ms since Mr. Pickles set off, and since you came to this page */
    uint32_t stare, snug;                /* ms G has been up close, wanting you, 0 not; ms since you gave in */
    int led;                             /* following a clock */
    int caught, unsaved, moods_off;      /* a loop is held; flash would not take it; moods stay out of the music */
    uint8_t level[4], feel[4];           /* by WHO_*: how well they know you, 0..4; how they feel, 0..3 */
    uint32_t secs, kept;                 /* played together; put in boxes */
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

static int zed_wide, zed_back, zed_calm;         /* her mood: something changed; she is not speaking to you; all is as it should be */
static int g_soft, g_wide;               /* G: melting; staring at you */
static int pc_happy, pc_best;            /* Pancake: something lovely just happened; there is a party, so he is wearing his bandana */
static int32_t watching = -1, groove;    /* what the awake ones look at (x), and how far they dip on the beat */

/* ----------------------------------------------------------------- fur --- */
static char fur_at(const char *const *a, int32_t na, const char *const *b, int32_t w, int32_t h, int32_t x, int32_t y)
{
    if (x < 0 || x >= w || y < 0 || y >= h)
        return '.';
    return y < na ? a[y][x] : b[y - na][x];
}

static uint16_t fur_of(char t, uint32_t who, int blink)
{
    const coat_t *c = &PET_COAT[who];
    switch (t) {
    case 's': return c->mark;
    case 'o': return c->patch;
    case 'i': return who == G ? RGB(132, 82, 96) : RGB(214, 130, 140);
    case 'r': return c->rim;
    case 'u': return (who == G ? g_wide && !blink : zed_wide) ? c->eye : c->mark;
    case 'e': return blink ? c->rim : c->eye;
    case 'p': return blink ? c->rim : C_BLACK;
    case 'n': return who == PICKLES || who == G ? C_BLACK : who == PANCAKE ? RGB(204, 104, 84) : RGB(226, 120, 130);
    case 'm': return c->muzzle;
    case 'c': return c->chest;
    case 'f': return c->feet;
    case 't': return RGB(240, 110, 130);
    case 'k': return RGB(30, 26, 30);
    case 'w': return RGB(248, 242, 232);
    case 'L':
        if (who == PANCAKE)
            return pc_best ? RGB(24, 32, 84) : c->chest;
        return RGB(226, 92, 168);
    case 'l':
        if (who == PANCAKE)
            return pc_best ? RGB(48, 104, 220) : c->chest;
        return who == PICKLES ? RGB(116, 76, 214) : RGB(255, 104, 100);
    case 'y': return RGB(236, 226, 190);
    default: return c->coat;
    }
}

static int32_t fur_z = 2;                /* screen pixels to one of theirs */
static int fur_flip;                     /* facing left */
static void fur_draw(const char *const *a, int32_t na, const char *const *b, int32_t w, int32_t h, uint32_t who, int32_t px,
                     int32_t top, int blink)
{
    const coat_t *c = &PET_COAT[who];
    int32_t x, y;
    if (top - fur_z + cv_oy >= STRIP_H || top + fur_z * h + fur_z + cv_oy < 0 || px >= 240 || px + fur_z * w < 0)
        return;                          /* not in this strip */
    for (y = -1; y <= h; y++)
        for (x = -1; x <= w; x++) {
            int32_t u = fur_flip ? w - 1 - x : x;
            char t = fur_at(a, na, b, w, h, u, y);
            uint16_t k;
            if ((t == 'e' || t == 'p') && watching >= 0 && (w == SPR_W || w == DOG_W)) {      /* the pupil goes to the side it looks to */
                int left = fur_at(a, na, b, w, h, u + 1, y) == 'e' || fur_at(a, na, b, w, h, u + 1, y) == 'p';
                if (t == 'p' || fur_at(a, na, b, w, h, u + (left ? 1 : -1), y) == 'p')
                    t = (watching < px + w * fur_z / 2) == left ? 'p' : 'e';
            }
            if (t == '.') {              /* a rim one pixel wide, so black fur reads on a dark room */
                if (fur_at(a, na, b, w, h, u - 1, y) == '.' && fur_at(a, na, b, w, h, u + 1, y) == '.'
                    && fur_at(a, na, b, w, h, u, y - 1) == '.' && fur_at(a, na, b, w, h, u, y + 1) == '.')
                    continue;
                k = c->rim;
            } else {
                k = fur_of(t, who, blink);
            }
            cv_rect(px + fur_z * x, top + fur_z * y, fur_z, fur_z, k);
        }
}

static void sit(uint32_t who, int32_t x, int32_t foot, int asleep, uint16_t zs)
{
    uint32_t ms = plat_ms();
    if (who == PICKLES) {
        if (asleep)                                      /* flat out, running in his dreams */
            fur_draw(SPR_PICKLES_NAP, FLOP_H - 1, SPR_PICKLES_KICK[ms % 8000u < 2600u ? ms / 130u & 1u : 0u], FLOP_W, FLOP_H, who, x - 12,
                     foot - 2 * FLOP_H + (ms % 2600u < 1200u ? 1 : 0), 1);
        else                                             /* the tail never stops */
            fur_draw(SPR_PICKLES, DOG_H - DOG_TAIL, SPR_PICKLES_TAIL[ms / 140u & 1u], DOG_W, DOG_H, who, x - 6, foot - 2 * DOG_H + groove,
                     ms % 4300u < 130u);
    } else if (asleep && who == ZED && ms % 19000u < 5000u) {   /* one leg in the air, as she does */
        cv_rect(x + 27, foot - 31, 8, 15, PET_COAT[ZED].rim);
        cv_rect(x + 29, foot - 29, 4, 13, PET_COAT[ZED].coat);
        cv_rect(x + 29, foot - 29, 4, 4, PET_COAT[ZED].feet);
        cv_rect(x + 29, foot - 23, 4, 2, PET_COAT[ZED].mark);
    }
    if (asleep && who == G) {                            /* he has the pillow. It is your pillow */
        cv_rect(x - 6, foot - 8, 54, 7, RGB(104, 62, 134));
        cv_rect(x - 4, foot - 10, 50, 10, RGB(104, 62, 134));
        cv_rect(x - 4, foot - 10, 50, 2, RGB(146, 98, 176));
        foot -= 7;
    }
    if (who == PICKLES)
        ;
    else if (asleep && who == PANCAKE)                   /* on his back, making biscuits in the air */
        fur_draw(SPR_PANCAKE_PAWS[ms % 9000u < 4000u ? ms / 420u & 1u : 0u], KNEAD, SPR_PANCAKE_NAP, NAP_W, NAP_H, who, x - 4,
                 foot - 2 * NAP_H + (ms % 3200u < 1500u ? 1 : 0), 0);
    else if (asleep)                                     /* curled up, breathing */
        fur_draw(who == ZED ? SPR_ZED_NAP : SPR_G_NAP, NAP_H, 0, NAP_W, NAP_H, who, x - 4,
                 foot - 2 * NAP_H + ((ms + who * 700u) % 2800u < 1300u ? 1 : 0), 1);
    else if (who == ZED)                                 /* she does not dance. A slow blink is as good as it gets */
        fur_draw(zed_back ? SPR_ZED_BACK : SPR_ZED, SPR_H, 0, SPR_W, SPR_H, who, x, foot - 2 * SPR_H,
                 !zed_wide && ms % (zed_calm ? 2600u : 4700u) < (zed_calm ? 800u : 130u));
    else
        fur_draw(who == PANCAKE && (pc_happy || ms % 6000u < 1500u) ? SPR_PANCAKE_LOVE
                 : who == G && g_soft ? SPR_G_SOFT : PET_SPR[who], SPR_H, 0, SPR_W, SPR_H, who, x, foot - 2 * SPR_H + groove,
                 (ms + who * 1300u) % (3700u + who * 500u) < 130u);
    if (asleep) {
        int32_t up = (int32_t)((ms / 70u + who * 9u) % 24u);
        cv_text(x + 33 + up / 5, foot - 32 - up / 2, &UI_TEXT, "Z", zs);
    }
}

static void run(uint32_t who, int32_t x, int32_t foot, uint32_t stride)
{
    static const uint8_t LEGS[4] = {0, 1, 2, 1};
    uint32_t k = LEGS[stride & 3u];
    if (who == PICKLES) {
        fur_draw(SPR_PICKLES_RUN, LAP_H - LAP_LEGS, SPR_PICKLES_LEGS[k], LAP_W, LAP_H, who, x, foot - 2 * LAP_H - (k == 0u ? 6 : 0), 0);
        return;
    }
    fur_draw(who == ZED ? SPR_ZED_RUN : who == PANCAKE ? SPR_PANCAKE_RUN : SPR_G_RUN, RUN_BODY, SPR_LEGS[k], RUN_W, RUN_H, who, x, foot - 2 * RUN_H - (k == 0u ? 5 : 0),
             who == PANCAKE && pc_happy);
}

/* ---------------------------------------------------------------- yarn --- */
static uint16_t ink_of(const vibe_t *v) { return mix(v->soft, C_WHITE, 8); }        /* words */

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

static void hoop(int32_t x, int32_t y, int32_t r, uint16_t c, uint16_t in)
{
    dot(x, y, r, c);
    dot(x, y, r - 2, in);
}

/* ---------------------------------------------------------- the middles --- */
static int stitch_plays(const music_t *m, uint32_t s) { return (int)music_look(m, PAT_TUNE, s).on; }
static int32_t stitch_deg(const music_t *m, uint32_t s) { return music_look(m, PAT_TUNE, s).deg; }
static uint32_t tune_step(const music_t *m)              /* the one you hear: the next may have been thought of already */
{
    uint32_t len = m->len[PAT_TUNE];
    return (m->shown + len - (m->step - m->now / MUS_TICKS > 1u)) % len;
}

/* where the ball is: it goes from each stitch that plays to the next, in time */
static void ball_at(const music_t *m, int32_t *x, int32_t *y, int32_t *land)
{
    uint32_t len = m->len[PAT_TUNE], s = tune_step(m), t = s * MUS_TICKS + m->now % MUS_TICKS, a = s, b = s + 1u, i;
    int32_t from, to, y0, y1, d, h;
    for (i = 0; i < len && !stitch_plays(m, a % len); i++)
        a += len - 1u;
    for (i = 0; i < len && !stitch_plays(m, b % len); i++)
        b++;
    from = (int32_t)(s * MUS_TICKS) - (int32_t)((s + len - a % len) % len * MUS_TICKS);
    to = (int32_t)(b * MUS_TICKS);
    y0 = DEG_Y(stitch_deg(m, a % len)) - 7;
    y1 = DEG_Y(stitch_deg(m, b % len)) - 7;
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

/* n when it has just happened, and down to nothing over so many ticks: quick at first, then easy */
static int32_t fades(uint32_t age, uint32_t over, int32_t n)
{
    uint32_t left = age < over ? over - age : 0u;
    return (int32_t)((uint32_t)n * (left * 64u / over) * (left * 64u / over) / 4096u);
}
static void frame(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    cv_rect(x0, y0, x1 - x0, 2, c);
    cv_rect(x0, y1 - 2, x1 - x0, 2, c);
    cv_rect(x0, y0, 2, y1 - y0, c);
    cv_rect(x1 - 2, y0, 2, y1 - y0, c);
}

/* where each vibe is: faint, behind everything, and moving a little. Gives what there is to look at, -1 for the yarn */
static int32_t backdrop(const view_t *w)
{
    const vibe_t *v = w->v;
    uint16_t dim = mix(v->ground, v->soft, 3), low = mix(v->ground, v->soft, 5);
    uint32_t ms = plat_ms(), i;
    float t = (float)(ms % 64000u) / 64000.0f;
    int32_t x, y;
    const lately_t h = heard(w->m);
    switch ((uint32_t)(v - VIBES)) {
    case VIBE_BIG_ROOM: {                /* a huge room, and there is light at the far end. It opens with every chord, and eases back; G's notes run along the floor */
        int32_t open = fades(h.chord, 360u, 9), glow = fades(h.g, 60u, 2), lit = w->m->playing ? (int32_t)(w->m->stir / 34u) : 0, k;
        for (k = 0; k < 4; k++) {        /* one frame inside the other, nearest first */
            int32_t half = (108 - 27 * k) + open * (4 - k) / 3, up = (62 - 15 * k) + open * (4 - k) / 5;
            frame(120 - half, 98 - up, 120 + half, 98 + up, mix(v->ground, v->soft, 2u + (uint32_t)k));
        }
        x = 14 + open / 2;
        cv_rect(120 - x, 90 - open / 3, 2 * x, 24 + open / 2, mix(v->ground, v->yarn, (uint32_t)(3 + lit + open / 3)));                  /* the light */
        cv_rect(119, 90 - open / 3, 2, 24 + open / 2, v->ground);
        for (i = 0; i < 5u; i++)         /* and what of it reaches you */
            cv_line(120 + ((int32_t)i - 2) * 8, 126, 120 + ((int32_t)i - 2) * 52, FLOOR_Y - 1, mix(v->ground, v->yarn, (uint32_t)(2 + glow)));
        break;
    }
    case VIBE_BLACK_FUR:                                              /* a moon, and not much else */
        dot(188, 82, 27, dim);
        dot(179, 75, 5, v->ground);
        dot(196, 90, 7, v->ground);
        dot(193, 69, 3, v->ground);
        break;
    case VIBE_RUST_CLAWS:                                              /* two wheels that turn each other */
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
    case VIBE_SUNBEAM:                                              /* the sun */
        dot(54, 86, 18, dim);
        for (i = 0; i < 12u; i++) {
            float a = (float)i / 12.0f + t;
            strand(54 + swing_of(a, 24), 86 + swing_of(a + 0.25f, 24), 54 + swing_of(a, i & 1u ? 32 : 38), 86 + swing_of(a + 0.25f, i & 1u ? 32 : 38), dim);
        }
        break;
    case VIBE_3AM: {                     /* a lamp, a window with the night in it, and a clock. It gets later: a minute a chapter */
        const uint16_t warm = RGB(255, 188, 112);
        uint32_t late = w->m->chapter % 60u;
        int32_t up = fades(h.chord, 200u, 2);
        char at[5] = {'3', ':', (char)('0' + late / 10u), (char)('0' + late % 10u), 0};
        for (i = 0; i < 33u; i++)        /* the light it gives, down to the floor, and the pool it stands in */
            cv_rect(170 - (int32_t)i, 92 + (int32_t)i * 3, 29 + (int32_t)i * 2, 3, mix(v->ground, warm, (uint32_t)(3 + up) - i / 14u));
        for (i = 0; i < 6u; i++)
            cv_rect(118 + (int32_t)(i * i), FLOOR_Y - 1 - (int32_t)i, 134 - 2 * (int32_t)(i * i), 1, mix(v->ground, warm, (uint32_t)(3 + up)));
        cv_rect(183, 98, 3, FLOOR_Y - 98, mix(v->ground, warm, 5));
        for (i = 0; i < 5u; i++)         /* the shade */
            cv_rect(174 - (int32_t)i * 2, 72 + (int32_t)i * 4, 21 + (int32_t)i * 4, 4, mix(v->ground, warm, (uint32_t)(7 + up)));
        cv_rect(20, 48, 76, 66, mix(v->ground, C_BLACK, 9));
        for (i = 0; i < 9u; i++)         /* the stars. When Zed says something, one of them heard */
            cv_rect(26 + (int32_t)(i * 29u % 62u), 53 + (int32_t)(i * 19u % 52u), 1 + (i % 4u == 0u), 1 + (i % 4u == 0u), i == w->m->bars % 9u && h.zed < 40u ? v->yarn : low);
        frame(18, 46, 98, 116, low);
        cv_rect(57, 46, 2, 70, low);
        cv_text(112, 52, &UI_TITLE, at, low);
        break;
    }
    case VIBE_TOY_BOX:                                              /* balloons */
        for (i = 0; i < 4u; i++) {
            x = 36 + (int32_t)i * 56 + swing_of(t * 6.0f + (float)i * 0.3f, 5);
            y = 78 + (int32_t)(i * 37u % 30u) + swing_of(t * 9.0f + (float)i * 0.21f, 7);
            dot(x, y, 13, dim);
            dot(x, y + 5, 10, dim);
            cv_rect(x - 2, y + 15, 5, 3, dim);
            cv_line(x, y + 18, 36 + (int32_t)i * 56, y + 52, dim);
        }
        break;
    case VIBE_RAINY_WINDOW: {            /* the window, and rain down it. A drop of Zed's is one you can see: it lands on the sill, and spreads */
        uint16_t sky = mix(v->ground, v->soft, (uint32_t)(1 + fades(h.chord, 480u, 1)));
        cv_rect(0, KNOBS_H + 2, 240, 128, sky);
        cv_rect(119, KNOBS_H + 2, 3, 128, dim);
        cv_rect(0, 104, 240, 3, dim);
        for (i = 0; i < 30u; i++) {
            x = (int32_t)(i * 71u % 238u);
            y = KNOBS_H + 2 + (int32_t)((ms / (11u + i % 5u) + i * 97u) % 150u);
            if (y < KNOBS_H + 124)
                cv_rect(x, y, 1, 5 + (int32_t)(i % 5u), low);
        }
        cv_rect(0, KNOBS_H + 130, 240, 3, dim);
        if (h.zed < 120u) {
            int32_t far = (int32_t)h.zed / 7;
            x = 30 + (int32_t)((w->m->now - h.zed) / MUS_TICKS * 47u % 180u);
            cv_rect(x - far, KNOBS_H + 128, 2 * far + 2, 1, mix(sky, v->yarn, (uint32_t)(2 + fades(h.zed, 120u, 8))));
            if (h.zed < 30u)
                dot(x, KNOBS_H + 126 - (int32_t)h.zed / 6, 2, v->yarn);
        }
        break;
    }
    case VIBE_SOFA: {                    /* from the floor. The sofa over you, daylight under its edge, and G's shadow, which is not the size he is. It is his notes that move it */
        int32_t held = h.g < h.g_for ? (int32_t)(h.g < 48u ? h.g : 48u) : fades(h.g - h.g_for, 72u, 48), sag = fades(h.g, 72u, 5), big = held / 4, foot = 172;
        uint16_t dark = mix(v->ground, C_BLACK, 11), day = mix(v->ground, v->soft, 3);
        cv_rect(0, 86, 240, foot - 86, day);                                             /* what light gets in */
        cv_rect(0, foot, 240, FLOOR_Y - foot, mix(v->ground, v->soft, 2));
        x = 120 - h.g_semi % 13 * 2;     /* (he leans with the tune) */
        for (y = 0; y < foot - 120 + big; y += 2) {                                      /* shoulders, and a back that gets wider */
            int32_t wide = 17 + big / 3 + (int32_t)root_of((uint32_t)(y * (18 + big / 2)));
            cv_rect(x - wide, 120 - big + y, 2 * wide, 2, dark);
        }
        dot(x, 112 - big, 21 + big / 3, dark);
        for (i = 0; i < 20u; i++) {      /* ears */
            int32_t ear = 20 + big / 3, e = (int32_t)i;
            cv_rect(x - ear, 106 - big - ear + e, 1 + e * 3 / 4, 1, dark);
            cv_rect(x + ear - e * 3 / 4, 106 - big - ear + e, 1 + e * 3 / 4, 1, dark);
        }
        cv_rect(0, foot, 240, 2, mix(v->ground, v->soft, 4));
        if (held > 6 || ms % 5300u < 5100u)
            for (i = 0; i < 2u; i++)     /* his eyes: wide while he means it, nearly shut while he waits */
                cv_rect(x - 13 + (int32_t)i * 18, 110 - big - held / 16, 8, 2 + held / 8, mix(dark, v->yarn, (uint32_t)(5 + held / 6)));
        cv_rect(0, KNOBS_H + 2, 240, 42 + sag, dark);                                    /* and the sofa, that gives when he lands on a note */
        for (i = 0; i < 24u; i++)
            cv_rect((int32_t)i * 10 + 2, KNOBS_H + 44 + sag, 6, 5 + (int32_t)(i * 7u % 4u), dark);
        cv_rect(10, KNOBS_H + 44, 13, FLOOR_Y - KNOBS_H - 44, dark);
        cv_rect(217, KNOBS_H + 44, 13, FLOOR_Y - KNOBS_H - 44, dark);
        for (i = 0; i < 7u; i++)         /* dust: it falls all the time, and jumps with him */
            cv_rect(30 + (int32_t)(i * 61u % 178u), 90 + (int32_t)((ms / 90u + i * 37u) % 78u) - sag * 2, 2, 1, low);
        break;
    }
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
    static const uint8_t WHO[NVIBES] = {PANCAKE, G, ZED, PANCAKE, ZED, PANCAKE, G, ZED, G};  /* by VIBE_* */
    const vibe_t *v = w->v;
    uint32_t i;
    for (i = 0; i < NBOXES; i++) {
        int32_t x = 8 + (int32_t)(i % 8u) * 28, y = i < 8u ? 87 : 147, r, c;
        int at = i == w->box_at;
        uint16_t card = RGB(188, 142, 96), edge = RGB(134, 96, 62);
        if (!w->box[i]) {                                /* flat, and waiting */
            cv_rect(x, y + 17, 26, 1, mix(v->ground, v->soft, 8));
            cv_rect(x, y + 1, 1, 16, mix(v->ground, v->soft, 5));
            cv_rect(x + 25, y + 1, 1, 16, mix(v->ground, v->soft, 5));
            continue;
        }
        if (w->box[i] == BOX_SHUT) {                     /* shut, nobody looks out, and crossed out */
            cv_rect(x - 2, y, 30, 3, edge);
            cv_rect(x, y + 2, 26, 16, card);
            for (c = 0; c < 10; c++) {
                cv_rect(x + 8 + c, y + 5 + c, 2, 1, C_WHITE);
                cv_rect(x + 17 - c, y + 5 + c, 2, 1, C_WHITE);
            }
            if (at)
                cv_rect(x, y + 21, 26, 2, C_WHITE);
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
                if (t != '.')
                    cv_rect(x + 3 + c, y - 10 + r, 1, 1, fur_of(t, WHO[w->box[i] - 1u], 0));
            }
        cv_rect(x - 2, y, 30, 3, edge);                  /* the flaps, the box, and a stripe of its yarn */
        cv_rect(x, y + 2, 26, 16, card);
        cv_rect(x, y + 8, 26, 4, VIBES[w->box[i] - 1u].yarn);
        if (at)
            cv_rect(x, y + 21, 26, 2, C_WHITE);
    }
    centred(120, AT(59, UI_TEXT), &UI_TEXT, w->boxes ? w->boxes : "white keys: tap to pack or open", ink_of(v));
    centred(120, AT(177, UI_TEXT), &UI_TEXT, w->boxes ? w->boxes_do : "hold one to pack over it", ink_of(v));
}

/* left alone too long: G comes right up to the glass. Then you touch something, and that was all he wanted */
static void close_up(const view_t *w)
{
    int snug = w->snug < 3000u;
    uint32_t t = snug ? w->snug : w->stare, in = snug ? 600u : t < 600u ? t : 600u;
    int32_t down = 66 - (int32_t)in * 66 / 600, look = watching;
    if (snug && t > 2500u)
        down = (int32_t)(t - 2500u) * 66 / 500;
    watching = -1;                                       /* (not at the yarn. At you) */
    g_wide = !snug;
    fur_z = 3;
    fur_draw(snug ? SPR_G_SOFT : SPR_G, SPR_H, 0, SPR_W, SPR_H, G, 4, FLOOR_Y - 60 + down, !snug && t % 3100u > 2950u);
    fur_z = 2;
    g_wide = 0;
    watching = look;
    if (snug && t < 2500u) {
        heart(66, FLOOR_Y - 58 - (int32_t)(t / 250u % 3u), w->v->yarn);
        cv_text(66, FLOOR_Y - 44, &UI_TEXT, "purr", ink_of(w->v));
    } else if (!snug && t > 1200u) {
        cv_text(66, FLOOR_Y - 58, t > 5000u ? &UI_LABEL : &UI_TEXT, t > 5000u ? "HEY." : t > 3000u ? "dad." : "hey.", C_WHITE);
    }
}

/* pitbull zoomies: a lap of the whole room, t 0..LAP. Where he is (x), and which way he is going */
#define LAP 192
static int32_t lap_at(int32_t t, int *left)
{
    int32_t d = t * 632 / LAP;                           /* out to the right, all the way back, and in again to where he sleeps */
    *left = d >= 158 && d < 474;
    return d < 158 ? 92 + d : d < 474 ? 250 - (d - 158) : d - 474 - 66;
}

static void theirs(const view_t *w)      /* a pet's key is held at MISCHIEF: their pattern, all of it, and where it starts over */
{
    const music_t *m = w->m;
    const vibe_t *v = w->v;
    uint32_t pat = w->pat, len = m->len[pat], now = (m->at[pat] + len - 1u) % len, s;
    uint16_t faint = mix(v->ground, v->soft, 4);
    if (pat == PAT_CHORD) {
        for (s = 0; s < len; s++)
            cv_rect(20 + (int32_t)s * 26, 126 - (int32_t)m->way[s] * 11, 20, 6, s == m->cbar / m->pace % len ? C_WHITE : mix(v->ground, v->yarn, 9));
        cv_rect(18 + (int32_t)len * 26, KNOBS_H + 8, 1, 108, mix(v->ground, v->soft, 9));
        return;
    }
    cv_rect(STEP_X(len) - 4, KNOBS_H + 8, 1, 108, mix(v->ground, v->soft, 9));
    for (s = 0; s < len; s++) {
        step_t t = music_look(m, pat, s);
        int32_t y = pat == PAT_BASS && !m->led ? 140 - t.deg * 5 : DEG_Y(t.deg);
        if (t.on)
            dot(STEP_X(s), y, s == now ? 5 : 3, s == now && m->playing ? C_WHITE : v->yarn);
        else
            cv_rect(STEP_X(s), y, 2, 2, s == now && m->playing ? C_WHITE : faint);
    }
}

static void middle_room(const view_t *w)
{
    const music_t *m = w->m;
    const vibe_t *v = w->v;
    uint16_t faint = mix(v->ground, v->soft, 4), thread = mix(v->ground, v->yarn, 8);
    uint32_t s, i, len = w->pat == PAT_TUNE ? m->len[PAT_TUNE] : 0u, since = m->now - m->bat_t, fixed = m->now - m->fix_t, slam = m->now - m->slam_t;
    int32_t px = -1, py = 0, bx, by, land;
    int up = m->playing, charging = up && m->charge == CHARGE_BUILD, landed = up && slam < 192u;
    int32_t lap = up && slam < LAP ? (int32_t)slam : up && w->lap < 4000u ? (int32_t)w->lap * LAP / 4000 : -1, dog = 120;
    int left = 0, chase = lap >= 0 && music_awake(m, WHO_PANCAKE), flee = landed && music_awake(m, WHO_ZED);
    int zed_up = up && !flee && music_awake(m, WHO_ZED) && fixed < 40u;
    int32_t look = backdrop(w);
    uint16_t note = music_awake(m, WHO_PANCAKE) ? v->yarn : mix(v->ground, v->soft, 8);
    if (up && len) {                                     /* now: left to right is time, and this is how far it has got */
        int32_t x = STEP_X(tune_step(m));
        cv_rect(x, KNOBS_H + 20, 1, 154 - KNOBS_H - 20, faint);
        for (s = 0; s < 5u; s++)
            cv_rect(x - (int32_t)s, 154 + (int32_t)s, 2 * (int32_t)s + 1, 1, ink_of(v));
    }
    for (s = 0; s <= MUS_STEPS; s += 4u)                 /* the beats, and the bar */
        cv_rect(STEP_X(s) - 4, 154, s % 16u ? 2 : 3, s % 16u ? 2 : 5, faint);
    if (!len)
        theirs(w);
    else if (len < MUS_STEPS)                            /* LEASH: where it starts over */
        cv_rect(STEP_X(len) - 4, KNOBS_H + 8, 1, 108, mix(v->ground, v->soft, 9));
    for (s = 0; s < len; s++) {                          /* the thread through the hook: it shakes with the sound */
        int32_t x = STEP_X(s), y;
        if (!stitch_plays(m, s))
            continue;
        y = DEG_Y(stitch_deg(m, s));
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
    if (m->led) {                                        /* G has the tune: his notes, as low as they are, each until the next */
        uint32_t at = tune_step(m);
        for (s = 0; s < len; s++) {
            int32_t deg = stitch_deg(m, s), semi = 12 * (deg / 5) + MUS_MOOD[m->mood % NMOODS][deg % 5];
            for (i = 1; s + i < len && i < 8u && !stitch_plays(m, s + i); i++)
                ;
            if (stitch_plays(m, s))
                cv_rect(STEP_X(s) - 3, 146 - semi * 3 / 2, (int32_t)i * 7 - 2, 5, !music_awake(m, WHO_G) ? faint : up && at >= s && at < s + i ? C_WHITE : mix(v->ground, v->yarn, 9));
        }
    }
    for (s = 0; s < MUS_STEPS; s++) {
        int32_t x = STEP_X(s), y = DEG_Y(stitch_deg(m, s));
        uint32_t ago = m->now - m->hit_t[s];
        step_t z = s < len ? music_beside(m, PAT_SPARK, s) : (step_t){0, 0, 0}, p = m->led && s < len ? music_beside(m, PAT_BASS, s) : (step_t){0, 0, 0};
        if (z.on && music_awake(m, WHO_ZED)) {
            int32_t sy = DEG_Y(z.deg + 1);               /* Zed's: little crosses, above. Where they are beside the tune this time: they may drift */
            cv_rect(x - 2, sy, 5, 1, v->soft);
            cv_rect(x, sy - 2, 1, 5, v->soft);
        }
        if (p.on)                                        /* (what he says back to G) */
            dot(x, DEG_Y(p.deg), 3, note);
        if (s < len && !m->led && stitch_plays(m, s))
            dot(x, y, ago < 12u ? 5 : 3, ago < 12u ? C_WHITE : note);
        else if (s < len && !m->led)
            cv_rect(x, y, 2, 2, faint);                  /* a ghost: ZOOMIES brings it in */
        for (i = 0; i < m->puts.in; i++)                 /* yours, in a caught tune: a dot like the others, in a ring. It stays */
            if (m->puts.put[i].step == s && s < len) {
                int32_t deg = stitch_deg(m, s), at = m->led ? 148 - (12 * (deg / 5) + MUS_MOOD[m->mood % NMOODS][deg % 5]) * 3 / 2 : y;     /* (in G's tune, on his note) */
                hoop(x, at, 7, C_WHITE, v->ground);
                dot(x, at, ago < 12u ? 5 : 3, ago < 12u ? C_WHITE : m->led && music_awake(m, WHO_G) ? v->yarn : note);
                break;
            }
        if (m->keep[s]) {                                /* in the air: a ring with nothing in it, smaller every time round. His answer has ears */
            int his = (int)(m->his >> s & 1u);
            int32_t big = m->keep[s] > 3u ? 5 : m->keep[s] > 1u ? 4 : 3;
            y = DEG_Y(m->drop[s]);
            if (his)
                for (i = 0; i < 3u; i++) {
                    cv_rect(x - big, y - big - 2 + (int32_t)i, 1 + (int32_t)i, 1, v->yarn);
                    cv_rect(x + big - (int32_t)i, y - big - 2 + (int32_t)i, 1 + (int32_t)i, 1, v->yarn);
                }
            hoop(x, y, big, his ? v->yarn : C_WHITE, v->ground);
            if (up && m->rang == s && m->now - m->rang_t < 12u)
                dot(x, y, big + 1, C_WHITE);             /* full: it sounds */
            if (music_you(m, s))
                centred(x < 14 ? 14 : x, AT(y > 66 ? y - 16 : y + 10, UI_TEXT), &UI_TEXT, "you", C_WHITE);
        }
    }
    if (up) {
        ball_at(m, &bx, &by, &land);
        watching = look >= 0 ? look : bx;
    }
    look = watching;
    if (lap >= 0)
        dog = lap_at(lap, &left) + 30;
    if (up && (charging || lap >= 0 || plat_ms() % 11000u < 1900u))
        watching = dog < 0 ? 0 : dog;                    /* he is watching that dog */
    if (w->stare || w->snug < 3000u)
        ;                                                /* G is up close: see below */
    else if (landed && slam < 60u)                       /* everyone is in the air */
        run(G, 6, FLOOR_Y - (int32_t)(slam * (60u - slam)) / 16, 0);
    else
        sit(G, 6, FLOOR_Y, !up || !music_awake(m, WHO_G), v->soft);
    watching = look;
    if (lap >= 0 && dog < 110 && up && music_awake(m, WHO_G) && !w->stare && w->snug >= 3000u && !(landed && slam < 60u))
        cv_text(50, FLOOR_Y - 48, &UI_TEXT, "grrr", C_WHITE);
    if (lap >= 0) {                                      /* laps! */
        if (chase) {                                     /* and Pancake after him: best day ever */
            int pl;
            int32_t px2 = lap_at(lap > 24 ? lap - 24 : 0, &pl) - (lap < 24 ? (24 - lap) * 3 : 0);
            pc_happy = 1;
            fur_flip = pl;
            run(PANCAKE, px2, FLOOR_Y, (uint32_t)lap / 5u + 1u);
        }
        fur_flip = left;
        run(PICKLES, dog - 30, FLOOR_Y, (uint32_t)lap / 5u);
        fur_flip = 0;
    }
    else if (charging)                                   /* .. having heard something .. */
        sit(PICKLES, 104 + (int32_t)(m->now / 4u % 3u) - 1, FLOOR_Y, 0, v->soft);
    else                                                 /* .. in his sleep, which is where the chords come from */
        sit(PICKLES, 104, FLOOR_Y, !up || (music_awake(m, WHO_PICKLES) && w->love >= 2600u), v->soft);
    if (up && len && since < 20u)                        /* one of the boys had that one */
        dot(STEP_X(m->bat), DEG_Y(stitch_deg(m, m->bat)), 6, C_WHITE);
    if (flee) {                                          /* Zed leaves until it is over */
        if (slam < 32u)
            run(ZED, 190 + (int32_t)slam * 2, FLOOR_Y, slam / 5u);
        else if (slam > 164u) {
            fur_flip = 1;
            run(ZED, 190 + (int32_t)(192u - slam) * 2, FLOOR_Y, slam / 6u);
            fur_flip = 0;
        }
    } else if (zed_up) {                                 /* she goes up, and puts it back where it was */
        int32_t t = (int32_t)fixed, x = STEP_X(m->fix), y = DEG_Y(stitch_deg(m, m->fix));
        int32_t foot = FLOOR_Y - (FLOOR_Y - y - 26) * 4 * t / 40 * (40 - t) / 40;
        run(ZED, x - 40 < 0 ? 0 : x - 40, foot, 0);
        if (t < 24)
            dot(x, y, 6, C_WHITE);
    } else {
        sit(ZED, 194, FLOOR_Y, !up || !music_awake(m, WHO_ZED), v->soft);
    }
    if (up) {
        i = m->now / 8u;
        if (music_awake(m, WHO_PANCAKE) && m->stir < 22u) {      /* so calm he would rather sit with you, and purr */
            uint32_t t = plat_ms() % 5200u;
            if (!chase)
                sit(PANCAKE, 52, FLOOR_Y, 0, v->soft);
            if (t < 1800u && !chase)
                cv_text(56, FLOOR_Y - 56 - (int32_t)t / 200, &UI_TEXT, "purr", ink_of(v));
            if (pc_happy && !chase)
                heart(67, FLOOR_Y - 60 - (int32_t)(m->now / 6u % 4u), v->yarn);
            yarn(bx, by, 6, C_WHITE, v->yarn, m->now / 10u);
        } else if (music_awake(m, WHO_PANCAKE)) {
            uint32_t treat = m->now - m->treat_t, jump = since < 24u ? since : treat < 24u ? treat : 24u;
            int32_t hop = (int32_t)(jump * (24u - jump)) / 8;
            if (!chase) {                                /* he never quite gets it */
                run(PANCAKE, bx - 52, FLOOR_Y - hop, i);
                run(PANCAKE, bx - 52 + 7 * MUS_STEPS + 24, FLOOR_Y - hop, i);
            }
            yarn(bx, by, 6, C_WHITE, v->yarn, m->now / 10u);
            if (pc_happy && !chase && bx > 30)
                heart(bx - 30, FLOOR_Y - 46 - hop - (int32_t)(m->now / 6u % 4u), v->yarn);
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
    if (w->stare || w->snug < 3000u)
        close_up(w);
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
    return setting(w, P_SNAP) * fm_expf(-x * x * 2.2f / fm_sqrtf(0.0054f * fm_exp2f(setting(w, P_LENGTH) * 4.8f)));    /* (as sound.c: over before the note is) */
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
    centred(120, AT(60, UI_TEXT), &UI_TEXT, w->notes, ink_of(v));        /* (FX, held: said here for as long as you look) */
}

static void middle_crew(const view_t *w)
{
    static const uint8_t WHO[4] = {PANCAKE, ZED, G, PICKLES};
    uint32_t i;
    int32_t y;
    for (i = 0; i < 4u; i++) {                                           /* each on a pile of yarn as high as they are loud */
        int32_t x = COLUMN(i), top = FLOOR_Y - 8 - (int32_t)w->value[i] * 80 / 100;
        for (y = FLOOR_Y - 4; y > top; y -= 7)
            yarn(x + ((FLOOR_Y - y) / 7 % 2 ? 4 : -4), y, 6, w->lit == i ? C_WHITE : w->v->yarn, w->v->ground, (uint32_t)y / 7u);
        sit(WHO[i], x - 20, (w->value[i] ? y + 8 : FLOOR_Y), !w->value[i] || !w->m->playing || (i != WHO_PICKLES && !music_awake(w->m, i)), w->v->soft);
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

/* the household: each over their own knob. Hearts are how they feel now, which gets into the music a little; the word and the
 * paw prints are how well they know you, which only ever goes up */
static void paw(int32_t x, int32_t y, uint16_t c);
static void heart(int32_t x, int32_t y, uint16_t c);
static const char *const KNOWS[4][5] = {{"loves you", "loves you!", "besotted", "devoted", "soulmate"},
        {"wary", "polite", "fond", "loyal", "yours"}, {"glaring", "curious", "clingy", "big baby", "your baby"},
        {"wiggly", "bouncy", "smitten", "shadow", "always"}};
static void middle_pets(const view_t *w)
{
    static const uint8_t WHO[4] = {PANCAKE, ZED, G, PICKLES};
    const vibe_t *v = w->v;
    char t[32];
    uint32_t i, k, n = 0, hours = w->secs / 3600u, mins = w->secs / 60u % 60u;
    const char *d;
    for (i = 0; i < 4u; i++) {
        int32_t x = COLUMN(i);
        for (k = 0; k < 3u; k++)
            heart(x - 18 + (int32_t)k * 13, 64, k < w->feel[i] ? (w->moods_off ? v->soft : v->yarn) : mix(v->ground, v->soft, 4));
        centred(x, AT(82, UI_TEXT), &UI_TEXT, KNOWS[i][w->level[i]], ink_of(v));
        for (k = 0; k < 5u; k++)
            cv_rect(x - 19 + (int32_t)k * 8, 97, 6, 3, k <= w->level[i] ? v->yarn : mix(v->ground, v->soft, 4));
        sit(WHO[i], x - 20, FLOOR_Y, !w->m->playing || !music_awake(w->m, i), v->soft);
    }
    if (hours) {
        for (d = digits(hours); *d; )
            t[n++] = *d++;
        t[n++] = 'h';
        t[n++] = ' ';
    }
    for (d = digits(mins); *d; )
        t[n++] = *d++;
    for (d = " min together, "; *d; )
        t[n++] = *d++;
    for (d = digits(w->kept > 9999u ? 9999u : w->kept); *d; )
        t[n++] = *d++;
    for (d = " kept"; *d && n < sizeof t - 1u; )
        t[n++] = *d++;
    t[n] = 0;
    centred(120, AT(118, UI_TEXT), &UI_TEXT, t, ink_of(v));
}

static void middle_rules(const view_t *w)        /* each under its knob, in words; and Zed, whose rules they are */
{
    static const char *const WHAT[4][3] = {{"MIDI jack", "or USB", "may play"}, {"hearts may", "nudge", "the music"}, {"after you", "switch on,", "they are"}, {"", "", ""}};
    uint32_t i, k;
    for (i = 0; i < 4u && w->word[i]; i++) {
        for (k = 0; k < 3u; k++)
            centred(COLUMN(i), AT(62 + (int32_t)k * 14, UI_TEXT), &UI_TEXT, WHAT[i][k], ink_of(w->v));
        centred(COLUMN(i), AT(112, UI_LABEL), &UI_LABEL, w->word[i], w->lit == i ? C_WHITE : w->v->yarn);
    }
    sit(ZED, 184, FLOOR_Y, !w->m->playing, w->v->soft);
}

/* PAWS ON: the sixteen white keys as they lie, in fours, with their numbers under them. A key's filling is how far it goes. One that is held is down, white, and under a mark */
#if TRIAL_PERFORM                         /* (app/trial.h, music/perform.h: an experiment's third face, THE BAND. Never an ordinary build's) */
#define LEAN_FACES 3
#define LEAN_BAND , {"ROOM", "", "", "FINISH"}
#else
#define LEAN_FACES 2
#define LEAN_BAND
#endif
#if TRIAL_GROOVE                          /* (music/groove.h: a fourth face, YOUR GROOVE, where every white key is a tap) */
#undef LEAN_FACES
#define LEAN_FACES 4
#define FACE_GROOVE 3u
#define LEAN_GROOVE , {"TAP", "TAP", "TAP", "TAP"}
#else
#define LEAN_GROOVE
#endif
#if TRIAL_PUNCH                           /* (app/trial.h, sound/punch.h: a trial's in time has two more. Never an ordinary build's) */
static const char *const LEAN[LEAN_FACES][4] = {{"WOBBLE", "SHINE", "BLOOM", "PUMP"}, {"PULSE", "SWELL", "CHOP", "SNAG"} LEAN_BAND LEAN_GROOVE};
#else
static const char *const LEAN[LEAN_FACES][4] = {{"WOBBLE", "SHINE", "BLOOM", "PUMP"}, {"PULSE", "SWELL", "BLOOM", "PUMP"} LEAN_BAND LEAN_GROOVE};       /* .. in time with the music */
#endif
static const char *const LEAN_KEY[4] = {"keys 1-4", "5-8", "9-12", "13-16"};
static void middle_paws(const view_t *w)
{
    static const uint8_t WHO[4] = {PANCAKE, ZED, G, PICKLES};
    const vibe_t *v = w->v;
    uint32_t i, k;
    for (i = 0; i < 4u; i++) {
        int32_t x = COLUMN(i) - 25;
        centred(COLUMN(i), AT(60, UI_LABEL), &UI_LABEL, LEAN[w->in_time][i], w->lean[i] ? C_WHITE : v->yarn);
        for (k = 0; k < 4u; k++) {
            int on = w->lean[i] == k + 1u;
            int32_t kx = x + (int32_t)k * 13, y = on ? 84 : 80, fill = 8 * (int32_t)(k + 1u);
            if (on)
                for (int32_t n = 0; n < 4; n++)
                    cv_rect(kx + 5 - n, 80 - n, 1 + 2 * n, 1, C_WHITE);
            cv_rect(kx, y, 11, 40, on ? C_WHITE : mix(v->ground, v->soft, 6));
            cv_rect(kx + 1, y + 40, 9, 1, on ? C_WHITE : mix(v->ground, v->soft, 6));
            cv_rect(kx + 2, y + 38 - fill, 7, fill, on ? v->ground : v->yarn);
        }
        centred(COLUMN(i), AT(131, UI_TEXT), &UI_TEXT, LEAN_KEY[i], w->lean[i] ? C_WHITE : ink_of(v));
        sit(WHO[i], COLUMN(i) - 20, FLOOR_Y, !w->m->playing || (i != 3u && !music_awake(w->m, i)), v->soft);
    }
}

#if TRIAL_GROOVE
/* PAWS ON's fourth face, YOUR GROOVE: the bar as sixteen steps. While it is your turn, the steps you tapped in this bar, where the music is, and the last step
 * marked: leave that one free and the answer begins on the bar line. While one of them answers, the steps it plays, which are yours */
static void middle_groove(const view_t *w)
{
    static const uint8_t WHO[4] = {PANCAKE, ZED, G, PICKLES};
    const vibe_t *v = w->v;
    const groove_t *g = &w->m->groove;
    uint32_t at = w->m->now / MUS_TICKS, here = at % 16u, half = at / 16u % 2u, i, steps;
    int answers = w->m->playing && g->state == GRV_ANSWER;
    if (answers)
        steps = g->on >> (at / 16u * 16u - g->from) % g->len & 0xFFFFu;
    else
        steps = w->m->playing && g->state == GRV_LISTEN ? g->taps >> 16u * half & 0xFFFFu : 0u;
    centred(120, AT(60, UI_LABEL), &UI_LABEL, answers ? w->word[0] : "YOUR GROOVE", answers ? C_WHITE : v->yarn);
    for (i = 0; i < 16u; i++) {
        int32_t x = 13 + (int32_t)i * 13 + (int32_t)(i / 4u) * 2;        /* (in fours, as the beats are) */
        int on = steps >> i & 1u, rest = !answers && i == 15u;
        if (w->m->playing && i == here)
            cv_rect(x + 3, 76, 5, 2, C_WHITE);
        cv_rect(x, 82, 11, 30, on ? (answers ? C_WHITE : v->yarn) : mix(v->ground, v->soft, 6));
        if (rest && !on) {               /* the one to leave free: hollow */
            cv_rect(x + 1, 83, 9, 28, v->ground);
        }
    }
    centred(120, AT(131, UI_TEXT), &UI_TEXT, answers ? "these are your steps" : "any white key. Leave the last step free", ink_of(v));
    for (i = 0; i < 4u; i++)
        sit(WHO[i], COLUMN(i) - 20, FLOOR_Y, !w->m->playing || (i != 3u && !music_awake(w->m, i)), v->soft);
}
#endif

static void middle_band(const view_t *w)
{
    const vibe_t *v = w->v;
    uint32_t beat = w->m->now / (4u * MUS_TICKS) % 4u, in = w->m->now % (4u * MUS_TICKS), i;
    centred(76, 62, &FONT_L, digits(w->bpm), w->lit == 0u ? C_WHITE : v->yarn);
    centred(76, AT(100, UI_TEXT), &UI_TEXT, "beats a minute", ink_of(v));
    centred(180, 62, &FONT_L, w->key, w->lit == 1u ? C_WHITE : v->yarn);
    centred(180, AT(100, UI_TEXT), &UI_TEXT, w->mood, w->lit == 2u ? C_WHITE : ink_of(v));
    for (i = 0; i < 4u; i++) {                                           /* the count: a ball on each beat */
        int32_t late = (int32_t)w->value[3] / 12;
        int now = w->m->playing && i == beat;
        yarn(48 + (int32_t)i * 48, 134 - (now ? (int32_t)(in * (96u - in)) / 200 : 0), 6, now ? C_WHITE : mix(v->ground, v->yarn, 9), v->ground, i);
        dot(72 + (int32_t)i * 48 + late, 136, 2, v->soft);               /* and where SWING puts what is between */
    }
    centred(120, AT(155, UI_TEXT), &UI_TEXT, w->led ? "following the clock that comes in" : "tap a white key in time: the tempo", ink_of(v));
    centred(120, AT(172, UI_TEXT), &UI_TEXT, "hold one: back to the vibe's own", ink_of(v));
}

/* ------------------------------------------------------------- the rest --- */
static void knobs(const view_t *w)
{
    uint16_t thread = mix(w->v->ground, w->v->soft, 8);
    uint32_t i;
    if (w->zooming) {                                    /* ALGORITHM: one long thread, with both its ends named */
        int32_t at = 14 + (int32_t)w->m->zoom * 212 / 100;
        cv_text(INSET, AT(LABEL_Y, UI_LABEL), &UI_LABEL, "CALM", ink_of(w->v));
        centred(120, AT(LABEL_Y, UI_LABEL), &UI_LABEL, "ZOOMIES", C_WHITE);
        cv_text(240 - INSET - text_w(&UI_LABEL, "CHAOS"), AT(LABEL_Y, UI_LABEL), &UI_LABEL, "CHAOS", ink_of(w->v));
        cv_rect(14, TRACK_Y, 212, 1, thread);
        cv_rect(14, TRACK_Y - 1, at - 14, 3, C_WHITE);
        yarn(at, TRACK_Y, 6, C_WHITE, w->v->yarn, (uint32_t)at / 5u);
        return;
    }
    for (i = 0; i < 4u && w->knob[i][0]; i++) {
        int32_t x = COLUMN(i), at = x - 22 + (int32_t)w->value[i] * 44 / 100;
        int lit = w->lit == i;
        int on = lit || (w->only >> i & 1);              /* (a pet's key is held, and this one isn't theirs: fainter) */
        centred(x, AT(LABEL_Y, UI_LABEL), &UI_LABEL, w->knob[i], lit ? C_WHITE : on ? ink_of(w->v) : mix(w->v->ground, w->v->soft, 11));
        cv_rect(x - 22, TRACK_Y, 45, 1, thread);
        if (w->page == PAGE_ROOM || w->page == PAGE_BOXES || w->page == PAGE_PAWS)
            cv_rect(x, TRACK_Y - 3, 1, 7, thread);       /* the middle, where these four add nothing */
        cv_rect(x - 22, TRACK_Y - 1, at - x + 22, 3, lit ? C_WHITE : on ? w->v->yarn : thread);
        dot(at, TRACK_Y, 4, lit ? C_WHITE : on ? w->v->yarn : thread);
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

/* one size of title: every name there is fits it, beside its value (app_expect's toowide, tests) */
static void foot(const view_t *w)
{
    const vibe_t *v = w->v;
    uint32_t i;
    if (w->hold)                         /* the ledge fills up as a hold is counted: let go before it is full, and it doesn't happen */
        cv_rect(0, FLOOR_Y, 240 * (int32_t)w->hold / 100, FLOOR_H + 1, C_WHITE);
    cv_text(INSET, AT(NAME_Y, UI_TITLE), &UI_TITLE, w->big, w->lit < 4u ? C_WHITE : v->yarn);
    cv_text(INSET, AT(SMALL_Y, UI_TEXT), &UI_TEXT, w->small, ink_of(v));
    if (w->right)
        cv_text(240 - INSET - text_w(&UI_TITLE, w->right), AT(NAME_Y, UI_TITLE), &UI_TITLE, w->right, C_WHITE);
    else if (w->page == PAGE_ROOM && text_w(&UI_TEXT, w->small) <= PAWS_X - INSET - 2 * NEAR)
        for (i = 0; i < 5u; i++)                         /* ZOOMIES */
            paw(PAWS_X + (int32_t)i * 13, SMALL_Y, w->m->zoom >= 10u + i * 20u ? v->yarn : mix(v->ground, v->soft, 6));
    else if (w->next && w->lit > 3u)     /* there is more behind the same button */
        cv_text(240 - INSET - text_w(&UI_TEXT, w->next), AT(NAME_Y + 2, UI_TEXT), &UI_TEXT, w->next, ink_of(v));
    else if (w->page != PAGE_ROOM && w->page < NPAGES && text_w(&UI_TITLE, w->big) <= PAGES_X - INSET - 2 * NEAR)
        for (i = 0; i < NPAGES; i++)                     /* which page: beside its name, where no words reach */
            dot(PAGES_X + 3 + (int32_t)i * 7, NAME_Y + UI_TITLE_CAP / 2, i == w->page ? 3 : 1, i == w->page ? v->yarn : v->soft);
}

/* under the knobs, only when there is something to know. Each has its own place, so all three can be true at once */
static void chip(int32_t x, int32_t y, int32_t wide, uint16_t paper)
{
    cv_rect(x, y + 1, wide, STATUS_H - 2, paper);
    cv_rect(x + 1, y, wide - 2, STATUS_H, paper);
}

static void says_yours(char *t, uint32_t n)      /* "yours 3" */
{
    const char *a = "yours ", *d = digits(n);
    while (*a)
        *t++ = *a++;
    while (*d)
        *t++ = *d++;
    *t = 0;
}

static void status(const view_t *w)
{
    const vibe_t *v = w->v;
    int help = w->page == PAGE_HELP;                     /* (there, beside whoever is talking: the bubble has the top) */
    int32_t wide, y = STATUS_Y, high = HELP_CHIPS_Y, low = HELP_CHIPS_Y + STATUS_H + 2;
    if (w->unsaved) {
        wide = text_w(&UI_TEXT, SAYS_UNSAVED) + 2 * NEAR;
        chip(help ? 240 - INSET - wide : INSET, help ? high : y, wide, RGB(184, 32, 44));
        cv_text((help ? 240 - INSET - wide : INSET) + NEAR, AT((help ? high : y) + 3, UI_TEXT), &UI_TEXT, SAYS_UNSAVED, C_WHITE);
    }
    if (!w->unsaved && (w->page == PAGE_ROOM || w->page == PAGE_MISCHIEF) && w->m->playing && (w->yours || w->woven)) {   /* what the rings are, beside one */
        char t[12];
        int32_t x = INSET + 8;
        int both = w->yours && w->woven;     /* some stay and some fade: each its own ring and number, and no room for the word */
        if (both)
            says_yours(t, 0);
        else
            says_yours(t, w->yours ? w->yours : w->woven);
        wide = both ? 2 * NEAR + 22 + text_w(&UI_TEXT, digits(w->woven)) + 6 + text_w(&UI_TEXT, digits(w->yours)) : text_w(&UI_TEXT, t) + 2 * NEAR + 11;
        chip(INSET, y, wide, mix(v->ground, v->soft, 4));
        hoop(x, y + STATUS_H / 2, 4, C_WHITE, mix(v->ground, v->soft, 4));
        if (w->woven)
            dot(x, y + STATUS_H / 2, 1, v->yarn);
        if (both) {
            cv_text(INSET + NEAR + 11, AT(y + 3, UI_TEXT), &UI_TEXT, digits(w->woven), C_WHITE);
            x += 17 + text_w(&UI_TEXT, digits(w->woven));
            hoop(x, y + STATUS_H / 2, 4, C_WHITE, mix(v->ground, v->soft, 4));
            cv_text(x + 7, AT(y + 3, UI_TEXT), &UI_TEXT, digits(w->yours), C_WHITE);
        } else {
            cv_text(INSET + NEAR + 11, AT(y + 3, UI_TEXT), &UI_TEXT, t, C_WHITE);
        }
    }
    if (w->led && w->page != PAGE_BAND) {
        wide = text_w(&UI_TEXT, SAYS_LED) + 2 * NEAR;
        chip(help ? INSET : LED_X, help ? low : y, wide, mix(v->ground, v->soft, 5));
        cv_text((help ? INSET : LED_X) + NEAR, AT((help ? low : y) + 3, UI_TEXT), &UI_TEXT, SAYS_LED, ink_of(v));
    }
    if (w->caught) {
        wide = text_w(&UI_TEXT, SAYS_CAUGHT) + 2 * NEAR + 14;
        y = help ? low : y;
        chip(240 - INSET - wide, y, wide, mix(v->ground, v->yarn, 4));
        heart(240 - INSET - wide + NEAR, y + 4, v->yarn);
        cv_text(240 - INSET - wide + NEAR + 14, AT(y + 3, UI_TEXT), &UI_TEXT, SAYS_CAUGHT, C_WHITE);
    }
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
    int scene = w->page <= PAGE_SPACE || w->page == PAGE_MISCHIEF;
    int32_t oy, shake = scene && w->m->playing && slam < 28u && !(slam / 4u & 1u) ? -4 : 0;  /* he is not a small dog: the room jumps, off its floor. The words stay put */
    watching = -1;
    zed_wide = w->huff < 900u || w->m->charge == CHARGE_BUILD;
    zed_back = w->huff >= 900u && w->huff < 6000u && w->page != PAGE_HELP;
    zed_calm = w->m->caught;
    g_soft = w->love < 2600u || !music_awake(w->m, WHO_PICKLES);      /* (no dog: bliss) */
    pc_happy = w->huff < 2200u || w->love < 2600u || (w->m->playing && w->m->now - w->m->treat_t < 72u);
    pc_best = w->love < 6000u || (w->m->playing && slam < 384u);
    groove = w->m->playing && w->m->now % (4u * MUS_TICKS) < 30u ? 2 : 0;
    if (w->m->playing && v == &VIBES[VIBE_SOFA])                /* (there, it is G they feel, not the clock) */
        groove = heard(w->m).g < 30u ? 3 : 0;
    for (oy = 0; oy < 240; oy += STRIP_H) {
        cv_begin(240, STRIP_H, v->ground);
        cv_oy = shake - oy;                                     /* (the scene, in screen rows) */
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
            plot(w, curve_snap, 142, 80, mix(v->ground, v->soft, 9));
            plot(w, curve_level, 142, 80, v->yarn);
            break;
        case PAGE_WIGGLE: plot(w, curve_wiggle, PIC_Y, 40, v->yarn); break;
        case PAGE_SPACE: middle_space(w); break;
        case PAGE_CREW: middle_crew(w); break;
        case PAGE_BOXES: middle_boxes(w); break;
        case PAGE_PETS: middle_pets(w); break;
        case PAGE_RULES: middle_rules(w); break;
#if TRIAL_GROOVE
        case PAGE_PAWS: if (w->in_time == FACE_GROOVE) middle_groove(w); else middle_paws(w); break;
#else
        case PAGE_PAWS: middle_paws(w); break;
#endif
        case PAGE_HELP: help_draw(w->help, w); break;
        default: middle_band(w); break;
        }
        if (w->page >= PAGE_TONE && w->page <= PAGE_SPACE) {
            sit(HOST[w->page], 100, FLOOR_Y, !w->m->playing, v->soft);
            if (w->here < 700u)                          /* he never leaves your side */
                run(PICKLES, 154 - (int32_t)(700u - w->here) / 3, FLOOR_Y, w->here / 70u);
            else
                sit(PICKLES, 166, FLOOR_Y, !w->m->playing || (w->here > 3200u && music_awake(w->m, WHO_PICKLES)), v->soft);
        }
        if (w->page != PAGE_HELP)                        /* (nothing drifts over what you are reading) */
            hearts(w);
        cv_oy = -oy;
        cv_rect(0, FLOOR_Y, 240, 240 - FLOOR_Y, v->ground);
        cv_rect(0, FLOOR_Y, 240, FLOOR_H, mix(v->ground, v->soft, 6));
        if (w->page != PAGE_HELP) {
            if (shake)
                cv_rect(0, 0, 240, KNOBS_H, v->ground);
            knobs(w);
        }
        status(w);
        foot(w);
        cv_oy = 0;
        cv_blit(0, (uint32_t)oy);
    }
}

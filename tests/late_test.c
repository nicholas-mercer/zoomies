/* SPDX-License-Identifier: GPL-3.0-only */
/* The measuring build's account of late blocks (app/load.h, came()), against a model of what the FM-1 does with its sound: base/device/main_fm1.c fm1_alnk0_irq and
 * render_block, device/storage.c st_save, bsp/chip/fm1_flash.h. The model's clock is made up, so it is the same every time. It knows the truth, and what the build
 * counts is held against it. It is a model: it shows what these rules lead to, not what an FM-1 did.
 *   late_test          the checks
 *   late_test odds     how often one save makes a late block, by load: docs/performance/README.md
 *   late_test trial    a rub-out whole and in bites (FM1B_ERASE_SLICED), counted and heard: docs/performance/TRIAL.md */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "save/creation.h"
/* what load.h asks of app.c about the boxes, which has nothing to do with being late */
enum { NBOXES_ARE = 5 };
static uint32_t boxes_are(void) { return 0; }
static uint32_t boxes_odd(void) { return 0; }
#include "load.h"
#if !ZOOMIES_MEASURE
#error "built against the measuring copy of app/: tests/measuring_test.py"
#endif
#define US PLAT_TICKS_PER_US
#define BLOCK 139320u                    /* 5805 us */

uint32_t snd_ticks[NMEAS];
static uint64_t T, next;                 /* now; when the DMA next asks for a block */
static uint32_t cost, slow, xruns, vibe, missed, renders;
void snd_voices(uint32_t n) { (void)n; }
uint32_t plat_cpu_pct(void) { return 50; }
uint32_t plat_xruns(void) { return xruns; }
uint32_t plat_ticks24(void) { return (uint32_t)T; }
int32_t plat_stack_left(int k) { (void)k; return -1; }

/* What the speaker gets, of a sound that would be 1 all the time: the fade before a save (app.c, dip), and the two halves the DMA plays in turn, whatever is in them */
#define FADE_BY (1.0f / 384.0f)          /* (app.c DIP_FRAMES) */
static struct { float from, by; } dma[2];
static struct { uint64_t to; float level, last, jump; uint32_t down, low; } ear;     /* jump: the most from one frame to the next; low: frames under a half */
static void hear(void)                   /* the halves begun by now, with what was in them */
{
    for (; ear.to <= T / BLOCK; ear.to++) {
        uint32_t i, h = (uint32_t)(ear.to & 1u);
        for (i = 1; i <= 256u; i++) {
            float v = dma[h].from + dma[h].by * (float)i, by;
            v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
            by = v > ear.last ? v - ear.last : ear.last - v;
            if (by > ear.jump)
                ear.jump = by;
            ear.last = v;
            ear.low += v < 0.5f;
        }
    }
}
static void service(void)                /* the audio interrupt: one block, for the half that is free now */
{
    uint64_t half = T / BLOCK, was = next / BLOCK;
    missed += (uint32_t)(half - was);    /* those that were due and got one answer between them */
    load_look(vibe);
    came();
    hear();
    T += slow ? slow : cost;
    hear();
    dma[(half + 1u) & 1u].from = ear.level;
    dma[(half + 1u) & 1u].by = ear.down ? -FADE_BY : FADE_BY;
    ear.level += 256.0f * (ear.down ? -FADE_BY : FADE_BY);
    ear.level = ear.level < 0.0f ? 0.0f : ear.level > 1.0f ? 1.0f : ear.level;
    slow = 0;
    renders++;
    if (T / BLOCK != half) {             /* the DMA moved on while we rendered, and what it asked for meanwhile is acknowledged with it */
        xruns++;
        missed += (uint32_t)(T / BLOCK - half);
    }
    next = (T / BLOCK + 1u) * BLOCK;
}
static void runs(uint64_t us)            /* the main loop, for that long of its own time */
{
    uint64_t d = us * US;
    while (T + d >= next) {
        d -= next - T;
        T = next;
        service();
    }
    T += d;
}
static void waits(uint64_t us)           /* .. and by the clock */
{
    uint64_t to = T + us * US;
    while (next <= to) {
        T = next;
        service();
    }
    if (T < to)
        T = to;
}
static void off(uint64_t us)             /* the interrupts held off */
{
    T += us * US;
    if (T >= next)
        service();
}
static int bites;                        /* the rub-out let go every millisecond (base/bsp/chip/fm1_flash_slice.h, fm1_flash.h FLS_GAP) */
static void saves(uint32_t erase, uint32_t pages, uint32_t page)         /* st_save: a sector erased in one window, then a window a page */
{
    uint32_t from = save_begins();
    if (bites) {
        for (; erase > 1000u; erase -= 1000u) {
            off(1040);                   /* (told to go on, a millisecond, told to pause, and paused) */
            runs(20);
        }
        off(erase + 10u);
        runs(200);                       /* looked at: is it blank? */
    } else {
        hear();
        memset(dma, 0, sizeof dma);      /* audio_silence */
        off(erase);
    }
    while (pages--) {
        runs(60);
        off(page);
    }
    save_ends(from);
}
static void starts(uint32_t load_pct)
{
    memset(&when, 0, sizeof when);
    memset((void *)&saving, 0, sizeof saving);
    memset(&load, 0, sizeof load);
    load.notes = NOTES_MOST, load.back = LOAD_BACK, load.vibe = NVIBES;
    T = 7u * BLOCK, next = 8u * BLOCK;
    memset(&ear, 0, sizeof ear);
    ear.to = 8, ear.level = ear.last = 1.0f;
    dma[0].from = dma[1].from = 1.0f, dma[0].by = dma[1].by = 0.0f;
    cost = BLOCK / 100u * load_pct, xruns = missed = renders = vibe = 0;
}
static uint32_t sum(const uint32_t *a) { return a[0] + a[1] + a[2] + a[3]; }
static int fails;
static void check(const char *what, int ok)
{
    if (!ok) {
        printf("FAIL %s: late %u %u %u %u of %u, left out %u %u %u %u of %u\n", what, when.late[0], when.late[1], when.late[2], when.late[3], xruns, when.left[0], when.left[1], when.left[2], when.left[3], missed);
        fails++;
    }
}
static uint32_t rnd(uint32_t n)
{
    static uint32_t s = 7;
    s ^= s << 13, s ^= s >> 17, s ^= s << 5;
    return (s >> 3) % n;
}

static void odds(void)
{
    static const uint32_t LOAD[] = {42, 50, 60, 70, 79, 88}, ERASE[] = {8000, 12000, 17000, 0};
    uint32_t i, j, k;
    printf("load  %% of saves with a late block, and blocks left out by one save: erase 8 ms | 12 ms | 17 ms | any from 8 to 17\n");
    for (i = 0; i < 6u; i++) {
        printf("%3u%% ", LOAD[i]);
        for (j = 0; j < 4u; j++) {
            uint32_t with = 0, left = 0;
            for (k = 0; k < 4000u; k++) {
                starts(LOAD[i]);
                runs(20u * 5805u + rnd(5805));
                saves(ERASE[j] ? ERASE[j] : 8000u + rnd(9000), 2, 700);         /* your place: a page and its header */
                runs(60000);
                with += xruns != 0;
                left += missed;
            }
            printf(" %3u%% %.2f %s", with / 40u, left / 4000.0, j < 3u ? "|" : "\n");
        }
    }
}

/* a save as app.c makes one: the fade asked for, 28 ms and up to a frame of the screen, the write, the sound let back in. n of them, each at a moment of its own */
typedef struct { uint32_t late, left, gap; float low, jump; } heard_t;
static heard_t written(uint32_t n, uint32_t load_pct, int in_bites, int faded, uint32_t pages, uint32_t page)
{
    heard_t h = {0, 0, 0, 0, 0};
    uint32_t k, low = 0;
    bites = in_bites;
    for (k = 0; k < n; k++) {
        starts(load_pct);
        runs(1200000u + rnd(5805));
        ear.down = (uint32_t)faded;
        waits(28000u + rnd(16700));
        saves(8000u + rnd(9000), pages, page);
        ear.down = 0;
        runs(60000);
        hear();
        h.late += xruns != 0;
        h.left += missed;
        h.gap = when.gap / US > h.gap ? when.gap / US : h.gap;
        h.jump = ear.jump > h.jump ? ear.jump : h.jump;
        low += ear.low;
    }
    h.low = (float)low / (float)n / 44.1f;
    bites = 0;
    return h;
}
static void trial(void)
{
    static const uint32_t LOAD[] = {42, 60, 70, 79, 88}, PAGE[] = {700, 2000};
    static const char *const HOW[3] = {"whole, faded (A)", "in bites, faded (B)", "in bites, no fade"};
    uint32_t i, j, k, w;
    for (k = 0; k < 2u; k++)
        for (j = 0; j < 2u; j++) {
            printf("%s, a page %u us\n  load  how                   saves with a late block, blocks left out by one, longest from block to block, under half as loud for\n", k ? "a box (16 pages)" : "your place (2 pages)", PAGE[j]);
            for (i = 0; i < 5u; i++)
                for (w = 0; w < 3u; w++) {
                    heard_t h = written(1000, LOAD[i], w > 0u, w < 2u, k ? 16u : 2u, PAGE[j]);
                    printf("  %3u%%  %-20s %4.0f%% %6.2f %7.1f ms %6.0f ms\n", LOAD[i], HOW[w], h.late / 10.0, h.left / 1000.0, h.gap / 1000.0, (double)h.low);
                }
        }
}

int main(int argc, char **argv)
{
    uint32_t i, e;
    if (argc > 1 && !strcmp(argv[1], "odds")) {
        odds();
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "trial")) {
        trial();
        return 0;
    }
    starts(60);
    runs(20000000);
    check("nothing happens, and nothing is counted", !xruns && !missed && !sum(when.late) && !sum(when.left) && when.gap / US == 5805u);

    starts(60);                          /* each cause by itself, a hundred times, and all of it in its own place */
    runs(3000000);
    for (i = 0; i < 100u; i++) {
        runs(300000u + rnd(5805));
        saves(8000u + rnd(9000), 2, 700);
    }
    runs(300000);
    e = sum(when.late);
    check("a hundred saves", e > 10u && e <= 100u && e == xruns && when.late[WHEN_SAVE] == e && when.left[WHEN_SAVE] == missed && sum(when.left) == missed && saving.n == 100u && saving.most >= 16000u);
    check("one save is at most one late block, and leaves out more", missed > e && missed >= 100u);

    starts(60);
    runs(3000000);
    for (i = 0; i < 50u; i++) {
        vibe = 1u + i % (NVIBES - 1u);
        runs(100000);
        slow = BLOCK * 3u / 2u;          /* one block that takes half as long again */
        runs(1500000);
    }
    check("a slow block just after a new place", xruns == 50u && when.late[WHEN_PLACE] == 50u && when.left[WHEN_PLACE] == missed && sum(when.late) == 50u);
    check("which the count for each place leaves out", !load.lates[0] && !load.lates[1]);

    starts(60);
    slow = BLOCK * 3u / 2u;
    runs(3000000);
    check("a slow first block", xruns >= 1u && when.late[WHEN_START] == xruns && sum(when.late) == xruns && !load.lates[0]);
    e = xruns;
    slow = BLOCK * 3u / 2u;
    runs(100000);
    check("a slow one at no particular time", when.late[WHEN_ELSE] == xruns - e && xruns > e && load.lates[0] == xruns - e);

    {                                    /* the trial: the same save, rubbed out whole and in bites */
        heard_t a = written(400, 60, 0, 1, 2, 700), b = written(400, 60, 1, 1, 2, 700), c = written(400, 60, 1, 0, 2, 700);
        check("whole: blocks are left out", a.left >= 400u && a.late > 100u);
        check("in bites, with room to spare: none late, none left out", !b.late && !b.left && b.gap < 7500u);
        check("the fade hides the write either way: no jump in the sound", a.jump < 0.01f && b.jump < 0.01f);
        check("and in bites the sound is away for longer, not shorter", b.low > a.low + 5.0f);
        check("without the fade, in bites, it is never away", c.low == 0.0f);
        starts(60);
        runs(3000000);
        bites = 1;
        saves(17000, 2, 700);
        runs(100000);
        bites = 0;
        check("a save in bites is one save, and longer", saving.n == 1u && saving.most > 30000u && !sum(when.late) && !sum(when.left));
    }

    starts(60);                          /* off for less than there is to spare: late to begin with, done in time. Not late, and nothing lost */
    runs(3000000);
    for (i = 0; i < 200u; i++) {
        runs(50000u + rnd(5805));
        off(1500);
    }
    runs(50000);
    check("a short hold with room to spare", !xruns && !missed && !sum(when.late) && !sum(when.left) && when.gap / US > 5805u);
    T = 0xFFFFFF00u - 0xFFFFFF00u % BLOCK, next = T + BLOCK;     /* the clock goes round every three minutes */
    when.at = (uint32_t)T;
    runs(1000000);
    check("the clock going round", !sum(when.left));
    printf("late blocks: %s\n", fails ? "FAILED" : "each is put down to the right time, and so is what was left out");
    return fails != 0;
}

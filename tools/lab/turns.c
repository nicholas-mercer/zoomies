/* SPDX-License-Identifier: GPL-3.0-only */
/* Does a moment cost more than the music around it? Blocks timed on this computer, with this computer's clock: tools/lab/turns.sh.
 * Starting, going to another place in the middle of the music, a creation opened, and a block in which the second core gives up, so that its four voices are done
 * a second time by the first. Everything through play.h, as the FM-1 has it. Each run is played a few times over, the same to the sample, and each block is the quickest of them,
 * so what else the computer does stays out. The load the guard is told is held at 30. What an FM-1 takes, this can't say: its cache and its flash are not this computer's. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../listen/tune.h"
#include "play.h"
#define LONG 2800u                       /* blocks: 16 s of each place by itself, the quickest of 5 */
#define SHORT 600u                       /* 3.5 s of the first place, and of the second, the quickest of 3 */
#ifdef CLOCK_MONOTONIC_RAW               /* (a Mac's ordinary one counts in whole us) */
#define THE_CLOCK CLOCK_MONOTONIC_RAW
#else
#define THE_CLOCK CLOCK_MONOTONIC
#endif
#define NEAR 9u                          /* 50 ms after */
static uint32_t gives_up;                /* the second core: 1, it says so after its job */
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { (void)p, (void)to; }
int plat_cpu2_on(void) { return 1; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { fn(arg); return 1; }
int plat_cpu2_wait(void) { return gives_up ? -1 : 0; }
static uint64_t ns(void)
{
    struct timespec t;
    clock_gettime(THE_CLOCK, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}
static uint32_t best[LONG];
static int up(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
static uint32_t at(const uint32_t *from, uint32_t n, uint32_t pct)
{
    static uint32_t s[LONG];
    memcpy(s, from, n * sizeof *s);
    qsort(s, n, sizeof *s, up);
    return s[(n - 1u) * pct / 100u];
}
static uint32_t most(const uint32_t *from, uint32_t n) { return at(from, n, 100); }
static uint32_t reading(const uint32_t *from, uint32_t n)        /* the highest the FM-1's average would have got (base/device/main_fm1.c cpu_q12: a sixteenth of each block) */
{
    double now = 0, high = 0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        now += (from[i] - now) / 16;
        if (now > high)
            high = now;
    }
    return (uint32_t)high;
}
static void sounds(const creation_t *c)  /* app.c apply() */
{
    uint32_t i;
    play_become(c, 0);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)c->p[i] / 100.0f);
}

static void play_it(uint32_t from, uint32_t to, uint32_t turn, uint32_t n, uint32_t runs, uint32_t drop)     /* to the other at block turn, of n. drop: the block in which the second core gives up, 0 none */
{
    static int32_t lr[512];
    creation_t a, b;
    uint32_t run, i;
    memset(best, 255, sizeof best);
    tune_creation(&a, 40u + from, from);
    tune_creation(&b, 40u + from, to);
    for (run = 0; run < runs; run++) {
        play_init(a.ph.seed, from);
        mus.playing = 1;
        sounds(&a);
        play_cmds();
        music_top(&mus);
        for (i = 0; i < n; i++) {
            uint64_t t;
            if (i == turn && to != from)
                sounds(&b);
            gives_up = drop && i == drop;
            t = ns();
            play_render(lr, 256, 1.0f);
            t = ns() - t;
            if (t < best[i])
                best[i] = (uint32_t)t;
        }
    }
}

int main(void)
{
    uint32_t v, w, over = 0, pairs = 0;
    double worst = 0;
    printf("us a block of 256, 16 s of each place. median, 99%%, the dearest | the highest its average got, and how much dearer the dearest was | the first block, the dearest of the first 50 ms | "
           "a block the second core drops, and that block without\n");
    for (v = 0; v < NVIBES; v++) {
        uint32_t whole, top, r;
        play_it(v, v, 0, LONG, 5, 0);
        whole = best[LONG / 2u], top = most(best, LONG), r = reading(best, LONG);
        printf("%-20s %6.1f %6.1f %6.1f | %6.1f %5.2f | %6.1f %6.1f |", VIBES[v].name, at(best, LONG, 50) / 1e3, at(best, LONG, 99) / 1e3, top / 1e3, r / 1e3, (double)top / r, best[0] / 1e3, most(best, NEAR) / 1e3);
        play_it(v, v, 0, LONG / 2u + 1u, 5, LONG / 2u);
        printf(" %6.1f %6.1f\n", best[LONG / 2u] / 1e3, whole / 1e3);
    }
    printf("to another place: the dearest of the first 50 ms, against the dearest of the music on either side\n");
    for (v = 0; v < NVIBES; v++)
        for (w = 0; w < NVIBES; w++) {
            uint32_t turn, usual, x;
            if (v == w)
                continue;
            play_it(v, w, SHORT, 2u * SHORT, 3, 0);
            turn = most(best + SHORT, NEAR), usual = most(best + 100, SHORT - 100u), x = most(best + SHORT + NEAR, SHORT - NEAR);
            usual = x > usual ? x : usual;
            pairs++;
            over += turn > usual;
            if (turn > usual)
                printf("  %s to %s: %.1f, else at most %.1f\n", VIBES[v].name, VIBES[w].name, turn / 1e3, usual / 1e3);
            if ((double)turn / usual > worst)
                worst = (double)turn / usual;
        }
    printf("%u of %u changes cost more than the dearest block on either side; the worst is %.2f times that\n", over, pairs, worst);
    return 0;
}

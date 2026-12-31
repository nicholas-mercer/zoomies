/* SPDX-License-Identifier: GPL-3.0-only */
/* PAWS ON: what a hand leans on for a moment (sound.h snd_lean). In every vibe, each of the four and all of them at once, all the way, with BRIGHT turned meanwhile, beside the same
 * minute without: the same music; never a jump; never too loud; you can hear it; and once it is let go, the very numbers the knobs alone would have given. That is levels and numbers:
 * whether it is nice is for ears.  lean_test [VIBE]: one of them.  lean_test wav VIBE WHAT(0..3, 4 all) FILE: to hear, 4 s without, 6 held, 8 after.
 * lean_test cost: what it takes on this computer, with and without. That says which is more and by how much, not what an FM-1 has left */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../app/sound/sound.c"          /* (the inside of it: what the knobs come to) */
#include "../app/play.h"

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 0; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t pkt, uint32_t to) { (void)pkt; (void)to; }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }

#define BLOCK 32u                        /* one pass of controls() */
#define SEC (44100u / BLOCK)
#define DOWN (8u * SEC)
#define LET (14u * SEC)
#define ALL (24u * SEC)
static const char *const WHAT[NLEANS + 1u] = {"WOBBLE", "SHINE", "BLOOM", "PUMP", "all four"};
typedef struct { float eff[NPARAM], cut, want[NPARAM]; double peak, held, high, after, jump; music_t mus; } ran_t;
static float *kept;                      /* the one without, to hold the others against */
static double apart;                     /* how much of what is heard while it is held is new, dB */

static void run(uint32_t vibe, uint32_t what, int hard, ran_t *r, float *to, FILE *f)
{
    static int32_t lr[2u * BLOCK];
    creation_t c;
    uint32_t b, i;
    double e = 0, d = 0, x = 0, a = 0, last = 0;
    float was[NPARAM], cut = 0;
    memset(r, 0, sizeof *r);
    play_init(7, vibe);
    memset(&c, 0, sizeof c);
    creation_fresh(&c, vibe);
    c.vibe = (uint8_t)vibe;
    c.zoom = profile(vibe)->zoom, c.bpm10 = profile(vibe)->bpm10, c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
    memcpy(c.p, profile(vibe)->p, NPARAM);
    c.ph.seed = 7;
    c.ph.song = 1;
    play_become(&c, 0);
    play_cmds();
    mus.zoom = profile(vibe)->zoom;
    for (i = 0; i < NPARAM; i++)
        snd_set(i, hard && i < P_PANCAKE && i != P_GAP && i != P_WHERE ? 1.0f : (float)profile(vibe)->p[i] / 100.0f);
    for (b = 0; b < ALL; b++) {
        if (b == DOWN || b == LET)
            for (i = 0; i < NLEANS; i++)
                if (what == i || what == NLEANS)
                    snd_lean(i, b == DOWN ? 1.0f : 0.0f);
        if (b == 11u * SEC && !f)        /* a knob, while it is held: that is what it comes back to */
            snd_set(P_BRIGHT, hard ? 0.9f : 0.62f), snd_set(P_ECHO, hard ? 0.9f : 0.41f);
        play_render(lr, BLOCK, 1.0f);
        for (i = 0; i < NPARAM; i++) {
            if (b > 4u * SEC && fabs(eff[i] - was[i]) > r->jump)
                r->jump = fabs(eff[i] - was[i]);
            was[i] = eff[i];
        }
        if (b > 4u * SEC && what != 0 && what != NLEANS && fabs(cutoff_oct - cut) / 5.0 > r->jump)       /* (WOBBLE is meant to move) */
            r->jump = fabs(cutoff_oct - cut) / 5.0;
        cut = cutoff_oct;
        for (i = 0; i < 2u * BLOCK; i++) {
            double s = lr[i] / 8388608.0;
            if (f && b >= 4u * SEC && b < 22u * SEC) {
                int16_t w = (int16_t)(s * 32767);
                fwrite(&w, 2, 1, f);
            }
            if (!(fabs(s) <= r->peak))
                r->peak = fabs(s) <= 1.0 ? fabs(s) : 99;
            if (to)
                to[(size_t)b * 2u * BLOCK + i] = (float)s;
            if (i & 1u)
                continue;
            if (b >= DOWN + SEC && b < LET) {
                double k = kept ? s - (double)kept[(size_t)b * 2u * BLOCK + i] : 0;
                e += s * s, d += (s - last) * (s - last), x += k * k;
            } else if (b >= LET + 5u * SEC)
                a += s * s;
            last = s;
        }
    }
    r->held = 10 * log10(e / (5.0 * 44100) + 1e-12);
    r->after = 10 * log10(a / (5.0 * 44100) + 1e-12);
    r->high = 10 * log10((d + 1e-12) / (e + 1e-12));
    apart = 10 * log10((x + 1e-12) / (e + 1e-12));
    memcpy(r->eff, eff, sizeof eff);
    memcpy(r->want, (const void *)want, sizeof r->want);
    r->cut = cutoff_oct;
    r->mus = mus;
}

#define CB 1500u                         /* blocks of 256, about nine seconds */
static int upward(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static void cost(uint32_t vibe, uint32_t what, double *mid, double *most)
{
    static double t[CB];
    static int32_t lr[512];
    uint32_t b, i, r;
    for (b = 0; b < CB; b++)
        t[b] = 1e9;
    for (r = 0; r < 7u; r++) {           /* the same minute, seven times: the quickest of each block, so that what else the computer does stays out */
        creation_t c;
        play_init(7, vibe);
        memset(&c, 0, sizeof c);
        creation_fresh(&c, vibe);
        c.vibe = (uint8_t)vibe, c.ph.seed = 7;
        c.zoom = 95, c.bpm10 = profile(vibe)->bpm10, c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
        memcpy(c.p, profile(vibe)->p, NPARAM);
        play_become(&c, 0);
        play_cmds();
        mus.zoom = 95;
        for (i = 0; i < NPARAM; i++)
            snd_set(i, (float)profile(vibe)->p[i] / 100.0f);
        for (i = 0; i < NLEANS; i++)
            snd_lean(i, what == i || what == NLEANS ? 1.0f : 0.0f);
        for (b = 0; b < CB; b++) {
            struct timespec x, y;
            double d;
            clock_gettime(CLOCK_MONOTONIC, &x);
            play_render(lr, 256, 1.0f);
            clock_gettime(CLOCK_MONOTONIC, &y);
            d = (double)(y.tv_sec - x.tv_sec) * 1e6 + (double)(y.tv_nsec - x.tv_nsec) / 1e3;
            t[b] = d < t[b] ? d : t[b];
        }
    }
    qsort(t, CB, sizeof *t, upward);
    *mid = t[CB / 2u], *most = t[CB * 99u / 100u];
}

int main(int argc, char **argv)
{
    static ran_t none, one;
    static float plain[(size_t)ALL * 2u * BLOCK];
    uint32_t v, w, fails = 0, from = argc > 1 ? (uint32_t)atoi(argv[1]) : 0, to = argc > 1 ? from + 1u : NVIBES;
    int hard;
    if (argc > 4 && !strcmp(argv[1], "wav")) {
        uint32_t n = 18u * SEC * BLOCK, h[11] = {0x46464952, 36 + n * 4, 0x45564157, 0x20746d66, 16, 2u << 16 | 1u, 44100, 176400, 16u << 16 | 4u, 0x61746164, n * 4};
        FILE *f = fopen(argv[4], "wb");
        if (!f)
            return 2;
        fwrite(h, 4, 11, f);
        run((uint32_t)atoi(argv[2]) % NVIBES, (uint32_t)atoi(argv[3]), 0, &one, 0, f);
        return fclose(f) != 0;
    }
    if (argc > 1 && !strcmp(argv[1], "cost")) {
        for (v = 0; v < NVIBES; v++) {
            double m, x, m0, x0;
            cost(v, 99, &m0, &x0);
            printf("  %-14s without: %5.1f us, 99th %5.1f.", VIBES[v].name, m0, x0);
            for (w = 0; w <= NLEANS; w++) {
                cost(v, w, &m, &x);
                printf("  %s %+.1f%% %+.1f%%", WHAT[w], 100 * (m / m0 - 1), 100 * (x / x0 - 1));
            }
            printf("\n");
        }
        return 0;
    }
    for (v = from; v < to && v < NVIBES; v++)
        for (hard = 0; hard < 2; hard++) {
            kept = 0;
            run(v, 99, hard, &none, plain, 0);
            kept = plain;
            for (w = 0; w <= NLEANS; w++) {
                const char *bad = 0;
                run(v, w, hard, &one, 0, 0);
                if (one.peak > 0.99)
                    bad = "too loud";
                else if (one.held - none.held > (hard ? 3.0 : 4.5) || one.held - none.held < -9.0)
                    bad = "a leap in how loud it is";
                else if (one.jump > fmax(none.jump, 0.0) + 0.012)
                    bad = "a jump";
                else if (memcmp(one.eff, none.eff, sizeof one.eff) || one.cut != none.cut)
                    bad = "it did not come back to where the knobs are";
                else if (memcmp(one.want, none.want, sizeof one.want))
                    bad = "it wrote in a knob";
                else if (memcmp(&one.mus, &none.mus, sizeof one.mus))
                    bad = "the music noticed";
                else if (!hard && apart < -26.0)
                    bad = "you can't hear it";
                printf("  %-14s %-5s %-8s peak %.2f, held %+5.1f dB, brighter %+5.1f dB, new %5.1f dB, after %+4.1f dB, step %.4f%s%s\n", VIBES[v].name, hard ? "full" : "own", WHAT[w], one.peak,
                       one.held - none.held, one.high - none.high, apart, one.after - none.after, one.jump, bad ? "  FAIL: " : "", bad ? bad : "");
                fails += bad != 0;
            }
        }
    return fails != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound with the music playing it: at both ends of every control in every vibe there is sound, never too loud, with
 * no hidden offset. (That is levels: whether a control does something worth having is for ears.) What is not a number does not
 * stay. sound_test count: how many vibes. sound_test [vibe]: one vibe only, so they can run side by side. sound_test wav VIBE FILE [SECS P V ...] */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"

static const char *const NAME[NPARAM] = {"BRIGHT", "FUZZY", "BOUNCY", "DREAMY", "SHAPE", "WIDE", "METAL", "CHONK", "GROWL",
    "GRIT", "AIR", "SQUELCH", "SOFT", "LENGTH", "TAIL", "SNAP", "SPEED", "AMOUNT", "WHERE", "SWIRL", "ECHO", "GAP", "ROOMY", "PUMP",
    "PANCAKE", "ZED", "G", "PICKLES",
    "TANGLE", "LEAP", "TRIP", "LEASH"};
static int fails;

/* the other end of the MIDI cable: every note let go of, none twice */
static int cable[16][128];
static long ons, clocks, wrong;
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t pkt, uint32_t to)
{
    uint32_t st = pkt >> 8 & 0xFFu, n = pkt >> 16 & 0x7Fu;
    int *k = &cable[st & 15u][n];
    (void)to;
    if (st == 0xF8u)
        clocks++;
    if (st >> 4 == 9u) {
        ons++;
        wrong += (*k)++ != 0;
    }
    if (st >> 4 == 8u)
        wrong += --*k != 0;
}

typedef struct { double peak, rms, dc, high; } heard_t;     /* high: how much of it is quick movement, a rough brightness */

static void begin(uint32_t vibe, uint32_t seed)
{
    uint32_t p;
    play_init(seed, vibe);
    mus.zoom = VIBES[vibe].zoom;
    for (p = 0; p < NPARAM; p++)
        snd_set(p, VIBES[vibe].p[p] / 100.0f);
}

static heard_t hear(double secs, FILE *f)
{
    int32_t lr[512];
    heard_t h = {0, 0, 0, 0};
    double last = 0, e = 0, d = 0;
    long blocks = (long)(secs * 44100 / 256), b, i, skip = blocks / 6, n = 0;
    for (b = 0; b < blocks; b++) {
        play_render(lr, 256, 1.0f);
        for (i = 0; i < 512; i++) {
            double s = lr[i] / 8388608.0;
            if (!(fabs(s) <= 1.0)) {
                h.peak = 99;
                return h;
            }
            if (fabs(s) > h.peak)
                h.peak = fabs(s);
            if (f) {
                int16_t w = (int16_t)(s * 32767);
                fwrite(&w, 2, 1, f);
            }
            if (b < skip || (i & 1))
                continue;
            e += s * s;
            d += (s - last) * (s - last);
            h.dc += s;
            last = s;
            n++;
        }
    }
    h.rms = 20 * log10(sqrt(e / (double)n) + 1e-9);
    h.high = 10 * log10((d + 1e-12) / (e + 1e-12));
    h.dc = fabs(h.dc / (double)n);
    return h;
}

static void judge(const char *vibe, const char *what, heard_t h, double low)
{
    int bad = h.peak > 0.99 || h.rms < low || h.rms > -9 || h.dc > 0.02;
    if (bad)
        printf("FAIL %s %s: peak %.2f level %.1f dB offset %.3f\n", vibe, what, h.peak, h.rms, h.dc);
    fails += bad;
}

int main(int argc, char **argv)
{
    uint32_t v, p, from = 0, to = NVIBES;
    char what[40];
    if (argc > 3 && !strcmp(argv[1], "wav")) {
        FILE *f = fopen(argv[3], "wb");
        double secs = argc > 4 ? atof(argv[4]) : 20;
        uint32_t bytes = (uint32_t)(secs * 44100 / 256) * 1024u, w;
        int i;
        if (!f)
            return 1;
        begin((uint32_t)atoi(argv[2]) % NVIBES, 7);
        for (i = 5; i + 1 < argc; i += 2)
            snd_set((uint32_t)atoi(argv[i]), (float)atof(argv[i + 1]));
        fwrite("RIFF", 4, 1, f); w = 36 + bytes; fwrite(&w, 4, 1, f); fwrite("WAVEfmt ", 8, 1, f);
        w = 16; fwrite(&w, 4, 1, f); w = 1 | 2 << 16; fwrite(&w, 4, 1, f); w = 44100; fwrite(&w, 4, 1, f);
        w = 176400; fwrite(&w, 4, 1, f); w = 4 | 16 << 16; fwrite(&w, 4, 1, f); fwrite("data", 4, 1, f); fwrite(&bytes, 4, 1, f);
        hear(secs, f);
        fclose(f);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "count")) {
        printf("%u\n", (unsigned)NVIBES);
        return 0;
    }
    if (argc > 1) {
        from = (uint32_t)atoi(argv[1]);
        to = from + 1u;
    }
    for (v = from; v < to; v++) {
        heard_t h;
        begin(v, 7);
        h = hear(16, 0);
        judge(VIBES[v].name, "as it comes", h, -26);
        printf("  %-20s peak %.2f  level %5.1f dB  bright %5.1f\n", VIBES[v].name, h.peak, h.rms, h.high);
        for (p = 0; p < NPARAM; p++) {
            heard_t a, b;
            begin(v, 7);
            snd_set(p, 0.0f);
            a = hear(6, 0);
            snprintf(what, sizeof what, "%s at 0", NAME[p]);
            judge(VIBES[v].name, what, a, -36);
            begin(v, 7);
            snd_set(p, 1.0f);
            b = hear(6, 0);
            snprintf(what, sizeof what, "%s at full", NAME[p]);
            judge(VIBES[v].name, what, b, -36);
            printf("    %-8s level %5.1f .. %5.1f   bright %5.1f .. %5.1f\n", NAME[p], a.rms, b.rms, a.high, b.high);
        }
        {                                            /* the drop, diving, everything held: loud but safe; and no note left on */
            uint32_t k, r = v + 1u, n;
            begin(v, 7);
            memset(cable, 0, sizeof cable);          /* (what the runs before left ringing) */
            ons = clocks = wrong = 0;
            mus.song = 1;
            mus.zoom = 90;
            snd_set(P_FUZZY, 1.0f);
            snd_set(P_BRIGHT, 1.0f);
            for (k = 0; k < 90u; k++) {
                r = r * 1664525u + 1013904223u;
                play_ask(CMD_TOY, r >> 28);
                play_ask(CMD_CHARGE, 0);
                if (k % 7u == 0u)
                    play_ask(CMD_CALL, r >> 20 & 3u);
                snd_dive(k % 9u > 6u);
                h = hear(0.5, 0);
                snprintf(what, sizeof what, "chaos %u", k);
                if (h.peak > 0.99)
                    judge(VIBES[v].name, what, h, -99);
            }
            play_ask(CMD_PLAY, 0);
            hear(0.1, 0);
            for (k = 0, n = 0; k < 16u * 128u; k++)
                n += cable[k / 128u][k % 128u] != 0;
            if (n || wrong || ons * 6 < clocks / 2 || labs(clocks - (long)(45.0 * VIBES[v].bpm10 / 600.0 * 24.0)) > 6) {
                printf("FAIL %s MIDI: %ld notes, %u left on, %ld wrong, %ld clocks\n", VIBES[v].name, ons, n, wrong, clocks);
                fails++;
            }
        }
        {                                            /* every control thrown about, quicker than hands can; then nonsense */
            uint32_t k, r = v + 77u;
            begin(v, 9);
            for (k = 0; k < 1500u; k++) {
                r = r * 1664525u + 1013904223u;
                snd_set((r >> 24) % NPARAM, (r >> 8 & 3u) == 0u ? (float)(r >> 10 & 1u) : (float)(r >> 12 & 255u) / 255.0f);
                if (k % 50u == 0u)
                    snd_tempo(400u + (r >> 16) % 1801u);
                h = hear(0.012, 0);
                if (h.peak > 0.99) {
                    judge(VIBES[v].name, "thrown about", h, -99);
                    break;
                }
            }
            for (k = 0; k < 3u; k++) {
                double usual;
                begin(v, 9);
                hear(2.5, 0);
                usual = hear(4, 0).rms;
                begin(v, 9);
                hear(1, 0);
                snd_set(P_BRIGHT, k == 0 ? NAN : k == 1 ? INFINITY : -INFINITY);
                snd_set(P_ECHO, NAN);
                snd_note(60, k ? INFINITY : NAN, 0.5f, 0);       /* (nothing sends this: it stands for a sum gone wrong) */
                hear(0.5, 0);
                for (p = 0; p < NPARAM; p++)
                    snd_set(p, VIBES[v].p[p] / 100.0f);
                hear(1, 0);
                judge(VIBES[v].name, "after nonsense", hear(4, 0), usual - 1.5);
            }
        }
        for (p = 0; p < 16u; p++) {                  /* the four macros at every mix of their ends */
            uint32_t k;
            begin(v, 7 + p);
            mus.zoom = 100;
            for (k = 0; k < 4u; k++)
                snd_set(k, p >> k & 1u ? 1.0f : 0.0f);
            snprintf(what, sizeof what, "macros %u, zoomies 100", p);
            judge(VIBES[v].name, what, hear(6, 0), -40);
        }
    }
    printf(fails ? "sound: %d FAILED\n" : "sound: safe at both ends of every control\n", fails);
    return fails != 0;
}

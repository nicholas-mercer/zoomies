/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound with the music playing it: at both ends of every control in every vibe there is sound, never too loud, with
 * no hidden offset. (That is levels: whether a control does something worth having is for ears.) What is not a number does not
 * stay. sound_test count: how many vibes, in every look. sound_test [vibe]: one of those only, so they can run side by side. sound_test wav VIBE FILE [SECS P V ...] */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"
#include "../app/load.h"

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

static heard_t hear(double secs, FILE *f);
static uint32_t look;                    /* LOOK_FIRST: the loop, as it was; any other: the band, in that look */
static void begin(uint32_t vibe, uint32_t seed)
{
    const profile_t *v = profile(look, vibe);
    uint32_t p;
    play_init(seed, vibe);
    if (look) {
        creation_t c;
        memset(&c, 0, sizeof c);
        c.vibe = (uint8_t)vibe, c.look = (uint8_t)look;
        c.zoom = v->zoom, c.bpm10 = v->bpm10, c.key = v->key, c.mood = v->mood, c.swing = v->swing;
        memcpy(c.p, v->p, NPARAM);
        c.ph.seed = seed;
        c.ph.engine = ENGINE_BAND;
        c.ph.song = 1;
        creation_fresh(&c, v->feel);
        play_become(&c);
        play_cmds();
        play_vibe(v);
    }
    mus.zoom = v->zoom;
    for (p = 0; p < NPARAM; p++)
        snd_set(p, v->p[p] / 100.0f);
}

/* how long a note is, is heard (sound.h snd_note): where the vibe has him hold, a long one is still there when a short one is gone; and when all stops, all of it does */
static int gate(void)
{
    static int32_t lr[512];
    uint32_t v, k, i;
    int was = fails;
    for (look = 0; look < NLOOKS; look++)
        for (v = 0; v < NVIBES; v++) {
            if (look_of(look, v) != look)
                continue;
            double e[2] = {0, 0}, end;
            for (k = 0; k < 2u; k++) {
                begin(v, 7);
                hear(0.1, 0);
                mus.playing = 0;
                snd_chord_off();
                snd_bass_off();
                snd_set(P_ECHO, 0.0f), snd_set(P_ROOMY, 0.0f), snd_set(P_AIR, 0.0f), snd_set(P_CHONK, 0.0f);
                hear(4, 0);
                snd_note(60, 0.8f, 0.0f, 0, k ? 1.6f : 0.15f);
                for (i = 0; i < 44100u * 14u / 10u / 256u; i++) {
                    uint32_t j;
                    play_render(lr, 256, 1.0f);
                    for (j = 0; j < 512u && i > 44100u * 9u / 10u / 256u; j++)
                        e[k] += (lr[j] / 8388608.0) * (lr[j] / 8388608.0);
                }
            }
            if (look && profile(look, v)->snd.lead.hold > 0.5f && !(e[1] > 2 * e[0])) {
                printf("FAIL %s: a long note is as short as a short one (%.1f dB between them)\n", VIBES[v].name, 10 * log10(e[1] / e[0]));
                fails++;
            }
            begin(v, 7);
            hear(8, 0);
            play_ask(CMD_PLAY, 0);
            hear(14, 0);
            end = hear(2, 0).rms;
            if (end > -60) {
                printf("FAIL %s, look %u: sixteen seconds after it stopped there is still %.1f dB of it\n", VIBES[v].name, (unsigned)look, end);
                fails++;
            }
        }
    printf("  long notes are long, and what stops, stops: %s\n", fails > was ? "FAILED" : "fine");
    return fails > was;
}

/* the second core: 0 there, 1 not there, 2 it takes every third job and then drops it half done, as a unit that misreads would */
static int far, far_jobs, far_bad;
static uint32_t busy;                    /* what the load is said to be */
uint32_t plat_cpu_pct(void) { return busy; }
uint32_t plat_xruns(void) { return 0; }
int plat_cpu2_on(void) { return far != 1; }
int plat_cpu2_gave_up(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (far == 1)
        return 0;
    far_bad = far == 2 && ++far_jobs % 3 == 0;
    fn(far_bad ? arg / 2u : arg);
    return 1;
}
int plat_cpu2_wait(void) { return far_bad ? -1 : 0; }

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
    double few;
    uint32_t v, n, p, from = 0, to = NVIBES * NLOOKS;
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
    if (argc > 2 && !strcmp(argv[1], "sum")) {       /* all of a busy vibe's sound in one number: sum FAR */
        static int32_t lr[512];
        uint32_t sum = 0, i, j;
        far = atoi(argv[2]);
        look = argc > 3 ? (uint32_t)atoi(argv[3]) % NLOOKS : LOOK_FIRST;
        begin(2, 7);
        for (i = 0; i < 1500u; i++)
            for (play_render(lr, 256, 1.0f), j = 0; j < 512u; j++)
                sum = sum * 31u + (uint32_t)lr[j];
        printf("%u\n", (unsigned)sum);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "load")) {      /* load [LOOK] */
        look = argc > 2 ? (uint32_t)atoi(argv[2]) % NLOOKS : LOOK_FIRST;
        uint32_t i, k;
        unsigned heard[2] = {0, 1};
        for (k = 0; k < 2u; k++) {                   /* one core or two: the same to the last bit, each from a fresh start */
            char cmd[200];
            FILE *f;
            snprintf(cmd, sizeof cmd, "%.150s sum %u %u", argv[0], (unsigned)k, (unsigned)look);
            f = popen(cmd, "r");
            if (!f || fscanf(f, "%u", &heard[k]) != 1 || pclose(f))
                heard[k] = k;
        }
        if (heard[0] != heard[1]) {
            printf("FAIL two cores and one do not sound the same\n");
            fails++;
        }
        for (v = 0; v < NVIBES; v++) {               /* a core that fails now and then; and fewer notes */
            double usual;
            if (look_of(look, v) != look)
                continue;
            far = 0;
            begin(v, 7);
            hear(1, 0);
            usual = hear(look ? 14 : 6, 0).rms;
            far = 2;
            begin(v, 7);
            hear(1, 0);
            judge(VIBES[v].name, "a second core that fails", hear(look ? 14 : 6, 0), usual - (look ? 2.5 : 1.5))         /* (how two long notes beat is luck, and a decibel or more) */;
            far = 0;
            begin(v, 7);
            snd_voices(NOTES_LEAST);
            hear(1, 0);
            judge(VIBES[v].name, "three notes at once", hear(look ? 14 : 6, 0), usual - 6);
            snd_voices(NOTES_MOST);
        }
        for (busy = 120, i = 0; i < 400u; i++)       /* too much: down to three within two seconds, and no lower */
            load_look(1);
        k = load.notes == NOTES_LEAST && load.most[1] == 120u;
        for (busy = 75, i = 0; i < 20000u; i++)      /* neither: as it is */
            load_look(1);
        k = k && load.notes == NOTES_LEAST;
        for (busy = 30, i = 0; i < 60000u; i++)      /* room again: all six, in time */
            load_look(1);
        k = k && load.notes == NOTES_MOST;
        for (busy = 200, load_look(4), i = 0; i < 100u; i++)       /* a new vibe is not blamed for the last one's */
            load_look(4);
        k = k && load.most[4] == 0u;
        if (!k)
            printf("FAIL the notes at once don't follow the load\n");
        fails += !k;
        printf("  the second core, and too much to do: %s\n", fails ? "FAILED" : "fine");
        return fails != 0;
    }
    if (argc > 1 && !strcmp(argv[1], "gate"))
        return gate();
    if (argc > 1 && !strcmp(argv[1], "count")) {
        printf("%u\n", (unsigned)(NVIBES * NLOOKS));
        return 0;
    }
    if (argc > 1) {
        from = (uint32_t)atoi(argv[1]);
        to = from + 1u;
    }
    for (n = from; n < to; n++) {
        heard_t h;
        v = n % NVIBES;
        look = n / NVIBES;
        if (look_of(look, v) != look)
            continue;                                /* (it wasn't there yet) */
        few = look ? 14 : 6;                         /* (some of them leave a bar or two empty) */
        begin(v, 7);
        h = hear(16, 0);
        judge(VIBES[v].name, "as it comes", h, -26);
        printf("  %-20s look %u  peak %.2f  level %5.1f dB  bright %5.1f\n", VIBES[v].name, (unsigned)look, h.peak, h.rms, h.high);
        for (p = 0; p < NPARAM; p++) {
            heard_t a, b;
            begin(v, 7);
            snd_set(p, 0.0f);
            a = hear(few, 0);
            snprintf(what, sizeof what, "%s at 0", NAME[p]);
            judge(VIBES[v].name, what, a, -36);
            begin(v, 7);
            snd_set(p, 1.0f);
            b = hear(few, 0);
            snprintf(what, sizeof what, "%s at full", NAME[p]);
            judge(VIBES[v].name, what, b, -36);
            printf("    %-8s level %5.1f .. %5.1f   bright %5.1f .. %5.1f\n", NAME[p], a.rms, b.rms, a.high, b.high);
        }
        {                                            /* the drop, diving, everything held: loud but safe; and no note left on */
            uint32_t k, r = v + 1u, left;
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
            snd_dive(0);                             /* (or all that follows is heard from under water) */
            play_ask(CMD_PLAY, 0);
            hear(0.1, 0);
            for (k = 0, left = 0; k < 16u * 128u; k++)
                left += cable[k / 128u][k % 128u] != 0;
            if (left || wrong || ons * (look ? 12 : 6) < clocks / 2 || labs(clocks - (long)(45.0 * profile(look, v)->bpm10 / 600.0 * 24.0)) > 6) {
                printf("FAIL %s MIDI: %ld notes, %u left on, %ld wrong, %ld clocks\n", VIBES[v].name, ons, left, wrong, clocks);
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
                usual = hear(few - 2, 0).rms;
                begin(v, 9);
                hear(1, 0);
                snd_set(P_BRIGHT, k == 0 ? NAN : k == 1 ? INFINITY : -INFINITY);
                snd_set(P_ECHO, NAN);
                snd_note(60, k ? INFINITY : NAN, 0.5f, 0, 0.3f);       /* (nothing sends this: it stands for a sum gone wrong) */
                hear(0.5, 0);
                for (p = 0; p < NPARAM; p++)
                    snd_set(p, profile(look, v)->p[p] / 100.0f);
                hear(1, 0);
                judge(VIBES[v].name, "after nonsense", hear(few - 2, 0), usual - 2.5);
            }
        }
        for (p = 0; p < 16u; p++) {                  /* the four macros at every mix of their ends */
            uint32_t k;
            begin(v, 7 + p);
            mus.zoom = 100;
            for (k = 0; k < 4u; k++)
                snd_set(k, p >> k & 1u ? 1.0f : 0.0f);
            snprintf(what, sizeof what, "macros %u, zoomies 100", p);
            judge(VIBES[v].name, what, hear(few, 0), -40);
        }
    }
    printf(fails ? "sound: %d FAILED\n" : "sound: safe at both ends of every control\n", fails);
    return fails != 0;
}

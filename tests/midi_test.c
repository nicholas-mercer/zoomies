/* SPDX-License-Identifier: GPL-3.0-only */
/* The cable, on its bad days: a computer that reads slowly, stops reading, or is unplugged with notes on; and clocks that come in
 * from one side, from two, with jitter, and stop. No note may stay on. The real play.h, on a pretend USB. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"

static int fails;
static uint32_t every = 1, quarter;      /* which of the slow computers: they take the longest */
static uint32_t engine;                  /* who plays: ENGINE_* */
#define NEED(ok, ...) do { if (!(ok) && fails++ < 15) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }

/* the queue out, and the computer at the other end */
static uint32_t q[256], qr, qw, size = 64, links = 1;
static int on[4][128];
static long ons, twice, stray, lost, clocks, starts, stops, orphans;
static int told;                         /* the computer thinks we are playing */
uint32_t plat_midi_out_link(void) { return links; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return size - (qw - qr); }
void plat_midi_send(uint32_t p, uint32_t to)
{
    (void)to;
    if (qw - qr >= size)
        lost++;
    else
        q[qw++ % 256u] = p;
}

static void reads(uint32_t n)
{
    while (n-- && qr != qw) {
        uint32_t p = q[qr++ % 256u], st = p >> 8 & 0xFFu, a = p >> 16 & 0x7Fu, ch = st & 3u;
        switch (st >> 4) {
        case 9: ons++; twice += on[ch][a]++ != 0; orphans += !told; break;
        case 8: if (on[ch][a]) on[ch][a] = 0; else stray++; break;
        case 11: if (a == 123u) memset(on[ch], 0, sizeof on[ch]); break;
        default:
            clocks += st == 0xF8u;
            if (st == 0xFAu) { starts++; told = 1; }
            if (st == 0xFCu) { stops++; told = 0; }
        }
    }
}

static uint32_t ringing(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < 4u * 128u; i++)
        n += on[i / 128u][i % 128u] != 0;
    return n;
}

static void begin(uint32_t seed, uint32_t room)
{
    qr = qw = 0;
    size = room;
    memset(on, 0, sizeof on);
    ons = twice = stray = lost = clocks = starts = stops = orphans = told = 0;
    link = links;
    play_init(seed, seed % SAVE_FIRST_VIBES);
    if (engine) {                        /* 1: the band in the first look; 2: in the one it has now; 3: that, in G, where the tune under the sofa is at its lowest */
        mus.engine = ENGINE_BAND;
        if (engine > 1u)
            play_vibe(profile(LOOK_NOW, seed));
        if (engine > 2u)
            mus.root = 43;
        music_seed(&mus, seed);
    }
    mus.zoom = 95;
    mus.song = 1;
}

static void block(void)
{
    static int32_t lr[512];
    play_render(lr, 256, 1.0f);
}

static void slow_computers(void)
{
    static const uint32_t ROOM[4] = {8, 12, 24, 64};
    uint32_t n, b, r = 9;
    long all = 0;
    for (n = quarter * 12u; n < (every ? 48u : quarter * 12u + 12u); n++) {
        begin(n, ROOM[n % 4u]);
        for (b = 0; b < 3000u; b++) {
            r = r * 1664525u + 1013904223u;
            if (b % 23u == 0u) {
                play_ask(CMD_TOY, r >> 28);
                play_ask(CMD_DROP, r >> 20 & 15u);
            }
            if (b % 301u == 0u)
                play_ask(CMD_CALL, r >> 24 & 3u);
            if (b % 701u == 700u)
                play_ask(CMD_CHARGE, 0);
            block();
            if (b / 200u % 3u != 2u)             /* over a second without reading at all, every so often */
                reads(n / 4u % 3u + 1u);
        }
        play_ask(CMD_PLAY, 0);
        for (b = 0; b < 400u; b++) {             /* it stops while nobody reads; then they do */
            block();
            if (b > 100u)
                reads(1);
        }
        NEED(!ringing() && !twice && !stray && !lost, "slow computer %u: %u left on, %ld twice, %ld strays, %ld lost", n, ringing(), twice, stray, lost);
        NEED(stops == 1 && !told, "slow computer %u: it was never told to stop", n);
        all += ons;
    }
    NEED(all > (every ? 2000 : 500), "hardly a note got through (%ld)", all);
    printf("  %u slow computers, 8 to 64 messages of room: %ld notes, none left on\n", every ? 48u : 12u, all);
}

static void unplugged(void)
{
    uint32_t n, b, held = 0;
    for (n = 0; n < 40u; n++) {
        begin(n, 64);
        for (b = 0; b < 300u + n * 17u; b++) {
            block();
            reads(64);
        }
        held += ringing();
        size = 0;                                /* the cable is out: no room, nothing arrives */
        qr = qw = 0;
        for (b = 0; b < 200u + n; b++)
            block();
        size = 64;
        links++;
        for (b = 0; b < 700u; b++) {
            block();
            reads(64);
        }
        NEED(starts == 2, "plugged in again: %ld Starts, not one more", starts - 1);
        play_ask(CMD_PLAY, 0);
        block();
        reads(64);
        NEED(!ringing() && !twice && !lost, "plugged in again: %u left on, %ld twice, %ld lost", ringing(), twice, lost);
    }
    NEED(held > 20u, "nothing was on when the cable came out: this proves nothing");
    printf("  the cable pulled 40 times with %u notes on: none left on afterwards\n", held);
}

/* clocks at bpm from port for secs, each up to jitter ms late */
static double ms, next_tick[2];
static uint32_t dice = 3;
static void lead(int port, double bpm, double secs, double jitter)
{
    double end = ms + secs * 1000.0, gap = 60000.0 / bpm / 24.0;
    if (next_tick[port] < ms)
        next_tick[port] = ms;
    while (ms < end) {
        for (;;) {
            double late;
            dice = dice * 1664525u + 1013904223u;
            late = jitter * (double)(dice >> 16) / 65536.0;
            if (next_tick[port] + late > ms)
                break;
            play_led(0xF8, port);
            next_tick[port] += gap;
        }
        block();
        reads(64);
        ms += 256000.0 / 44100.0;
    }
}

static void quiet(double secs)
{
    double end = ms + secs * 1000.0;
    for (; ms < end; ms += 256000.0 / 44100.0) {
        block();
        reads(64);
    }
}

static void clocks_in(void)
{
    static const double BPM[6] = {40, 72.5, 100, 120, 174, 240};
    uint32_t i, was;
    long sent;
    for (i = 0; i < 6u; i++) {
        begin(i, 64);
        ms = next_tick[0] = next_tick[1] = 0;
        quiet(0.5);
        play_led(0xFA, 0);
        NEED(play_said == 1 && mus.now == 0, "Start did not go to the top");
        lead(0, BPM[i], 20, i & 1u ? 3 : 0);
        NEED(led && fabs(play_bpm10 / 10.0 - BPM[i]) < BPM[i] * 0.012, "a clock at %.1f was taken for %.1f", BPM[i], play_bpm10 / 10.0);
        {
            double at = 20.0 * BPM[i] / 60.0 * 96.0;     /* where the other machine is, in our ticks */
            NEED(fabs((double)mus.now - at) < 14.0, "at %.1f we are %.0f ticks (96 a beat) from it after 20 s", BPM[i], (double)mus.now - at);
        }
        sent = clocks;
        lead(0, BPM[i], 2, 0);
        NEED(clocks == sent, "a clock sent back at the one we follow");
        lead(0, BPM[i], 2, 0);
        play_ask(CMD_TEMPO, 900);                /* the tempo is not ours now */
        block();
        NEED(play_bpm10 != 900u || BPM[i] < 91, "TEMPO moved under the clock");
        was = play_bpm10;
        play_led(0xFC, 1);                       /* another machine's Stop, and its Start: not ours */
        play_led(0xFA, 1);
        play_led(0xF8, 1);
        NEED(mus.playing && mus.now > 100u, "the second clock was listened to");
        quiet(0.8);
        NEED(led, "gave up on the clock after under a second");
        quiet(0.6);
        NEED(!led && mus.playing && play_bpm10 == was, "the clock went away: playing %u, %u after %u", mus.playing, play_bpm10, was);
        play_led(0xFA, 1);                       /* now the other one may */
        lead(1, 100, 6, 0);
        NEED(led && led_port == 1 && fabs(play_bpm10 / 10.0 - 100) < 2, "the other clock cannot take over");
        play_led(0xFC, 1);
        block();
        reads(64);
        NEED(!mus.playing && play_said == 2 && !ringing(), "Stop: playing %u, %u notes on", mus.playing, ringing());
        was = mus.now;
        lead(1, 100, 1, 0);
        play_led(0xFB, 1);
        NEED(mus.playing && mus.now >= was && mus.now > 96u, "Continue went to the top");
    }
    begin(1, 64);                                /* both at once, at different tempos, from the start */
    ms = next_tick[0] = next_tick[1] = 0;
    for (; ms < 8000; ms += 256000.0 / 44100.0) {
        for (; next_tick[0] <= ms; next_tick[0] += 60000.0 / 120.0 / 24.0)
            play_led(0xF8, 0);
        for (; next_tick[1] <= ms; next_tick[1] += 60000.0 / 90.0 / 24.0)
            play_led(0xF8, 1);
        block();
    }
    NEED(led && fabs(play_bpm10 / 10.0 - 120) < 2, "two clocks, 120 and 90, were taken for %.1f", play_bpm10 / 10.0);
    begin(2, 64);                                /* a Start with no clock after it: we do not wait for ever */
    play_led(0xFA, 0);
    quiet(1.5);
    was = mus.now;
    quiet(1);
    NEED(mus.now > was + 100u, "a Start without a clock, and nothing plays");
    printf("  clocks from 40 to 240 followed, a second one ignored, a lost one played on from\n");
}

/* many settings at once: whole or not at all, and a queue that overflows says so */
static void asking(void)
{
    creation_t c;
    music_t seen;
    uint32_t i;
    begin(3, 64);
    memset(&c, 0, sizeof c);
    c.bpm10 = 900;
    c.vibe = 2;
    c.zoom = 33;
    c.ph.seed = 4242;
    creation_fresh(&c, PROFILE[LOOK_FIRST][2].feel);
    play_missed = 0;
    for (i = 0; i < CMD_Q; i++)
        play_ask(CMD_ZOOM, i);
    NEED(!play_missed && !play_ask(CMD_ZOOM, 1) && play_missed, "a full queue does not say so");
    block();
    play_become(&c);
    play_look(&seen);
    NEED(seen.seed == 4242u && mus.seed != 4242u, "what was asked for is not seen until it plays");
    block();
    NEED(mus.seed == 4242u && mus.zoom == 33u && play_bpm10 == 900u && mus.feel == PROFILE[LOOK_FIRST][2].feel && !coming_new, "a creation did not arrive whole");
}

/* midi_test           all of it
 * midi_test N ENGINE  one part of it, 0 .. 3, with that engine: tests/run_sound.sh has them side by side. 4 .. 7: a quarter of part 0 */
int main(int argc, char **argv)
{
    static void (*const PARTS[4])(void) = {slow_computers, unplugged, clocks_in, asking};
    uint32_t i;
    engine = argc > 2 ? (uint32_t)atoi(argv[2]) : ENGINE_LOOP;
    if (argc > 1 && atoi(argv[1]) > 3) {
        every = 0;
        quarter = (uint32_t)atoi(argv[1]) & 3u;
    }
    for (i = 0; i < 4u; i++)
        if (argc < 2 || (uint32_t)atoi(argv[1]) == i || (!every && !i))
            PARTS[i]();
    if (fails)
        printf("midi: %d FAILED\n", fails);
    else
        printf("midi: no note left on, one clock at a time (part %s, engine %u)\n", argc > 1 ? argv[1] : "all", (unsigned)engine);
    return fails != 0;
}

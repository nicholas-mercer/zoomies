/* SPDX-License-Identifier: GPL-3.0-only */
/* The cable, on its bad days: a computer that reads slowly, stops reading, or is unplugged with notes on; and clocks that come in
 * from one side, from two, with jitter, and stop. No note may stay on. And notes that come in: what counts as one, whose, how many, and our own
 * coming straight back. The real play.h, on a pretend USB. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"

static int fails;
static uint32_t returned, returns;
static uint32_t every = 1, quarter;      /* which of the slow computers: they take the longest */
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
    visit_from = NOTES_ALL;
    qr = qw = 0;
    size = room;
    memset(on, 0, sizeof on);
    ons = twice = stray = lost = clocks = starts = stops = orphans = told = 0;
    link = links;
    play_init(seed, seed % NVIBES);
    if (seed % NVIBES == VIBE_SOFA)      /* in G, where the tune under the sofa is at its lowest */
        mus.root = 43;
    music_seed(&mus, seed);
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
    creation_fresh(&c, 2);
    play_missed = 0;
    for (i = 0; i < CMD_Q; i++)
        play_ask(CMD_ZOOM, i);
    NEED(!play_missed && !play_ask(CMD_ZOOM, 1) && play_missed, "a full queue does not say so");
    block();
    play_become(&c, 0);
    play_look(&seen);
    NEED(seen.seed == 4242u && mus.seed != 4242u, "what was asked for is not seen until it plays");
    block();
    NEED(mus.seed == 4242u && mus.zoom == 33u && play_bpm10 == 900u && mus.feel == 2u && !coming_new, "a creation did not arrive whole");
}

static uint32_t on_pkt(uint32_t ch, uint32_t note, uint32_t vel) { return 9u | (0x90u | ch) << 8 | note << 16 | vel << 24; }
static void wait_ms(uint32_t n) { uint32_t b; for (b = 0; b < n * 441u / 2560u + 1u; b++) { block(); reads(64); } }

/* notes from outside are yarn. What is one, whose, and that nothing else in there does anything */
static void visitors(void)
{
    static phrase_t was;
    uint32_t i, n, bpm;
    begin(5, 64);
    wait_ms(3000);
    n = visit.seen;
    play_visit(on_pkt(0, 61, 90), 0);
    for (i = 0; i < 6u; i++) {                   /* whose count at all: only the jack's, everybody's, nobody's */
        static const uint8_t YES[6] = {0, 1, 1, 1, 0, 0};
        uint32_t was_ = visit.seen;
        visit_from = (uint8_t)(i / 2u);
        visit.who = 0;
        mus.nheard = mus.nheard > 1u ? 1u : mus.nheard;
        NEED((play_visit(on_pkt(0, 70, 90), i & 1u ? PORT_TRS : PORT_USB), visit.seen - was_) == YES[i], "notes in %u, port %u", i / 2u, i & 1u);
    }
    begin(5, 64);
    wait_ms(3000);
    n = visit.seen;
    play_visit(on_pkt(0, 61, 90), 0);
    NEED(visit.seen == n + 1u && mus.nheard == 1u && mus.heard[0].vel == 90u, "a note came in and was not yarn");
    /* everything that is not a note-on: off, on at nothing, pressure, a pedal, a program, a wheel, SysEx, nonsense, drums */
    {
        static const uint32_t NOT[9] = {0x003D8008u, 0x003D9009u, 0x4040A00Au, 0x7F40B00Bu, 0x0005C00Cu, 0x4000E00Eu, 0x007EF004u, 0xFFFFFFFFu, 0x5A269909u};
        phrase_t now;
        music_take(&mus, &was);
        for (i = 0; i < 9u; i++)
            play_visit(NOT[i], 0);
        music_take(&mus, &now);
        NEED(visit.seen == n + 1u && mus.nheard == 1u && !memcmp(&was, &now, sizeof was), "something that is no note was taken for one");
    }
    play_visit(on_pkt(3, 64, 90), 0);            /* another channel, another port, at the same time: later, please */
    play_visit(on_pkt(0, 64, 90), 1);
    NEED(visit.seen == n + 1u, "two at once were listened to");
    wait_ms(2300);
    play_visit(on_pkt(3, 64, 90), 1);
    NEED(visit.seen == n + 2u, "the first has gone, and the second may not");
    /* a key held for ever, let go of twice, and the cable pulled in between: nothing of it stays on */
    wait_ms(2300);
    for (i = 0; i < 20u; i++) {
        play_visit(on_pkt(0, 50u + i, 100), 0);
        wait_ms(300);
    }
    play_ask(CMD_PLAY, 0);
    wait_ms(300);
    NEED(!ringing(), "%u of a visitor's notes are still on", ringing());
    bpm = play_bpm10;
    n = visit.seen;
    play_visit(on_pkt(0, 90, 100), 0);
    NEED(!mus.playing && play_bpm10 == bpm && visit.seen == n + 1u, "a note woke the band, or moved the tempo");
    /* shown twice from outside it is a tune, as from the white keys */
    begin(5, 64);
    mus.song = 0;
    mus.out = 0;
    mus.zoom = 30;
    for (n = 0; n < 2u; n++) {
        for (i = 0; i < 4u; i++) {
            static const uint8_t TUNE[4] = {3, 7, 5, 9};
            play_visit(on_pkt(2, music_note(&mus, TUNE[i]) + 24u, 100), 1);        /* (two octaves up: the same keys, all the same) */
            wait_ms(420);
        }
        wait_ms(1500);
    }
    NEED(visit.ours || mus.mine, "shown twice from outside, and it isn't his");
    music_take(&mus, &was);                      /* what you caught is yours: nobody else adds to it */
    play_ask(CMD_CATCH, 1);
    wait_ms(20);
    music_take(&mus, &was);
    wait_ms(2300);
    for (i = 0; i < 8u; i++)
        play_visit(on_pkt(0, 41u + i * 3u, 100), 0);
    NEED(!memcmp(was.cur, mus.cur, sizeof was.cur), "a visitor changed what was caught");
    printf("  notes in: yarn, from one at a time; offs, held keys, wheels and drums do nothing\n");
}

/* a storm, and our own notes sent straight back at us by a computer: bounded, and never a note left on */
static void storms(void)
{
    uint32_t b, i, n, r = 5, before;
    long mine;
    begin(3, 64);
    wait_ms(500);
    n = visit.seen;
    for (b = 0; b < 172u * 20u; b++) {           /* twenty seconds of eighty notes in every block */
        for (i = 0; i < 80u; i++) {
            r = r * 1664525u + 1013904223u;
            play_visit(on_pkt(0, r >> 24 & 127u, 1u + (r >> 16 & 126u)), 0);
        }
        block();
        reads(64);
    }
    NEED(visit.seen - n <= 21u * 2u * VISITS && visit.many > 100000u, "a storm: %u notes got through", visit.seen - n);
    NEED(!twice && !stray && !lost, "a storm: %ld twice, %ld strays, %ld lost", twice, stray, lost);
    printf("  a storm of 4,000,000 notes a minute: %u a second got through\n", (visit.seen - n) / 20u);
    play_ask(CMD_PLAY, 0);
    wait_ms(300);
    NEED(!ringing(), "after a storm %u are left on", ringing());
    for (n = 0; n < 2u; n++) {                   /* an echo: at once, and half a second late */
        static uint32_t late[4096];
        uint32_t w = 0, k = 0, held = n ? 86u : 2u;
        begin(7, 64);
        before = 0;
        mine = 0;
        for (b = 0; b < 172u * 30u; b++) {
            uint32_t was = sent_w;
            block();
            for (; was != sent_w; was++)
                late[w++ % 4096u] = sent[was % SENT].note | b << 8;
            while (k != w && b - (late[k % 4096u] >> 8) >= held) {
                play_visit(on_pkt(0, late[k++ % 4096u] & 127u, 90), 0);
                mine++;
            }
            reads(64);
        }
        before = visit.seen;
        NEED(mine > 100 && (n || !before), "our own notes, %s: %u of %ld were taken for a visitor's", n ? "late" : "at once", before, mine);
        NEED(before <= 31u * 2u * VISITS, "our own notes fed on themselves: %u", before);
        printf("  our own notes sent back %s: %u of %ld taken for a visitor's\n", n ? "half a second late" : "at once", before, mine);
    }
}

/* What is thrown comes round two bars on: from a white key, the cable or the jack; slow and fast; by our own clock or somebody's; whenever in a block or a step
 * the key goes down. In time, too. PLAY in between only makes it wait. A Start from outside begins everything again, and what hung in the air is gone, as ever */
static void round_again(uint32_t how, double bpm, uint32_t clock, uint32_t seed)
{
    static music_t bare;
    uint32_t step, k, key, b, there = 0, quiet_ = 0;
    double from, took;
    begin(seed, 64);
    mus.zoom = 50;
    visit.who = 0;
    ms = 0;
    next_tick[0] = next_tick[1] = 0;
    play_tempo((uint32_t)(bpm * 10.0));
    clock ? lead(PORT_USB, bpm, 600.0 / bpm + seed * 0.0061, 0) : quiet(600.0 / bpm + seed * 0.0061);
    key = seed * 7u % 16u;
    if (how)
        play_visit(on_pkt(0, music_note(&mus, (int32_t)key) + 24u, 100), how == 1u ? PORT_USB : PORT_TRS);     /* (two octaves up: never ours coming back) */
    else
        play_ask(CMD_DROP, key);
    block();
    ms += 256000.0 / 44100.0;
    if (!mus.nheard)
        return;                          /* (it was his own note, coming back) */
    step = mus.heard[mus.nheard - 1u].step;
    k = step % MUS_STEPS;
    bare = mus;                          /* what the tune would play there by itself */
    bare.keep[k] = 0;
    while (bare.step <= step + MUS_STEPS) {
        uint32_t was = bare.step, i;
        bare.nev = 0;
        music_tick(&bare);
        for (i = 0; was == step + MUS_STEPS && bare.step != was && i < MUS_WAITS; i++)
            quiet_ |= bare.wait[i].live && bare.wait[i].kind == EV_NOTE && bare.wait[i].who != NWHO && bare.wait[i].n == mus.drop[k];
    }
    quiet_ |= bare.charge == CHARGE_BUILD;
    from = ms - (double)(int32_t)(mus.now - step * MUS_TICKS) * 625.0 / bpm;
    for (b = 0; b < 6000u && mus.step <= step + MUS_STEPS; b++) {
        clock ? lead(PORT_USB, bpm, 0.0058, 0) : quiet(0.0058);
        if (seed % 3u == 0u && !clock && b == 60u) {             /* a nap in the middle */
            uint32_t now;
            play_ask(CMD_PLAY, 0);
            quiet(0.1);
            now = mus.now;
            quiet(0.5);
            NEED(mus.now == now && mus.keep[k] == MUS_KEEP, "napping, and it goes on fading");
            from += 600.0;
            play_ask(CMD_PLAY, 1);
        }
    }
    there = mus.rang == k && (int32_t)(mus.rang_t - (step + MUS_STEPS) * MUS_TICKS) >= 0 && mus.rang_t - (step + MUS_STEPS) * MUS_TICKS < MUS_TICKS;
    NEED(there || quiet_, "way %u, %.0f bpm, clock %u, seed %u: two bars on, and it isn't there", how, bpm, clock, seed);
    took = ms - from + MUS_AHEAD * 625.0 / bpm;
    NEED(clock || fabs(took - 480000.0 / bpm) < 12.0 + 480000.0 / bpm * 0.002 + (seed % 3u ? 0.0 : 15.0),    /* (somebody else's is steered to, so only ours has a length) */
         "way %u, %.0f bpm, clock %u, seed %u: back after %.0f ms, not %.0f", how, bpm, clock, seed, took, 480000.0 / bpm);
    returned += there;
    returns++;
}
static void round_and_round(void)
{
    static const double BPM[3] = {40, 124, 220};
    uint32_t how, i, clock, seed;
    for (i = 0; i < 3u; i++)
        for (how = 0; how < 3u; how++)
            for (clock = 0; clock < 2u; clock++)
                for (seed = 1; seed <= 9u; seed++)
                    round_again(how, BPM[i], clock, seed);
    begin(5, 64);
    quiet(4.0);
    play_ask(CMD_DROP, 5);
    quiet(0.2);
    NEED(music_aloft(&mus, 0) == 1u && mus.just, "thrown, and it doesn't hang");
    play_led(0xFA, PORT_USB);
    NEED(!music_aloft(&mus, 0) && !mus.just, "a Start, and it still hangs");
    NEED(returns > 150u, "hardly a note counted (%u)", returns);
    printf("  thrown at 40 to 220, three ways in, two clocks: %u of %u back two bars on, and in time; the rest where the tune has it or he is coming\n", returned, returns);
}

/* midi_test    all of it
 * midi_test N  one part of it, 0 .. 3, 8, 9 or 10: tests/run_sound.sh has them side by side. 4 .. 7: a quarter of part 0 */
int main(int argc, char **argv)
{
    static void (*const PARTS[7])(void) = {slow_computers, unplugged, clocks_in, asking, visitors, storms, round_and_round};
    uint32_t i, which = argc > 1 ? (uint32_t)atoi(argv[1]) : 99u;
    if (which >= 4u && which < 8u) {
        every = 0;
        quarter = which & 3u;
        which = 0;
    } else if (which >= 8u && which <= 10u)
        which -= 4u;
    for (i = 0; i < 7u; i++)
        if (argc < 2 || which == i)
            PARTS[i]();
    if (fails)
        printf("midi: %d FAILED\n", fails);
    else
        printf("midi: no note left on, one clock at a time (part %s)\n", argc > 1 ? argv[1] : "all");
    return fails != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* PAWS ON in time (app/sound/timed.h), with the real play.h and sound.c: tests/timed_test.py builds it and runs its parts side by side.
 * Where a beat is, is not asked of timed.h but of the music: it strikes PUMP's duck on each (EV_BEAT), and that is looked for in the same 32 frames.
 *   timed_test bar TEMPO(0..7) | place VIBE(0..8) | beat | let_go | rest     a part each, so that they can go side by side
 *   timed_test sum VIBE KEYS MASK    a check sum of 40 s, sound and MIDI, with KEYS (bits of LEAN_*) held for a while. -DRELEASED: from 1.7.2-beta1, where there is no MASK
 *   timed_test trace VIBE KEYS MASK BEAT     where the filter and the echo are put, for the picture
 *   timed_test cost                  what a block takes on this computer */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sound/sound.c"
static void watch(void);
static void watched(int32_t *lr, uint32_t n, float gain) { watch(); snd_render(lr, n, gain); }
#define snd_render watched
#include "play.h"
#undef snd_render

static uint64_t sum = 14695981039346656037ull;
static void add(uint32_t x) { sum = (sum ^ x) * 1099511628211ull; }
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { add(p); add(to); }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }

static void tune_up(uint32_t vibe, uint32_t bpm10)
{
    creation_t c;
    uint32_t i;
    play_init(7, vibe);
    memset(&c, 0, sizeof c);
    creation_fresh(&c, vibe);
    c.vibe = (uint8_t)vibe;
    c.zoom = profile(vibe)->zoom, c.bpm10 = (uint16_t)(bpm10 ? bpm10 : profile(vibe)->bpm10), c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
    memcpy(c.p, profile(vibe)->p, NPARAM);
    c.ph.seed = 7, c.ph.song = 1;
    play_become(&c, 0);
    play_cmds();
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)profile(vibe)->p[i] / 100.0f);
}
static int32_t lr[512];

#ifdef RELEASED
static void watch(void) {}
#else
static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 30) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
#define P (1u << LEAN_WOBBLE)
#define S (1u << LEAN_SHINE)
#define MS(n) ((uint32_t)((n) * 44.1 / SND_SUB))

/* every 32 frames, after the music's ticks and before the sound: the hands, and then what the experiment did the time before */
typedef struct { uint32_t at, keys; float deep; } hand_t;         /* at: 32s of frames since watching began */
static hand_t hands[64];
static uint32_t nhands, subs, beat_sub, beats, bar_sub, swell_sub, arrived;
static float duck_was, most_step, most_cut, cut_was, eff_was[NPARAM], top[NLEANS], held_[NLEANS];
static int there_was;
static void press(uint32_t at, uint32_t keys, float deep) { hands[nhands++] = (hand_t){at, keys, deep}; }       /* keys: exactly those are held from now on */
static void watch(void)
{
    uint32_t i, k;
    if (duck > duck_was) {               /* the music has struck a beat, since the last 32 */
        beats++, beat_sub = subs;
        if ((mus.now - 1u) / 96u % 4u == 0u)
            bar_sub = subs;
    }
    for (i = 0; i < nhands; i++)
        if (hands[i].at == subs)
            for (k = 0; k < NLEANS; k++)
                snd_lean(k, hands[i].keys >> k & 1u ? hands[i].deep : 0.0f);
    subs++;
}
static void look_(void)                  /* after each 32 */
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++) {
        if (subs > 700u)
            most_step = fmaxf(most_step, fabsf(eff[i] - eff_was[i]));
        eff_was[i] = eff[i];
    }
    if (subs > 700u)
        most_cut = fmaxf(most_cut, fabsf(cutoff_oct - cut_was));
    cut_was = cutoff_oct;
    for (i = 0; i < NLEANS; i++)
        held_[i] = snd_leaning(i), top[i] = fmaxf(top[i], held_[i]);
    if (timed.there && !there_was)
        swell_sub = subs - 1u, arrived++;
    there_was = timed.there;
    duck_was = duck;
}
static void run(uint32_t to) { while (subs < to) { play_render(lr, SND_SUB, 1.0f); look_(); } }
static void start(uint32_t vibe, uint32_t bpm10)
{
    tune_up(vibe, bpm10);
    snd_timed(SND_TIMED);
    nhands = subs = beat_sub = beats = bar_sub = swell_sub = arrived = 0;
    duck_was = most_step = most_cut = cut_was = 0;
    memset(top, 0, sizeof top);
    there_was = 0;
}
static int home(void) { return timed.level[0] == 0.0f && timed.level[1] == 0.0f && timed.wash == 0.0f; }

static void on_the_bar(uint32_t i)             /* wherever it is pressed, at any tempo: it arrives within the 32 frames the bar's first beat is in, one beat to five later */
{
    static const uint32_t BPM[] = {400, 703, 780, 940, 1040, 1240, 1380, 2200};
    uint32_t k, n = 0;
    double worst = 0;
        for (k = 0; k < 41; k++) {
            double beat = 60.0 / (BPM[i] / 10.0) * 44100 / SND_SUB;
            uint32_t at = 2000u + (uint32_t)(k * beat / 10.0);
            float quick;
            start(VIBE_BIG_ROOM, BPM[i]);
            press(at, S, 1.0f);
            run(at + MS(120));
            quick = timed.level[LEAN_SHINE];
            NEED(quick > 0.12f, "%u, press %u: after 120 ms it has only gone %.2f", BPM[i] / 10, k, quick);
            run(at + (uint32_t)(5.2 * beat));
            NEED(arrived == 1 && swell_sub <= bar_sub && timed.to % 384u == 0u, "%u, press %u: arrived %u times", BPM[i] / 10, k, arrived);
            {
                double took = (swell_sub - at) / beat;
                uint32_t bar = timed.to;
                NEED(took > 0.98 && took < 5.02, "%u, press %u: it took %.2f beats", BPM[i] / 10, k, took);
                /* again, stopping there: was the music's beat struck in the very same 32? */
                start(VIBE_BIG_ROOM, BPM[i]);
                press(at, S, 1.0f);
                run(swell_sub ? swell_sub : at);
                while (!arrived) run(subs + 1u);
                NEED(bar_sub == swell_sub && mus.now - 1u == bar, "%u, press %u: the bar was at %u, it arrived at %u", BPM[i] / 10, k, bar_sub, swell_sub);
                worst = fmax(worst, fabs((double)bar_sub - swell_sub) * SND_SUB / 44.1);
            }
            n++;
        }
    printf("  SWELL at %u BPM: %u presses, on the bar line each time, %.1f ms out at most (looked at every 0.7 ms)\n", BPM[i] / 10, n, worst);
}

static void on_the_beat(void)            /* PULSE: brightest on the beat, wherever it is pressed */
{
    static const uint32_t BPM[] = {600, 780, 880, 940, 1240, 1380, 2200};
    uint32_t i, k;
    double worst = 0;
    for (i = 0; i < sizeof BPM / sizeof *BPM; i++)
        for (k = 0; k < 7; k++) {
            double beat = 60.0 / (BPM[i] / 10.0) * 44100 / SND_SUB;
            uint32_t at = 2000u + (uint32_t)(k * beat / 7.0), n = 0, per;
            float a = 2, b = 2;            /* (no peak until two have been looked at) */
            start(VIBE_BIG_ROOM, BPM[i]);
            press(at, P, 1.0f);
            run(at + MS(250));
            NEED(timed.level[LEAN_WOBBLE] > 0.8f, "%u: PULSE is only %.2f there after 250 ms", BPM[i], timed.level[LEAN_WOBBLE]);
            per = timed.per;
            NEED(per == (BPM[i] < 894u ? 48u : 96u), "%u BPM: every %u ticks", BPM[i] / 10, per);
            while (n < 8u) {
                float c = timed.sway;
                double off;
                run(subs + 1u);
                if (a < b && b >= c && b > 0.9f) {
                    off = ((mus.now - 1u) % per + play_frac / 65536.0) / 96.0 * beat * SND_SUB / 44.1;         /* ms since the music's own beat */
                    off = off > per / 96.0 * beat * SND_SUB / 88.2 ? off - per / 96.0 * beat * SND_SUB / 44.1 : off;
                    worst = fmax(worst, fabs(off)), n++;
                    NEED(fabs(off) < 12.0, "%u BPM: brightest %.1f ms from the beat", BPM[i] / 10, off);
                }
                a = b, b = c;
            }
        }
    printf("  PULSE: brightest within %.1f ms of the beat, 60 to 220 BPM\n", worst);
}

static void let_go(void)                 /* before the bar, on it, after it: it goes home from there, and the bar line that was meant does nothing */
{
    int d;
    for (d = -400; d <= 400; d += d > -8 && d < 8 ? 1 : 28) {
        uint32_t at = 3000u, bar;
        float was, up = 0;
        start(VIBE_RUST_CLAWS, 0);
        press(at, S, 1.0f);
        run(at + 1u);
        while (!arrived) run(subs + 1u);
        bar = swell_sub;
        start(VIBE_RUST_CLAWS, 0);
        press(at, S, 1.0f), press((uint32_t)((int)bar + d), 0, 0);
        run((uint32_t)((int)bar + d) + 1u);
        was = timed.level[LEAN_SHINE] + timed.wash;
        while (subs < bar + 400u + 5u * 1378u) {
            float now;
            run(subs + 1u);
            now = timed.level[LEAN_SHINE] + timed.wash;
            up = fmaxf(up, now - was), was = now;
        }
        NEED(up <= 0.0f, "let go %d x 32 frames from the bar: it went on by %.4f", d, up);
        NEED(home() && arrived == (d > 0), "let go %d from the bar: not home, or arrived %u times", d, arrived);
    }
    start(VIBE_RUST_CLAWS, 0);           /* the shortest there is: one look */
    press(3000, S | P, 1.0f), press(3001, 0, 0);
    run(3000 + 6000);
    NEED(home() && !arrived && top[LEAN_SHINE] < 0.02f, "a touch of 0.7 ms");
}

static void again(void)                  /* pressed again before it is home; more keys of the same four; all four together */
{
    uint32_t to;
    start(VIBE_BIG_ROOM, 0);
    press(3000, S, 1.0f), press(3900, 0, 0), press(4000, S, 1.0f);
    run(3950);
    NEED(!home(), "it was home already");
    run(4001);
    to = timed.to;
    NEED(to % 384u == 0u && to > mus.now + 95u, "the second press aims at %u, now %u", to, mus.now);
    run(4001 + 3000);
    NEED(arrived == 1, "twice pressed, arrived %u times", arrived);
    NEED(most_cut < 0.06f && most_step < 0.013f, "pressed again: a step of %.3f octaves, %.4f of a knob", most_cut, most_step);
    start(VIBE_BIG_ROOM, 0);             /* further, and less far, while it is held: not a new press */
    press(3000, S, 0.4375f), press(3600, S, 1.0f), press(3900, S, 0.625f);
    run(3001);
    to = timed.to;
    run(3901);
    NEED(timed.to == to, "another key of the four began it again");
    run(3000 + 3500);
    NEED(arrived == 1 && fabsf(timed.level[LEAN_SHINE] - 0.625f) < 0.01f, "how far: %.3f", timed.level[LEAN_SHINE]);
    start(VIBE_RUST_CLAWS, 0);           /* one let go of, the others go on */
    press(3000, 15, 1.0f), press(6000, 15 & ~S, 1.0f), press(7000, 15 & ~P, 1.0f), press(9000, 0, 0);
    run(6900);
    NEED(timed.level[LEAN_WOBBLE] > 0.99f && held_[LEAN_BLOOM] > 0.99f && held_[LEAN_PUMP] > 0.99f && timed.level[LEAN_SHINE] < 0.2f, "each by itself");
    run(9000 + 12000);                   /* (BLOOM takes its time: 0.9 s to a third) */
    NEED(home() && snd_leaning(LEAN_BLOOM) == 0 && snd_leaning(LEAN_PUMP) == 0, "not home after all four");
}

static void tempo(void)                  /* it changes on the way: the bar line is where the music has it by then */
{
    static const uint32_t TO[] = {600, 1000, 1239, 2200};
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        start(VIBE_BIG_ROOM, 1240);
        press(2900, S | P, 1.0f);
        run(3300);
        play_ask(CMD_TEMPO, TO[i]);
        run(3500);
        while (!arrived && subs < 20000u) run(subs + 1u);
        NEED(arrived == 1 && bar_sub == swell_sub, "124 to %u on the way: the bar at %u, arrived at %u", TO[i] / 10, bar_sub, swell_sub);
        NEED(most_cut < 0.08f, "124 to %u: a step of %.3f octaves", TO[i] / 10, most_cut);
        NEED(timed.is[LEAN_WOBBLE] == T_ON, "124 to %u: PULSE was let go of", TO[i] / 10);
    }
}

/* clocks from outside, read once in a block of 256, as they are */
static uint32_t rs = 1;
static double clock_at;
static void block(double bpm, double jitter)             /* bpm 0: none comes in */
{
    uint32_t i;
    double per = bpm > 0 ? 44100 * 60 / bpm / 24 : 0;
    clock_at += 256;
    while (bpm > 0 && clock_at >= per) {
        rs = rs * 1664525u + 1013904223u;
        clock_at -= per + ((rs >> 8) / 16777216.0 - 0.5) * jitter * 88.2;           /* (jitter: ms, either way) */
        play_led(0xF8, 0);
    }
    for (i = 0; i < 256u / SND_SUB; i++) {               /* (as play_render goes through it, but looked at every 32: the clock's count is a block's) */
        uint32_t was = play_block;
        if (i) led_quiet -= led_quiet != 0;
        play_render(lr, SND_SUB, 1.0f);
        if (i) play_block = was;
        look_();
    }
}
static void clocks(void)
{
    uint32_t i, k, tried = 0;
    for (k = 0; k < 12u; k++) {          /* led, with jitter, the gestures pressed at any time; then the clock's gone, and we go on alone */
        uint32_t at;
        start(VIBE_BIG_ROOM, 1240);
        clock_at = 0, rs = k + 1u;
        play_led(0xFA, 0);
        for (i = 0; i < 900u; i++) block(118, 4);
        NEED(led, "nobody leads");
        at = subs + 1u + k * 97u;
        press(at, S | P, 1.0f);
        most_cut = 0;
        for (i = 0; i < 12u + (k < 6u ? 0u : 500u); i++) block(118, 4);           /* half of them: it goes in the middle of a swell */
        for (i = 0; i < 700u; i++) block(k < 6u ? 0 : 118, 4);
        NEED(arrived == 1 && timed.is[LEAN_SHINE] == T_ON && timed.is[LEAN_WOBBLE] == T_ON, "clock %u: arrived %u, held %u %u", k, arrived, timed.is[1], timed.is[0]);
        NEED(timed.to % 384u == 0u, "clock %u: not a bar", k);
        NEED(most_cut < 0.08f, "clock %u: a step of %.3f octaves", k, most_cut);
        NEED(k >= 6u || !led, "still led");
        tried++;
    }
    start(VIBE_BIG_ROOM, 1240);          /* another one takes over, at another tempo */
    clock_at = 0;
    press(4000, S | P, 1.0f);
    for (i = 0; i < 1600u; i++) block(i < 520u ? 0 : 90, 2);
    NEED(led && play_bpm10 > 880u && play_bpm10 < 920u && arrived == 1 && timed.is[0] == T_ON, "handed over: %u, arrived %u", play_bpm10, arrived);
    /* its Start takes us to the top: that bar line isn't coming, and nothing comes of it. Pressed again, it goes */
    start(VIBE_BIG_ROOM, 1240);
    clock_at = 0;
    for (i = 0; i < 700u; i++) block(124, 0);
    press(subs + 1u, S | P, 1.0f);
    for (i = 0; i < 60u; i++) block(124, 0);
    NEED(timed.is[1] == T_ON && !arrived, "it should be on its way");
    most_cut = 0;
    play_led(0xFA, 0);
    for (i = 0; i < 1200u; i++) block(124, 0);
    NEED(!arrived && home() && timed.is[0] == T_DEAD && timed.is[1] == T_DEAD, "Start in the middle: arrived %u", arrived);
    NEED(most_cut < 0.06f, "Start in the middle: a step of %.3f octaves", most_cut);
    press(subs + 1u, 0, 0), press(subs + 20u, S, 1.0f);
    for (i = 0; i < 1000u; i++) block(124, 0);
    NEED(arrived == 1, "pressed again after Start: arrived %u", arrived);
    /* Stop, the key still down; Continue: it stays let go of */
    play_led(0xFC, 0);
    for (i = 0; i < 700u; i++) block(0, 0);
    NEED(home(), "stopped, and not home");
    play_led(0xFB, 0);
    for (i = 0; i < 900u; i++) block(124, 0);
    NEED(home() && arrived == 1, "Continue: it came back by itself");
    printf("  clocks from outside: %u presses with 4 ms of jitter, half with the clock lost on the way; one taking over; Start, Stop, Continue\n", tried);
}

static void stopped(void)                /* our own PLAY; pressed with nothing playing */
{
    start(VIBE_3AM, 0);
    press(3000, S | P, 1.0f);
    run(3300);
    play_ask(CMD_PLAY, 0);
    run(9000);
    NEED(home() && !arrived, "PLAY: not home");
    play_ask(CMD_PLAY, 1);
    run(14000);
    NEED(home() && !arrived, "PLAY again: it went off by itself");
    press(14001, 0, 0);
    run(14100);
    play_ask(CMD_PLAY, 0);
    run(14200);
    press(14300, S | P, 1.0f);
    run(15000);
    play_ask(CMD_PLAY, 1);
    run(20000);
    NEED(home() && !arrived, "pressed while it was quiet, it went off later");
}

static void another(void)                /* a box, undo, another vibe: app.c lets go of everything first (lean_drop), and then it's another creation */
{
    creation_t c;
    memset(&c, 0, sizeof c);
    start(VIBE_BIG_ROOM, 0);
    press(3000, S | P, 1.0f);
    run(3500);
    snd_lean(LEAN_SHINE, 0), snd_lean(LEAN_WOBBLE, 0);
    creation_fresh(&c, VIBE_RAINY_WINDOW);
    c.vibe = VIBE_RAINY_WINDOW, c.bpm10 = 700, c.key = 10, c.ph.seed = 9, c.ph.song = 1;
    memcpy(c.p, profile(VIBE_RAINY_WINDOW)->p, NPARAM);
    play_become(&c, 0);
    run(14000);
    NEED(home() && !arrived, "another creation in the middle of it");
    snd_silence();                       /* (panic) */
    NEED(home() && timed.is[0] == T_DEAD, "silence");
}

static void switched(void)               /* FX, in the middle of one, either way: what is there goes home without a step, and what is pressed next is the other kind */
{
    int on;
    for (on = 0; on < 2; on++) {
        start(VIBE_BIG_ROOM, 0);
        snd_timed(on ? 0 : SND_TIMED);
        press(3000, S | P, 1.0f), press(4200, 0, 0), press(4210, S, 1.0f), press(9000, 0, 0);
        run(4200);
        NEED(on ? lean_[LEAN_SHINE] > 0.9f && home() : timed.level[LEAN_SHINE] > 0.2f && lean_[LEAN_SHINE] == 0.0f, "switched: the first is not what it should be");
        run(4205);
        snd_timed(on ? SND_TIMED : 0);
        run(8900);
        NEED(on ? arrived == 1 && lean_[LEAN_SHINE] == 0.0f : home() && lean_[LEAN_SHINE] > 0.99f && !arrived, "switched: the second is not what it should be");
        NEED(most_cut < 0.06f && most_step < 0.013f, "switched: a step of %.3f octaves, %.4f of a knob", most_cut, most_step);
        run(18000);
        NEED(home() && lean_[LEAN_SHINE] == 0.0f && lean_[LEAN_WOBBLE] == 0.0f, "switched, and not home");
    }
}

static double loud(uint32_t from, uint32_t to, double *peak)
{
    double e = 0;
    uint32_t i, n = 0;
    run(from);
    while (subs < to) {
        run(subs + 1u);
        for (i = 0; i < 2u * SND_SUB; i++) {
            double x = lr[i] / 8388608.0;
            e += x * x, n++, *peak = fmax(*peak, fabs(x));
        }
    }
    return 10 * log10(e / n + 1e-12);
}
static void everywhere(uint32_t v)             /* every place, one, the other, both, and all four: a knob turned meanwhile, never too loud, never a jump, back to the very numbers */
{
    static const uint32_t KEYS[] = {P, S, P | S, 15};
    static const char *const SAYS[] = {"PULSE", "SWELL", "both", "all four"};
    uint32_t k, i;
    {
        float end[NPARAM], cut, knobs[NPARAM], step0;
        double p0 = 0, l0, h0;
        music_t mus0;
        start(v, 0);
        l0 = loud(6000, 14000, &p0);
        snd_set(P_BRIGHT, 0.62f), snd_set(P_ECHO, 0.41f);
        run(26000);
        memcpy(end, eff, sizeof end), memcpy(knobs, (const void *)want, sizeof knobs);
        cut = cutoff_oct, mus0 = mus, step0 = most_step;
        for (k = 0; k < 4u; k++) {
            double peak = 0;
            const char *bad = 0;
            start(v, 0);
            press(6000, KEYS[k], 1.0f), press(16000, 0, 0);
            h0 = loud(6000, 14000, &peak);
            snd_set(P_BRIGHT, 0.62f), snd_set(P_ECHO, 0.41f);
            run(26000);
            for (i = 0; i < NPARAM; i++)
                if (KEYS[k] == S && i != P_SQUELCH && i != P_ECHO && i != P_ROOMY && eff[i] != end[i]) bad = "it moved another knob";
            if (peak > 0.99) bad = "too loud";
            else if (h0 - l0 > 4.5 || h0 - l0 < -9) bad = "a leap in how loud it is";
            else if (most_step > step0 + 0.012f || most_cut > 0.08f) bad = "a jump";
            else if (memcmp(eff, end, sizeof end) || cutoff_oct != cut) bad = "it did not come back to where the knobs are";
            else if (memcmp((const void *)want, knobs, sizeof knobs)) bad = "it wrote in a knob";
            else if (memcmp(&mus, &mus0, sizeof mus)) bad = "the music noticed";
            else if (rescued) bad = "a sum went wrong";
            printf("  %-20s %-8s peak %.2f, held %+5.1f dB, step %.3f octaves, %.4f of a knob%s%s\n", VIBES[v].name, SAYS[k], peak, h0 - l0, most_cut, most_step, bad ? "  FAIL: " : "", bad ? bad : "");
            fails += bad != 0;
        }
    }
}

static int upward(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static void cost(void)
{
    static const struct { const char *name; uint32_t mask, keys; } WAY[] = {{"nothing held, as released", 0, 0}, {"nothing held, in time", P | S, 0}, {"WOBBLE", 0, P}, {"PULSE", P | S, P}, {"SHINE", 0, S}, {"SWELL", P | S, S},
        {"all four, as released", 0, 15}, {"all four, two in time", P | S, 15}};
    static const uint32_t AT[] = {VIBE_BIG_ROOM, VIBE_RUST_CLAWS, VIBE_3AM};
    static double t[8][1500];
    uint32_t v, w, r, b, i;
    for (v = 0; v < 3u; v++) {
        for (w = 0; w < 8u; w++) for (b = 0; b < 1500u; b++) t[w][b] = 1e9;
        for (r = 0; r < 9u; r++)
            for (w = 0; w < 8u; w++) {
                nhands = 0;
                tune_up(AT[v], 0);
                mus.zoom = 95;
                snd_timed(WAY[w].mask);
                for (b = 0; b < 1700u; b++) {
                    struct timespec x, y;
                    double d;
                    if (b == 200u) for (i = 0; i < NLEANS; i++) snd_lean(i, WAY[w].keys >> i & 1u ? 1.0f : 0.0f);
                    clock_gettime(CLOCK_MONOTONIC, &x);
                    play_render(lr, 256, 1.0f);
                    clock_gettime(CLOCK_MONOTONIC, &y);
                    d = (double)(y.tv_sec - x.tv_sec) * 1e6 + (double)(y.tv_nsec - x.tv_nsec) / 1e3;
                    if (b >= 200u && d < t[w][b - 200u]) t[w][b - 200u] = d;
                }
            }
        for (w = 0; w < 8u; w++) {
            qsort(t[w], 1500, sizeof(double), upward);
            printf("  %-20s %-28s median %5.1f us, 99th %5.1f, most %5.1f\n", VIBES[AT[v]].name, WAY[w].name, t[w][750], t[w][1485], t[w][1499]);
        }
    }
    printf("  timed.h's own memory: %u bytes, fixed\n", (unsigned)sizeof timed);
}
#endif

int main(int argc, char **argv)
{
    if (argc > 4 && !strcmp(argv[1], "sum")) {
        uint32_t b, i, keys = (uint32_t)atoi(argv[3]);
        tune_up((uint32_t)atoi(argv[2]), 0);
#ifndef RELEASED
        nhands = 0;
        snd_timed((uint32_t)atoi(argv[4]));
#endif
        for (b = 0; b < 6900u; b++) {
            if (b == 1200u || b == 2600u || b == 3000u || b == 4100u)
                for (i = 0; i < NLEANS; i++)
                    snd_lean(i, (b == 1200u || b == 3000u) && keys >> i & 1u ? b == 1200u ? 1.0f : 0.625f : 0.0f);
            play_render(lr, 256, 1.0f);
            for (i = 0; i < 512u; i++)
                add((uint32_t)lr[i]);
        }
        printf("%016llx\n", (unsigned long long)sum);
        return 0;
    }
#ifndef RELEASED
    if (argc > 5 && !strcmp(argv[1], "trace")) {         /* VIBE KEYS MASK BEAT: pressed at that beat of bar 5, held for eight: where the filter and the echo are put */
        uint32_t beat = (uint32_t)(atof(argv[5]) * 100), keys = (uint32_t)atoi(argv[3]);
        double at;
        start((uint32_t)atoi(argv[2]), 0);
        snd_timed((uint32_t)atoi(argv[4]));
        while ((at = ((double)mus.now - 1 + play_frac / 65536.0) / 96.0 - 16) < 12.0) {
            run(subs + 1u);
            if (keys && at >= beat / 100.0)
                press(subs, keys, 1.0f), press(subs + (uint32_t)(8 * 600.0 / play_bpm10 * 44100 / SND_SUB), 0, 0), keys = 0;
            if (at >= -1 && subs % 8u == 0u)
                printf("%.4f %.4f %.4f\n", at, cutoff_oct, eff[P_ECHO]);
        }
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "cost")) {
        cost();
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "bar")) on_the_bar((uint32_t)atoi(argv[2]) % 8u);
    else if (argc > 2 && !strcmp(argv[1], "place")) everywhere((uint32_t)atoi(argv[2]) % NVIBES);
    else if (argc > 1 && !strcmp(argv[1], "beat")) on_the_beat();
    else if (argc > 1 && !strcmp(argv[1], "let_go")) let_go();
    else if (argc > 1 && !strcmp(argv[1], "rest")) again(), tempo(), clocks(), stopped(), another(), switched();
    else return 2;
    if (fails)
        printf("%s: %d things wrong\n", argv[1], fails);
    return fails != 0;
#endif
    return 2;
}

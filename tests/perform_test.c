/* SPDX-License-Identifier: GPL-3.0-only */
/* The room and the ending (app/music/perform.h, an experiment: -DTRIAL_PERFORM=1), with the real play.h and sound.c, and a pretend computer that writes down every MIDI
 * message and when. tests/perform_test.py builds it and runs its parts side by side. What it holds them to is docs/little-performance/CONTRACT.md.
 *   perform_test place VIBE(0..8)   the phrase underneath is never touched; who waits, and who never does; back on a bar line; the ending, its notes, its order and its length
 *   perform_test rest               PLAY, clocks, a new tune, a slow or absent computer, the drop, CHOP and SNAG held through it all, the two controllers
 *   perform_test cost               what it takes: bytes, and a tick on this computer */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sound/sound.c"
#include "play.h"
#if !TRIAL_PERFORM
#error "an experiment's test: -DTRIAL_PERFORM=1"
#endif

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }

static int fails;
static const char *doing = "";
#define NEED(ok, ...) do { if (!(ok) && fails++ < 40) { printf("FAIL %s: ", doing); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* the computer at the other end: how much it has room for, how fast it reads, and everything it was told */
typedef struct { uint32_t tick, step; uint8_t st, a, b; } told_t;
#define TOLD 60000u
static told_t told[TOLD];
static uint32_t ntold, space = 64, links = 1, reads = 64, waiting;
static int on[4][128];
static long twice, stray;
uint32_t plat_midi_out_link(void) { return links; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return space > waiting ? space - waiting : 0u; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    uint32_t st = p >> 8 & 0xFFu, a = p >> 16 & 0x7Fu, b = p >> 24 & 0x7Fu, ch = st & 3u;
    (void)to;
    waiting++;
    if (st >> 4 == 9u && b)
        twice += on[ch][a]++ != 0;
    else if (st >> 4 == 8u || st >> 4 == 9u)
        stray += on[ch][a] ? (on[ch][a] = 0) : 1;
    else if (st >> 4 == 0xBu && a == 123u)
        memset(on[ch], 0, sizeof on[ch]);
    if (st != 0xF8u && ntold < TOLD)
        told[ntold++] = (told_t){mus.now, mus.step, (uint8_t)st, (uint8_t)a, (uint8_t)b};
}
static uint32_t held_on(void)            /* notes the computer still has on */
{
    uint32_t c, n, k = 0;
    for (c = 0; c < 4u; c++)
        for (n = 0; n < 128u; n++)
            k += on[c][n] != 0;
    return k;
}
static uint32_t count(uint32_t st, uint32_t from)        /* how many of that it was told, from there on */
{
    uint32_t i, n = 0;
    for (i = from; i < ntold; i++)
        n += told[i].st == st || (st < 0xF0u && (told[i].st & 0xF0u) == st && (st != 0x90u || told[i].b));
    return n;
}
static uint32_t ons_of(uint32_t ch, uint32_t from)
{
    uint32_t i, n = 0;
    for (i = from; i < ntold; i++)
        n += told[i].st == (0x90u | ch) && told[i].b;
    return n;
}

static int32_t lr[2 * SND_SUB];
static double loudest;
static void sub(void)
{
    uint32_t i;
    play_render(lr, SND_SUB, 1.0f);
    waiting = waiting > reads ? waiting - reads : 0u;
    for (i = 0; i < 2u * SND_SUB; i++) {
        double x = fabs(lr[i] / 8388608.0);
        loudest = x > loudest ? x : loudest;
        NEED(x == x, "not a number in the sound");
    }
}
static void until_step(uint32_t s) { uint32_t n = 0; while (mus.playing && (int32_t)(mus.step - s) < 0 && n++ < 400000u) sub(); }
static void for_subs(uint32_t n) { while (n--) sub(); }
static void ask(uint32_t what, uint32_t v) { play_ask(what, v); }

static void tune_up(uint32_t vibe, uint32_t seed, uint32_t song, uint32_t bed)
{
    creation_t c;
    uint32_t i;
    play_init(seed, vibe);
    memset(&c, 0, sizeof c);
    c.ph.seed = seed;
    creation_fresh(&c, vibe);
    c.vibe = (uint8_t)vibe;
    c.zoom = profile(vibe)->zoom, c.bpm10 = 2000, c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
    memcpy(c.p, profile(vibe)->p, NPARAM);
    c.ph.song = (uint8_t)song;
    c.ph.bed = (uint8_t)bed;
    play_become(&c, 0);
    play_cmds();
    if (!song)
        music_song(&mus, 0);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)profile(vibe)->p[i] / 100.0f);
    music_top(&mus);
    ntold = 0, waiting = 0, space = 64, reads = 64, links = 1, twice = stray = 0;
    memset(on, 0, sizeof on);
}

static uint32_t rs;
static uint32_t dice(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 3) % n; }

/* ------------------------------------------------------------- a place --- */
#define BARS 40u
static phrase_t plain[BARS * 16u + 1u];  /* the phrase as it is when each step has just been thought of, with nobody's hand on anything */

static void untouched(uint32_t vibe, uint32_t seed)      /* whatever the room does, and however often, the phrase underneath is the one it would have been */
{
    uint32_t s, diff = 0;
    tune_up(vibe, seed, 0, 0);
    for (s = 1; s <= BARS * 16u; s++) {
        until_step(s);
        plain[s] = mus.ph;
    }
    tune_up(vibe, seed, 0, 0);
    rs = seed * 2654435761u | 1u;
    for (s = 1; s <= BARS * 16u; s++) {
        until_step(s);
        diff += memcmp(&plain[s], &mus.ph, sizeof(phrase_t)) != 0;
        if (dice(7) == 0u)
            ask(CMD_ROOM, dice(5));
    }
    NEED(!diff, "vibe %u seed %u: the phrase differs at %u steps of %u with the room going on and off", (unsigned)vibe, (unsigned)seed, (unsigned)diff, (unsigned)(BARS * 16u));
    NEED(!twice && !stray, "vibe %u: a note twice (%ld) or let go of unasked (%ld)", (unsigned)vibe, twice, stray);
}

static const uint8_t CH_OF[NWHO] = {0, 1, 2, 3};          /* play.h: Pancake and yarn, Zed, G, Mr. Pickles */

static void waits(uint32_t vibe, uint32_t seed)          /* who waits at each depth, who never does, and that they let go at once */
{
    uint32_t d, who, from, bed;
    for (d = 1; d <= 4u; d++) {
        uint32_t want = d < 3u ? d : 3u, got = 0, tune;
        tune_up(vibe, seed, 0, 0);
        tune = mus.led ? WHO_G : WHO_PANCAKE;
        until_step(70);
        ask(CMD_ROOM, d);
        for_subs(3);
        NEED(mus.perf.room == ROOM_ON && mus.perf.depth == d, "vibe %u depth %u: the room is not on", (unsigned)vibe, (unsigned)d);
        for (who = 0; who < NWHO; who++)
            got += mus.perf.rest >> who & 1u;
        NEED(got == want && !(mus.perf.rest >> tune & 1u), "vibe %u depth %u: %u wait, not %u, or the tune does", (unsigned)vibe, (unsigned)d, (unsigned)got, (unsigned)want);
        for (who = 0, from = ntold; who < 128u; who++)
            NEED(!(mus.perf.rest >> WHO_PICKLES & 1u) || !on[3][who], "vibe %u depth %u: Mr. Pickles waits and still holds note %u", (unsigned)vibe, (unsigned)d, (unsigned)who);
        for (who = 0; who < 128u; who++)
            NEED(!(mus.perf.rest >> WHO_G & 1u) || mus.led || !on[2][who], "vibe %u depth %u: G waits and still holds note %u", (unsigned)vibe, (unsigned)d, (unsigned)who);
        until_step(72 + 8 * 16);
        for (who = 0; who < NWHO; who++)
            if (mus.perf.rest >> who & 1u)
                NEED(!ons_of(CH_OF[who], from), "vibe %u depth %u: %u waits and played %u notes", (unsigned)vibe, (unsigned)d, (unsigned)who, (unsigned)ons_of(CH_OF[who], from));
        NEED(ons_of(CH_OF[tune], from) > 0u, "vibe %u depth %u: eight bars of room without a note of the tune", (unsigned)vibe, (unsigned)d);
    }
    /* somebody in bed is never woken by it, and is not counted among those it sends away; called up by hand meanwhile, they play */
    for (bed = 1; bed < 15u; bed++) {
        uint32_t left = 0;
        tune_up(vibe, seed, 0, bed);
        until_step(40);
        ask(CMD_ROOM, 3);
        from = ntold;
        until_step(40 + 6 * 16);
        NEED(!(mus.perf.rest & bed), "vibe %u bed %u: the room sent away somebody who is in bed", (unsigned)vibe, (unsigned)bed);
        for (who = 0; who < NWHO; who++) {
            NEED(!(bed >> who & 1u) || !ons_of(CH_OF[who], from) || who == WHO_PANCAKE, "vibe %u bed %u: %u is in bed and played", (unsigned)vibe, (unsigned)bed, (unsigned)who);
            left += music_plays(&mus, who);
        }
        NEED(left > 0u && count(0x90u, from) > 0u, "vibe %u bed %u: the room left nobody playing", (unsigned)vibe, (unsigned)bed);
        ask(CMD_ROOM, 0);
        until_step(40 + 9 * 16);
        NEED(mus.bed == bed && mus.perf.room == ROOM_OFF, "vibe %u bed %u: back, and the beds are %u", (unsigned)vibe, (unsigned)bed, (unsigned)mus.bed);
    }
    tune_up(vibe, seed, 0, 0);
    until_step(40);
    ask(CMD_ROOM, 3);
    for_subs(3);
    for (who = 0; who < NWHO && !(mus.perf.rest >> who & 1u); who++)
        ;
    ask(CMD_CALL, who);                  /* to bed, by hand, while the room has them waiting .. */
    ask(CMD_CALL, who);                  /* .. and up again: a key that was pressed is not overruled */
    from = ntold;
    until_step(40 + 8 * 16);
    NEED(music_plays(&mus, who) && mus.perf.room == ROOM_ON && ons_of(CH_OF[who], from) > 0u, "vibe %u: %u was called up by hand in the room and is still waiting", (unsigned)vibe, (unsigned)who);
}

static void back(uint32_t vibe, uint32_t seed)           /* asked back: on a bar line, a beat away or more, and not before; asked again before that: it stays */
{
    uint32_t at, who, i;
    for (at = 64; at < 64u + 16u; at += 3u) {
        uint32_t line = (at / 16u + 1u) * 16u, from, rest;
        line += line - at < 4u ? 16u : 0u;
        tune_up(vibe, seed, 0, 0);
        until_step(30);
        ask(CMD_ROOM, 3);
        until_step(at);
        rest = mus.perf.rest;
        ask(CMD_ROOM, 0);
        from = ntold;
        for_subs(2);
        NEED(mus.perf.room == ROOM_BACK && mus.perf.back == line, "vibe %u: asked back at step %u, it aims at %u and not %u", (unsigned)vibe, (unsigned)at, (unsigned)mus.perf.back, (unsigned)line);
        until_step(line + 33);
        NEED(mus.perf.room == ROOM_OFF && !mus.perf.rest, "vibe %u: the bar line has passed and the room is still there", (unsigned)vibe);
        for (i = from; i < ntold; i++)
            for (who = 0; who < NWHO; who++)
                if ((rest >> who & 1u) && told[i].st == (0x90u | CH_OF[who]) && told[i].b)
                    NEED((int32_t)(told[i].tick - (line * MUS_TICKS - 6u)) >= 0, "vibe %u: %u was back %d ticks before the bar line", (unsigned)vibe, (unsigned)who, (int)(line * MUS_TICKS - told[i].tick));
        for (who = 0; who < NWHO; who++)
            if (rest >> who & 1u)
                NEED(ons_of(CH_OF[who], from) > 0u || who == WHO_ZED, "vibe %u: %u waited, and two bars after the bar line has still not played", (unsigned)vibe, (unsigned)who);
    }
    tune_up(vibe, seed, 0, 0);
    until_step(30);
    ask(CMD_ROOM, 2);
    until_step(70);
    ask(CMD_ROOM, 0);
    until_step(74);
    ask(CMD_ROOM, 2);                    /* never mind */
    until_step(140);
    NEED(mus.perf.room == ROOM_ON, "vibe %u: asked back, then asked to stay, and it left", (unsigned)vibe);
}

static void ending(uint32_t vibe, uint32_t seed, uint32_t at, uint32_t deep)     /* one ending, all of it */
{
    uint32_t line = (at / 16u + 1u) * 16u, from, i, stops = 0, last_off = 0, first_on = 0, finals = 0, root, n = 0, rest, third, fifth;
    static const uint8_t THIRD[NMOODS] = {3, 3, 3, 4, 4}, FIFTH = 7;
    phrase_t there;
    line += line - at < 4u ? 16u : 0u;
    tune_up(vibe, seed, 0, 0);
    until_step(line);
    there = mus.ph;                      /* as it is when the step before that bar line has been thought of */
    until_step(line + 64u);
    memcpy(&plain[0], &mus.ph, sizeof(phrase_t));
    tune_up(vibe, seed, 0, 0);
    until_step(20);
    if (deep)
        ask(CMD_ROOM, deep);
    until_step(at);
    rest = mus.perf.rest;
    ask(CMD_END, 1);
    for_subs(2);
    NEED(mus.perf.end == END_ARMED && mus.perf.end_step == line, "vibe %u: asked to end at step %u, it aims at %u and not %u", (unsigned)vibe, (unsigned)at, (unsigned)mus.perf.end_step, (unsigned)line);
    from = ntold;
    while (mus.playing && n++ < 400000u)
        sub();
    for_subs(40);
    NEED(!mus.playing && mus.perf.end == END_NO && mus.perf.room == ROOM_OFF, "vibe %u: it has not ended", (unsigned)vibe);
    NEED(mus.step == line && mus.now == line * MUS_TICKS, "vibe %u: stopped at step %u tick %u, not on the bar line %u", (unsigned)vibe, (unsigned)mus.step, (unsigned)mus.now, (unsigned)line);
    NEED(!memcmp(&there, &mus.ph, sizeof there) || deep, "vibe %u: the phrase is not as it was before the last bar line", (unsigned)vibe);
    NEED(!held_on(), "vibe %u: %u notes are still on after the end", (unsigned)vibe, (unsigned)held_on());
    root = mus.root, third = THIRD[mus.mood], fifth = FIFTH;
    for (i = from; i < ntold; i++) {
        const told_t *t = &told[i];
        uint32_t ch = t->st & 15u, pc = (t->a + 120u - root) % 12u;
        if (t->st == 0xFCu) {
            stops++;
            NEED(i + 1u == ntold || told[i + 1u].st >= 0xF0u, "vibe %u: something was sent after the Stop", (unsigned)vibe);
        }
        if ((t->st & 0xF0u) == 0x80u) {
            last_off = i;
            NEED(!stops, "vibe %u: a note was let go after the Stop", (unsigned)vibe);
        }
        if ((t->st & 0xF0u) != 0x90u || !t->b || (int32_t)(t->tick - (line * MUS_TICKS - 1u)) < 0)
            continue;
        if (!first_on)
            first_on = i;
        finals++;
        NEED(!stops, "vibe %u: a note after the Stop", (unsigned)vibe);
        NEED(ch == 3u ? pc == 0u || pc == third || pc == fifth : pc == 0u, "vibe %u: the ending has note %u on channel %u, %u above the key: that is not home", (unsigned)vibe, (unsigned)t->a, (unsigned)ch + 1u, (unsigned)pc);
        NEED(!(rest >> ch & 1u), "vibe %u: %u was waiting for the room and is in the ending", (unsigned)vibe, (unsigned)ch);
        NEED(t->tick - line * MUS_TICKS <= 32u * MUS_TICKS, "vibe %u: a note %u ticks after the last bar line", (unsigned)vibe, (unsigned)(t->tick - line * MUS_TICKS));
    }
    NEED(stops == 1u && finals >= 1u && last_off > first_on, "vibe %u: %u Stops, %u last notes", (unsigned)vibe, (unsigned)stops, (unsigned)finals);
    NEED(play_said == 3u, "vibe %u: nobody was told that it ended", (unsigned)vibe);
    /* and again: from that bar line, and the tune is the tune */
    from = ntold;
    ask(CMD_PLAY, 1);
    for_subs(12);                        /* (a tick is four or five of these at this tempo: the Start goes with the first one, which is the bar line it stopped on) */
    NEED(count(0xFAu, from) == 1u, "vibe %u: PLAY after the end, and %u Starts", (unsigned)vibe, (unsigned)count(0xFAu, from));
    until_step(line + 64u);
    NEED(deep || !memcmp(&plain[0], &mus.ph, sizeof(phrase_t)), "vibe %u: four bars after starting again it is not the tune it would have been", (unsigned)vibe);
    NEED(mus.playing && mus.perf.end == END_NO, "vibe %u: it ended again by itself", (unsigned)vibe);
}

static void place(uint32_t vibe)
{
    uint32_t seed, at;
    doing = VIBES[vibe].name;
    NEED(music_perform_wrong() < 0, "perform.h: row %d makes no sense", (int)music_perform_wrong());
    for (seed = 31; seed < 34u; seed++)
        untouched(vibe, seed);
    waits(vibe, 41);
    back(vibe, 43);
    for (at = 48; at < 64u; at++)
        ending(vibe, 47 + at % 3u, at, at % 5u == 0u ? 3u : at % 7u == 0u ? 1u : 0u);
    printf("%s: the phrase untouched; who waits and who never does; back on the bar line; sixteen endings, on home, every note let go before the one Stop, loudest %.2f\n", VIBES[vibe].name, loudest);
}

/* ---------------------------------------------------------------- the rest --- */
static void stopped_clean(const char *what, uint32_t from)
{
    for_subs(60);
    NEED(!mus.playing, "%s: still playing", what);
    NEED(mus.perf.end == END_NO && mus.perf.room == ROOM_OFF && !mus.perf.rest, "%s: something of it is left", what);
    NEED(!held_on(), "%s: %u notes still on", what, (unsigned)held_on());
    NEED(mus.now == mus.step * MUS_TICKS || mus.now - mus.step * MUS_TICKS < 2u * MUS_TICKS || mus.step * MUS_TICKS - mus.now <= MUS_TICKS + MUS_AHEAD, "%s: time is %d ticks from the music", what, (int)(mus.now - mus.step * MUS_TICKS));
    (void)from;
}

static void the_rest(void)
{
    uint32_t from, i, n, before;
    doing = "the rest";
    /* PLAY never waits: armed, and while the last notes ring */
    tune_up(0, 5, 1, 0);
    until_step(50);
    ask(CMD_END, 1);
    for_subs(2);
    from = ntold;
    ask(CMD_PLAY, 0);
    sub();
    NEED(!mus.playing && !held_on(), "PLAY with an ending armed: it plays on");
    sub();                               /* (the Stop goes out at the top of the next block, as it always has) */
    NEED(!mus.playing && count(0xFCu, from) == 1u, "PLAY with an ending armed did not stop at once");
    stopped_clean("PLAY, armed", from);
    ask(CMD_PLAY, 1);
    sub();
    until_step(200);
    NEED(mus.playing, "started again after that, and it ended by itself later");
    ask(CMD_END, 1);
    n = 0;
    while (mus.perf.end != END_RINGS && n++ < 100000u)
        sub();
    for (n = 0; !held_on() && n < 60u; n++)          /* (it was thought of a quarter of a step early: the notes come on the line) */
        sub();
    NEED(held_on() > 0u, "the last notes are not on");
    from = ntold;
    ask(CMD_PLAY, 0);
    for_subs(2);
    NEED(!held_on() && count(0xFCu, from) == 1u && !count(0x90u, from), "PLAY while the last notes ring: %u still on", (unsigned)held_on());
    stopped_clean("PLAY, ringing", from);
    from = ntold;
    for_subs(3000);
    NEED(!count(0x90u, from) && !count(0xFCu, from) && !count(0xFAu, from), "something was sent while it was stopped");
    /* never mind */
    ask(CMD_PLAY, 1);
    sub();
    until_step(mus.step + 20u);
    ask(CMD_END, 1);
    for_subs(2);
    ask(CMD_END, 0);
    until_step(mus.step + 60u);
    NEED(mus.playing && mus.perf.end == END_NO, "an ending that was called off happened");
    /* a new tune, while armed and while it rings: no ending, and no heap of notes to catch up with */
    for (i = 0; i < 2u; i++) {
        creation_t c;
        tune_up(3, 9, 0, 0);
        until_step(40);
        ask(CMD_ROOM, 2);
        ask(CMD_END, 1);
        n = 0;
        while (i && mus.perf.end != END_RINGS && n++ < 100000u)
            sub();
        for_subs(2);
        memset(&c, 0, sizeof c);
        c.ph.seed = 77;
        creation_fresh(&c, 4);
        c.vibe = 4, c.zoom = 50, c.bpm10 = 2000;
        memcpy(c.p, profile(4)->p, NPARAM);
        c.ph.song = 1;
        play_become(&c, 0);
        from = ntold;
        for_subs(4);
        NEED(mus.perf.end == END_NO && mus.perf.room == ROOM_OFF && mus.playing, "a new tune came and the %s is still there", i ? "ringing" : "armed ending");
        NEED((int32_t)(mus.step * MUS_TICKS - mus.now) >= 0 && mus.step * MUS_TICKS - mus.now <= MUS_TICKS + MUS_AHEAD, "a new tune came: the music is %d ticks from time", (int)(mus.step * MUS_TICKS - mus.now));
        until_step(mus.step + 70u);
        NEED(mus.playing && count(0x90u, from) > 4u && count(0x90u, from) < 400u, "after the new tune: %u notes in four bars", (unsigned)count(0x90u, from));
    }
    /* a clock from outside: it ends, and sends no Stop; its Stop ends it at once; its Start begins again */
    tune_up(2, 11, 0, 0);
    for (i = 0; i < 3000u; i++) {
        if (i % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
        if (i == 1500u)
            ask(CMD_END, 1);
    }
    NEED(led, "no clock was followed");
    n = 0;
    from = ntold;
    while (mus.playing && n++ < 40000u) {
        if (n % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
    }
    for (i = 0; i < 200u; i++) {
        if (i % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
    }
    NEED(!mus.playing && !count(0xFCu, 0) && !held_on(), "following a clock: it %s, %u Stops sent", mus.playing ? "did not end" : "ended", (unsigned)count(0xFCu, 0));
    play_led(0xFAu, PORT_USB);
    for (i = 0; i < 900u; i++) {
        if (i % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
    }
    NEED(mus.playing && mus.perf.end == END_NO, "its Start did not begin again");
    ask(CMD_ROOM, 3);
    ask(CMD_END, 1);
    n = 0;
    while (mus.perf.end != END_RINGS && n++ < 40000u) {
        if (n % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
    }
    play_led(0xFCu, PORT_USB);
    sub();
    NEED(!mus.playing && !held_on() && mus.perf.end == END_NO, "its Stop while the last notes ring");
    play_led(0xFAu, PORT_USB);
    for (i = 0; i < 400u; i++) {
        if (i % 9u == 0u)
            play_led(0xF8u, PORT_USB);
        sub();
    }
    NEED(mus.playing && mus.perf.end == END_NO && mus.perf.room == ROOM_OFF, "after its Stop and Start something of the ending is left");
    /* the clock stops coming while it is armed: on our own, and it still ends */
    ask(CMD_END, 1);
    n = 0;
    while (mus.playing && n++ < 60000u)
        sub();
    NEED(!mus.playing, "the clock went away with an ending armed, and it never ended");
    /* the tempo is turned while it is armed and while it rings: the bar line is the bar line */
    tune_up(7, 13, 0, 0);
    until_step(37);
    ask(CMD_END, 1);
    ask(CMD_TEMPO, 700);
    until_step(44);
    ask(CMD_TEMPO, 2200);
    n = 0;
    while (mus.playing && n++ < 400000u)
        sub();
    NEED(!mus.playing && mus.step == 48u, "the tempo was turned, and it stopped at step %u, not 48", (unsigned)mus.step);
    /* a computer that reads slowly, one that has stopped reading, one that is unplugged: it ends all the same, and what it is told is in order */
    for (i = 0; i < 3u; i++) {
        tune_up(0, 17, 0, 0);
        until_step(30);
        if (i == 0u)
            space = 12, reads = 1;
        if (i == 1u)
            reads = 0, space = 16;
        ask(CMD_END, 1);
        until_step(40);
        if (i == 2u)
            links = 2;                   /* (unplugged, and in again) */
        n = 0;
        while (mus.playing && n++ < 400000u)
            sub();
        NEED(!mus.playing && mus.perf.end == END_NO, "a computer that %s: it did not end", i == 0u ? "reads slowly" : i == 1u ? "stopped reading" : "was unplugged");
        reads = 64, space = 64;
        for_subs(400);
        NEED(!held_on(), "a computer that %s: %u notes on after the end", i == 0u ? "reads slowly" : i == 1u ? "stopped reading" : "was unplugged", (unsigned)held_on());
        for (n = 0, before = 0; n < ntold; n++) {
            before |= told[n].st == 0xFCu;
            NEED(!before || told[n].st >= 0xF0u || (told[n].st & 0xF0u) == 0xB0u, "a note message after the Stop");
        }
    }
    /* the drop: his own never begins over the room; REC in the room brings everybody back, and ends it; an ending that lands where he would lands with him */
    tune_up(0, 5, 1, 0);
    n = 0;
    while (mus.charge == CHARGE_NO && n++ < 600000u)
        sub();
    NEED(mus.charge != CHARGE_NO, "the song never dropped by itself (the test is wrong)");
    before = mus.step;
    tune_up(0, 5, 1, 0);
    until_step(before > 40u ? before - 40u : 1u);
    ask(CMD_ROOM, 1);
    until_step(before + 40u);
    NEED(mus.charge == CHARGE_NO && mus.perf.room == ROOM_ON, "the song's own drop began over the room");
    ask(CMD_CHARGE, 0);
    n = 0;
    while (mus.charge != CHARGE_RUN && n++ < 100000u)
        sub();
    NEED(mus.perf.room == ROOM_OFF && !mus.perf.rest, "REC in the room: he is through, and the room is still there");
    tune_up(7, 5, 0, 0);
    until_step(33);
    ask(CMD_CHARGE, 0);
    until_step(50);
    NEED(mus.charge == CHARGE_BUILD, "he is not building (the test is wrong)");
    ask(CMD_END, 1);
    from = ntold;
    n = 0;
    while (mus.playing && n++ < 100000u)
        sub();
    NEED(!mus.playing && mus.step == 64u && mus.charge == CHARGE_NO && count(0x90u, from) > 0u, "an ending where the drop lands: step %u, charge %u", (unsigned)mus.step, (unsigned)mus.charge);
    ask(CMD_PLAY, 1);
    sub();
    until_step(100);
    NEED(mus.charge == CHARGE_NO, "started again, and the drop was still waiting");
    /* hands on the room and the ending as fast as they go, with PLAY in between: it is always in a state that exists, and never a note left on */
    tune_up(4, 23, 1, 0);
    rs = 0x1234567u;
    for (i = 0; i < 6000u; i++) {
        switch (dice(9)) {
        case 0: case 1: ask(CMD_ROOM, dice(5)); break;
        case 2: ask(CMD_END, dice(2)); break;
        case 3: if (dice(6) == 0u) ask(CMD_PLAY, !mus.playing); break;
        case 4: if (dice(5) == 0u) ask(CMD_CALL, dice(4)); break;
        case 5: if (dice(9) == 0u) ask(CMD_CHARGE, 0); break;
        case 6: if (dice(9) == 0u) ask(CMD_CATCH, dice(2)); break;
        case 7: if (dice(4) == 0u) ask(CMD_DROP, dice(16)); break;
        default: break;
        }
        for_subs(1u + dice(40));
        if (!mus.playing && dice(3) == 0u)
            ask(CMD_PLAY, 1);
        NEED(mus.perf.room <= ROOM_BACK && mus.perf.end <= END_RINGS && mus.perf.depth <= 4u && (mus.playing || (mus.perf.room == ROOM_OFF && mus.perf.end == END_NO)), "a state that does not exist: room %u end %u playing %u",
             (unsigned)mus.perf.room, (unsigned)mus.perf.end, (unsigned)mus.playing);
        NEED(music_good(&mus.ph), "the phrase is one that can't be played");
    }
    ask(CMD_PLAY, 0);
    for_subs(200);
    NEED(!held_on() && !twice && !stray, "after six thousand hands: %u notes on, %ld twice, %ld let go of unasked", (unsigned)held_on(), twice, stray);
    /* CHOP and SNAG held through an ending, and on: the sound dies away by itself, is never too loud, and the band is there when it starts again */
    tune_up(0, 29, 0, 0);
    snd_timed(SND_TIMED);
    until_step(40);
    snd_lean(LEAN_BLOOM, 1.0f);
    snd_lean(LEAN_PUMP, 1.0f);
    ask(CMD_ROOM, 2);
    ask(CMD_END, 1);
    loudest = 0;
    n = 0;
    while (mus.playing && n++ < 100000u)
        sub();
    for_subs(SND_SUB * 0u + 44100u * 12u / SND_SUB);
    NEED(loudest < 1.0, "CHOP and SNAG through an ending: as loud as %.2f", loudest);
    loudest = 0;
    for_subs(2000);
    NEED(loudest < 0.01, "twelve seconds after the end, with two keys still held, it is as loud as %.4f", loudest);
    snd_lean(LEAN_BLOOM, 0.0f);
    snd_lean(LEAN_PUMP, 0.0f);
    ask(CMD_PLAY, 1);
    sub();
    loudest = 0;
    until_step(mus.step + 40u);
    NEED(loudest > 0.02 && loudest < 1.0, "started again: as loud as %.3f", loudest);
    snd_timed(0);
    /* the two controllers, and what is not one */
    tune_up(1, 31, 0, 0);
    until_step(20);
    NEED(play_perform(11u | 0xB0u << 8 | CC_ROOM << 16 | 3u << 24) && mus.perf.room == ROOM_ON && mus.perf.depth == 3u, "controller 20 at 3");
    NEED(play_perform(11u | 0xB5u << 8 | CC_ROOM << 16 | 99u << 24) && mus.perf.depth == 4u, "controller 20 at 99, on another channel");
    NEED(play_perform(11u | 0xB0u << 8 | CC_ROOM << 16) && mus.perf.room == ROOM_BACK, "controller 20 at 0");
    NEED(play_perform(11u | 0xB0u << 8 | CC_END << 16 | 127u << 24) && mus.perf.end == END_ARMED, "controller 21 at 127");
    NEED(play_perform(11u | 0xB0u << 8 | CC_END << 16 | 10u << 24) && mus.perf.end == END_NO, "controller 21 at 10");
    NEED(!play_perform(11u | 0xB0u << 8 | 64u << 16 | 127u << 24) && !play_perform(9u | 0x90u << 8 | CC_ROOM << 16 | 100u << 24), "a pedal or a note was taken for one of them");
    printf("the rest: PLAY never waits; a new tune, clocks, the tempo, a slow and an absent computer, the drop, six thousand hands, CHOP and SNAG through an ending, two controllers\n");
}

static void cost(void)
{
    struct timespec a, b;
    double plain_ns, room_ns;
    uint32_t i, k;
    music_t m;
    for (k = 0; k < 2u; k++) {
        music_init(&m, 7);
        m.feel = 7;
        music_seed(&m, 7);
        m.zoom = 100;
        for (i = 0; i < 5000u; i++)
            music_tick(&m), m.nev = 0;
        if (k)
            music_room(&m, 2);
        clock_gettime(CLOCK_MONOTONIC, &a);
        for (i = 0; i < 4000000u; i++) {
            music_tick(&m);
            m.nev = 0;
            if (k && (i & 0x3FFFu) == 0u)
                music_room(&m, m.perf.room == ROOM_ON ? 0u : 2u);
        }
        clock_gettime(CLOCK_MONOTONIC, &b);
        *(k ? &room_ns : &plain_ns) = ((double)(b.tv_sec - a.tv_sec) * 1e9 + (double)(b.tv_nsec - a.tv_nsec)) / 4000000.0;
    }
    printf("perform_t %u bytes, all of it in music_t (%u bytes, of which a phrase_t, which is what a save has, is %u): none in a save\n", (unsigned)sizeof(perform_t), (unsigned)sizeof(music_t), (unsigned)sizeof(phrase_t));
    printf("a tick of the music on this computer, LASER POINTER with ZOOMIES at 100: %.1f ns as it is, %.1f ns with the room going on and off. (This says nothing about an FM-1)\n", plain_ns, room_ns);
}

int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "place"))
        place((uint32_t)atoi(argv[2]) % NVIBES);
    else if (argc > 1 && !strcmp(argv[1], "rest"))
        the_rest();
    else if (argc > 1 && !strcmp(argv[1], "cost"))
        cost();
    else
        return 2;
    if (fails)
        printf("%d FAILED\n", fails);
    return fails != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* Borrow my groove (app/music/groove.h, an experiment: -DTRIAL_GROOVE=1), with the real play.h and sound.c, and a pretend computer that writes down every MIDI message and
 * when, as tests/perform_test.c has it. tests/groove_test.py builds it and runs its parts side by side. What it holds them to is docs/borrow-my-groove/CONTRACT.md.
 *   groove_test place VIBE(0..8)   the phrase underneath is never touched; the answer is on the steps that were tapped, by the one that was asked, and nobody else changes;
 *                                  it is given back, and then it is the band it would have been
 *   groove_test rest               when a turn is over, and when it is not; what is too little, too much, too old; a tap over the answer; bed, the room, the song, PLAY,
 *                                  clocks, another tune, a finish; what ordinary play still does; the controller
 *   groove_test cost               what it takes: bytes, and a tick on this computer */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sound/sound.c"
#include "play.h"
#if !TRIAL_GROOVE
#error "-DTRIAL_GROOVE=2 for all of it (the audition's two ways), or as app/trial.h has it for `one`"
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

typedef struct { uint32_t tick; uint8_t st, a, b; } told_t;
#define TOLD 40000u
static told_t told[TOLD], kept[TOLD];
static uint32_t ntold, nkept;
static int on[4][128];
static long twice, stray;
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    uint32_t st = p >> 8 & 0xFFu, a = p >> 16 & 0x7Fu, b = p >> 24 & 0x7Fu, ch = st & 3u;
    (void)to;
    if (st >> 4 == 9u && b)
        twice += on[ch][a]++ != 0;
    else if (st >> 4 == 8u || st >> 4 == 9u)
        stray += on[ch][a] ? (on[ch][a] = 0) : 1;
    else if (st >> 4 == 0xBu && a == 123u)
        memset(on[ch], 0, sizeof on[ch]);
    if (st >> 4 == 9u && b && ntold < TOLD)
        told[ntold++] = (told_t){mus.now, (uint8_t)st, (uint8_t)a, (uint8_t)b};
}
static uint32_t held_on(void)
{
    uint32_t c, n, k = 0;
    for (c = 0; c < 4u; c++)
        for (n = 0; n < 128u; n++)
            k += on[c][n] != 0;
    return k;
}

static int32_t lr[2 * SND_SUB];
static void sub(void)
{
    uint32_t i;
    play_render(lr, SND_SUB, 1.0f);
    for (i = 0; i < 2u * SND_SUB; i++)
        NEED(lr[i] / 8388608.0 == lr[i] / 8388608.0, "not a number in the sound");
}
static void until_step(uint32_t s) { uint32_t n = 0; while (mus.playing && (int32_t)(mus.step - s) < 0 && n++ < 400000u) sub(); }
static void until_tick(uint32_t t) { uint32_t n = 0; while (mus.playing && (int32_t)(mus.now - t) < 0 && n++ < 400000u) sub(); }
static void for_subs(uint32_t n) { while (n--) sub(); }
static void ask(uint32_t what, uint32_t v) { play_ask(what, v); }
static void cc(uint32_t n, uint32_t v) { NEED(play_groove(11u | 0xB0u << 8 | n << 16 | v << 24) == (n == CC_GROOVE), "controller %u: taken for the wrong thing", (unsigned)n); }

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
    ntold = 0, twice = stray = 0;
    memset(on, 0, sizeof on);
}

static uint32_t rs;
static uint32_t dice(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 3) % n; }

/* a hand: these steps of a bar (or two), from that bar line, a little early and a little late as a hand is */
static void taps(uint32_t bar, const uint8_t *steps, uint32_t n, uint32_t key)
{
    static const int8_t LOOSE[8] = {0, 3, -2, 4, -3, 1, 5, -4};
    uint32_t i;
    for (i = 0; i < n; i++) {
        until_tick((bar * 16u + steps[i]) * MUS_TICKS + (uint32_t)LOOSE[i % 8u]);
        ask(CMD_DROP, key == 99u ? 2u + i * 5u % 11u : key);
    }
}
static uint32_t step_of(uint32_t tick) { return (tick + MUS_TICKS / 2u - 1u) / MUS_TICKS; }      /* (told a tick after it was played) */
static uint32_t ons(uint32_t ch, uint32_t from, uint32_t to, uint32_t *mask, uint32_t base)      /* note-ons on that channel in those steps; and which steps from base, a bit each */
{
    uint32_t i, n = 0;
    if (mask)
        *mask = 0;
    for (i = 0; i < ntold; i++) {
        uint32_t s = step_of(told[i].tick);
        if ((told[i].st & 15u) != ch || s < from || s >= to)
            continue;
        n++;
        if (mask && s - base < 32u)
            *mask |= 1u << (s - base);
    }
    return n;
}
static void keep(void) { memcpy(kept, told, sizeof(told_t) * ntold); nkept = ntold; }
static uint32_t differs(uint32_t ch, uint32_t from, uint32_t to)          /* that channel, in those steps: notes that are in one of told and kept and not the other */
{
    uint32_t i, k, d = 0;
    for (i = 0; i < ntold; i++) {
        if ((told[i].st & 15u) != ch || step_of(told[i].tick) < from || step_of(told[i].tick) >= to)
            continue;
        for (k = 0; k < nkept && memcmp(&told[i], &kept[k], sizeof(told_t)); k++)
            ;
        d += k == nkept;
    }
    for (k = 0; k < nkept; k++) {
        if ((kept[k].st & 15u) != ch || step_of(kept[k].tick) < from || step_of(kept[k].tick) >= to)
            continue;
        for (i = 0; i < ntold && memcmp(&told[i], &kept[k], sizeof(told_t)); i++)
            ;
        d += i == ntold;
    }
    return d;
}

/* ------------------------------------------------------------- a place --- */
#define BARS 40u
static phrase_t plain[BARS * 16u + 1u];
static const uint8_t SIX[6] = {0, 3, 5, 8, 11, 14}, TWO_BARS[6] = {0, 2, 3, 13, 15, 16}, THREE[3] = {0, 6, 12};
#define SIX_BITS 0x4929u

static void untouched(uint32_t vibe, uint32_t seed, uint32_t song)       /* whatever is tapped and asked, and however often, the phrase underneath is the one it would have been */
{
    uint32_t s, diff = 0;
    tune_up(vibe, seed, song, 0);
    for (s = 1; s <= BARS * 16u; s++) {
        until_step(s);
        plain[s] = mus.ph;
    }
    tune_up(vibe, seed, song, 0);
    rs = seed * 2654435761u | 1u;
    cc(CC_GROOVE, 1);
    for (s = 1; s <= BARS * 16u; s++) {
        until_step(s);
        diff += memcmp(&plain[s], &mus.ph, sizeof(phrase_t)) != 0;
        if (dice(3) == 0u)
            ask(CMD_DROP, dice(16));
        if (dice(40) == 0u)
            cc(CC_GROOVE, 1u + dice(2));
        if (s == 300u)
            ask(CMD_CATCH, 1);           /* (a caught tune takes a white key for good, when nobody is listening for a rhythm) */
    }
    NEED(mus.groove.round > 3u, "vibe %u seed %u: it answered %u times in %u bars of tapping", (unsigned)vibe, (unsigned)seed, (unsigned)mus.groove.round, (unsigned)BARS);
    NEED(diff <= BARS * 16u - 300u && !memcmp(plain[300].cur, mus.ph.cur, PAT_CELLS) && !mus.puts.in,
         "vibe %u seed %u song %u: the phrase differs at %u steps with a rhythm being tapped and answered, %u notes are in the tune", (unsigned)vibe, (unsigned)seed, (unsigned)song, (unsigned)diff, (unsigned)mus.puts.in);
    NEED(!music_aloft(&mus, 0) && !music_aloft(&mus, 1) && !mus.nheard && !mus.mine, "vibe %u: a tap that was a rhythm's hangs in the air, or was answered or learned the old way", (unsigned)vibe);
    NEED(!twice && !stray, "vibe %u: a note twice (%ld) or let go of unasked (%ld)", (unsigned)vibe, twice, stray);
}

static void answers(uint32_t vibe, uint32_t seed, uint32_t way)          /* one answer, all of it: where, by whom, for how long, and what nobody else did */
{
    uint32_t led, ch, mask, n, c, first;
    tune_up(vibe, seed, 0, 0);
    until_step(16u * 16u);
    keep();                              /* the band with nobody's hand on it */
    tune_up(vibe, seed, 0, 0);
    led = mus.led;
    ch = way == GRV_LOW ? (led ? 0u : 2u) : (led ? 2u : 0u);
    until_step(2u * 16u);
    cc(CC_GROOVE, way);
    taps(3, SIX, 6, 4);
    until_step(4u * 16u - 1u);
    NEED(mus.groove.state == GRV_LISTEN, "vibe %u: not listening just before the bar line", (unsigned)vibe);
    until_step(16u * 16u);
    first = 4u * 16u;
    /* on the steps that were tapped, every time round, and nowhere else */
    for (c = 0; c < GRV_BARS; c++) {
        n = ons(ch, first + c * 16u, first + c * 16u + 16u, &mask, first + c * 16u);
        NEED(mask == SIX_BITS, "vibe %u way %u bar %u of the answer: channel %u played on steps %04x of the bar, the hand tapped %04x", (unsigned)vibe, (unsigned)way, (unsigned)c, (unsigned)ch + 1u, (unsigned)mask, SIX_BITS);
        NEED(n == 6u || (n >= 6u && ch == 0u), "vibe %u way %u bar %u: %u notes for six taps", (unsigned)vibe, (unsigned)way, (unsigned)c, (unsigned)n);
    }
    /* nobody else changed; and the one who answered has its own pattern back after GRV_BARS bars */
    for (c = 0; c < 4u; c++)
        if (c != ch && c != 0u)
            NEED(!differs(c, 0, 16u * 16u), "vibe %u way %u: channel %u is not what it would have been (%u notes)", (unsigned)vibe, (unsigned)way, (unsigned)c + 1u, (unsigned)differs(c, 0, 16u * 16u));
    if (ch != 0u)
        NEED(!differs(0, first, 16u * 16u), "vibe %u way %u: the tune changed while the other one answered", (unsigned)vibe, (unsigned)way);
    NEED(mus.groove.state == GRV_LISTEN && mus.groove.round == 1u, "vibe %u way %u: after the answer it is %u, %u answers", (unsigned)vibe, (unsigned)way, mus.groove.state, mus.groove.round);
    NEED(!differs(ch, first + GRV_BARS * 16u + 1u, 16u * 16u), "vibe %u way %u: after it was given back, channel %u is not the band it would have been (%u notes)", (unsigned)vibe, (unsigned)way, (unsigned)ch + 1u,
         (unsigned)differs(ch, first + GRV_BARS * 16u + 1u, 16u * 16u));
    NEED(differs(ch, first, first + GRV_BARS * 16u) > 0u, "vibe %u way %u: the answer is what that one would have played anyway", (unsigned)vibe, (unsigned)way);
    NEED(!twice && !stray, "vibe %u way %u: a note twice (%ld) or let go of unasked (%ld)", (unsigned)vibe, (unsigned)way, twice, stray);
    /* the notes are the pet's own: in the key, every one */
    for (c = 0; c < ntold; c++)
        if ((told[c].st & 15u) == ch && step_of(told[c].tick) >= first && step_of(told[c].tick) < first + GRV_BARS * 16u)
            NEED(ch == 2u && !led ? music_in_scale(mus.mood, (int32_t)told[c].a - mus.root) : music_in_mood(&mus, told[c].a), "vibe %u way %u: note %u is not in the key", (unsigned)vibe, (unsigned)way, told[c].a);
}

static void place(uint32_t vibe)
{
    uint32_t seed;
    doing = VIBES[vibe].name;
    for (seed = 31; seed < 34u; seed++)
        untouched(vibe, seed, seed & 1u);
    for (seed = 51; seed < 54u; seed++) {
        answers(vibe, seed, GRV_LOW);
        answers(vibe, seed, GRV_TUNE);
    }
    printf("%s: the phrase untouched under 40 bars of taps; six answers on the hand's steps, in the key, by the one asked; nobody else changed; given back after %u bars\n", VIBES[vibe].name, GRV_BARS);
}

/* ---------------------------------------------------------------- the rest --- */
static void gone(const char *what)
{
    NEED(mus.groove.state == GRV_OFF && !mus.groove.taps && !mus.groove.on, "%s: something of it is left (state %u)", what, mus.groove.state);
}

static void the_rest(void)
{
    static const uint8_t LATE[4] = {4, 8, 12, 15}, PAIR[2] = {0, 10}, ALL[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, LEAD[4] = {15, 16, 20, 24}, FOLD[3] = {14, 16, 30};
    uint32_t i, n, mask, was, done;
    phrase_t ph;
    doing = "the rest";

    /* nothing is timed: it listens for as long as nobody taps, and two taps are not a rhythm */
    tune_up(7, 61, 0, 0);
    cc(CC_GROOVE, 1);
    until_step(20u * 16u);
    NEED(mus.groove.state == GRV_LISTEN && !mus.groove.round, "twenty bars of nothing: state %u", mus.groove.state);
    taps(20, PAIR, 2, 6);
    until_step(24u * 16u);
    NEED(mus.groove.state == GRV_LISTEN && !mus.groove.round, "two taps were answered");
    /* .. and those two are forgotten two bars on: one more tap, four bars later, is one tap */
    taps(25, PAIR, 1, 6);
    until_step(27u * 16u);
    NEED(!mus.groove.round, "three taps over six bars were taken for a rhythm");

    /* a tap on the last sixteenth: that bar line is still the hand's. The next one is the band's, and the rhythm is the bar that was tapped */
    tune_up(7, 62, 0, 0);
    cc(CC_GROOVE, 1);
    taps(2, LATE, 4, 4);
    until_step(3u * 16u + 2u);
    NEED(mus.groove.state == GRV_LISTEN, "answered on a bar line the hand was still playing into");
    until_step(4u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.len == 16u && mus.groove.on == 0x9110u && mus.groove.from == 4u * 16u, "a bar, then a bar of nothing: state %u len %u on %x from %u", mus.groove.state,
         mus.groove.len, (unsigned)mus.groove.on, (unsigned)mus.groove.from);

    /* something said in two halves, with ten steps of thinking between: one rhythm, two bars long. And one that leads in from the bar before is a bar long */
    tune_up(7, 63, 0, 0);
    cc(CC_GROOVE, 2);
    taps(2, TWO_BARS, 6, 4);
    until_step(4u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.len == 32u && mus.groove.on == 0x1A00Du, "two halves: state %u len %u on %x", mus.groove.state, mus.groove.len, (unsigned)mus.groove.on);
    tune_up(7, 63, 0, 0);
    cc(CC_GROOVE, 2);
    taps(2, LEAD, 4, 4);
    until_step(4u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.len == 16u && mus.groove.on == 0x8111u, "a lead-in: state %u len %u on %x", mus.groove.state, mus.groove.len, (unsigned)mus.groove.on);

    /* too much: sixteen taps in a bar, all over the keys, are every other step. Two keys on one step are one tap; and which keys, and how hard, makes no difference */
    tune_up(7, 64, 0, 0);
    cc(CC_GROOVE, 1);
    taps(2, ALL, 16, 99);
    until_step(4u * 16u + 2u);           /* (its last tap is on the last sixteenth: the bar line after that one) */
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.n <= GRV_MOST && mus.groove.on == 0x5555u, "a wall of taps: %u onsets, %x", mus.groove.n, (unsigned)mus.groove.on);
    tune_up(7, 64, 0, 0);
    cc(CC_GROOVE, 1);
    for (i = 0; i < 3u; i++) {
        until_tick((2u * 16u + THREE[i]) * MUS_TICKS);
        ask(CMD_DROP, 3);
        ask(CMD_DROP, 7);
        music_visit(&mus, 9, i ? 127u : 30u);
    }
    until_step(3u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.on == 0x1041u && mus.groove.strong == 0x1001u, "handfuls: on %x strong %x", (unsigned)mus.groove.on, (unsigned)mus.groove.strong);

    /* a tap over the answer: it stops there, and the pet has its own pattern until the next bar line that is the band's. What was tapped before is still there to add to */
    tune_up(7, 65, 0, 0);
    cc(CC_GROOVE, 1);
    taps(2, SIX, 6, 4);
    until_tick((3u * 16u + 6u) * MUS_TICKS);
    NEED(mus.groove.state == GRV_ANSWER, "no answer to interrupt");
    ask(CMD_DROP, 4);
    for_subs(8);
    NEED(mus.groove.state == GRV_LISTEN, "a tap over the answer, and it went on");
    until_step(4u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.len == 32u && mus.groove.on == (SIX_BITS | 0x40u << 16), "added to: len %u on %x", mus.groove.len, (unsigned)mus.groove.on);
    /* the other way asked while it answers: the same rhythm, by the other one, and nothing starts over */
    was = mus.groove.from;
    cc(CC_GROOVE, 2);
    until_step(6u * 16u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.way == GRV_TUNE && mus.groove.from == was, "the other way: state %u way %u", mus.groove.state, mus.groove.way);
    n = ons(2, 5u * 16u, 6u * 16u, &mask, 5u * 16u);
    /* left: gone, at once, with nothing to put back */
    ph = mus.ph;
    cc(CC_GROOVE, 0);
    gone("left");
    NEED(!memcmp(&ph, &mus.ph, sizeof ph), "leaving changed the phrase");
    (void)n;

    /* whoever is in bed answers nothing, and is not woken; whoever the room has waiting answers nothing; whoever only rests for the song comes in to answer */
    tune_up(0, 66, 0, 1u << WHO_G);
    cc(CC_GROOVE, 1);
    taps(2, SIX, 6, 4);
    until_step(6u * 16u);
    NEED(mus.groove.state == GRV_ANSWER && !ons(2, 0, 6u * 16u, 0, 0) && !music_awake(&mus, WHO_G), "G in bed: %u notes of his", (unsigned)ons(2, 0, 6u * 16u, 0, 0));
    ask(CMD_CALL, WHO_G);                /* .. and got up inside the eight bars, he plays what is left of them, on your steps */
    until_step(9u * 16u + 1u);
    ons(2, 8u * 16u, 9u * 16u, &mask, 8u * 16u);
    NEED(music_awake(&mus, WHO_G) && mus.groove.state == GRV_ANSWER && mask == mus.groove.on, "G got up: he plays %x of %x", (unsigned)mask, (unsigned)mus.groove.on);
    tune_up(0, 66, 0, 0);
    ask(CMD_ROOM, 3);
    cc(CC_GROOVE, 1);
    taps(2, SIX, 6, 4);
    until_step(6u * 16u);
    NEED(mus.perf.room == ROOM_ON && !music_plays(&mus, WHO_G) && !ons(2, 3u * 16u, 6u * 16u, 0, 0), "G waiting for the room: %u notes of his", (unsigned)ons(2, 3u * 16u, 6u * 16u, 0, 0));
    ask(CMD_ROOM, 0);
    until_step(8u * 16u);
    NEED(mus.groove.state == GRV_ANSWER && ons(2, 7u * 16u, 8u * 16u, &mask, 7u * 16u) && mask == SIX_BITS, "back from the room, and the answer is not there: %x", (unsigned)mask);
    for (i = 0; i < 40u; i++) {          /* a seed whose song has G resting at the start */
        tune_up(0, 100u + i, 1, 0);
        music_song(&mus, 1);             /* (from its first part) */
        if (!music_awake(&mus, WHO_G) && mus.left >= 4u)
            break;
    }
    NEED(i < 40u, "no seed of forty has G resting first");
    cc(CC_GROOVE, 1);
    taps(0, SIX, 6, 4);
    until_step(2u * 16u);
    NEED(!music_awake(&mus, WHO_G) && ons(2, 16, 32, &mask, 16) == 6u && mask == SIX_BITS, "G resting for the song did not come in to answer: %x", (unsigned)mask);

    /* PLAY, a Stop and a Start from outside, another tune, a new seed, a finish: nothing of it is left, and nothing answers afterwards */
    for (i = 0; i < 6u; i++) {
        static const char *const WHAT[6] = {"PLAY", "a Stop from outside", "a Start from outside", "another creation", "a new tune", "a finish"};
        creation_t c;
        tune_up(7, 67, 0, 0);
        cc(CC_GROOVE, 1 + i % 2u);
        taps(2, SIX, 6, 4);
        until_step(i & 1u ? 3u * 16u + 5u : 3u * 16u - 1u);      /* (while it answers, and while it still listens with the rhythm in hand) */
        for_subs(8);                     /* (a key and PLAY in one block leave that key's note on over MIDI until PLAY again, with or without this: play.h, and not this test's) */
        switch (i) {
        case 0: ask(CMD_PLAY, 0); break;
        case 1: play_led(0xFC, 0); break;
        case 2: play_led(0xFA, 0); break;
        case 3:
            memset(&c, 0, sizeof c);
            c.ph.seed = 9;
            creation_fresh(&c, 3);
            c.vibe = 3, c.zoom = 50, c.bpm10 = 2000;
            play_become(&c, 0);
            break;
        case 4: music_seed(&mus, 99); break;
        default: ask(CMD_END, 1); break;
        }
        for_subs(i == 5u ? 40000u : 8u);
        gone(WHAT[i]);
        if (i < 2u || i == 5u) {
            NEED(!mus.playing && !held_on(), "%s: playing %u, %u notes still on", WHAT[i], mus.playing, (unsigned)held_on());
            ask(CMD_PLAY, 1);
        }
        for_subs(20000);
        gone(WHAT[i]);
        NEED(mus.playing && !mus.groove.round, "%s: it answered afterwards", WHAT[i]);
    }
    /* asked of a band that naps: nothing */
    tune_up(7, 68, 0, 0);
    ask(CMD_PLAY, 0);
    for_subs(8);
    cc(CC_GROOVE, 1);
    gone("asked while napping");

    /* only the sound changes (app.c, sound_put: every knob before the mischief, and the music told nothing): the answer goes on, on the same steps, to its eighth bar */
    tune_up(7, 72, 0, 0);
    cc(CC_GROOVE, 1);
    taps(4, SIX, 6, 6);
    until_step(7u * 16u);
    was = mus.groove.on;
    NEED(mus.groove.state == GRV_ANSWER && was, "no answer to change the sound under");
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)profile(6)->p[i] / 100.0f);
    until_step(9u * 16u + 1u);
    ons(2, 8u * 16u, 9u * 16u, &mask, 8u * 16u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.on == was && mask == was, "another sound, and the answer is %x of %x (state %u)", (unsigned)mask, (unsigned)was, mus.groove.state);
    until_step(13u * 16u + 1u);
    NEED(mus.groove.state == GRV_LISTEN, "another sound, and it was not given back after eight bars");

    /* a time round in which one of them answered is not one that can be caught as it was heard: it was in no pattern */
    tune_up(7, 69, 0, 0);
    until_step(8u * 16u + 1u);
    done = passes.done;
    NEED(done >= 1u, "no time round was written down to begin with");
    cc(CC_GROOVE, 1);
    taps(8, SIX, 6, 4);
    until_step(16u * 16u + 1u);
    NEED(passes.done == done, "%u times round were written down whole while G answered", (unsigned)(passes.done - done));
    until_step(28u * 16u + 1u);
    NEED(passes.done > done, "and none since it was given back");

    /* .. nor one in which the answer was stopped after a few notes: by a tap, or by leaving */
    for (i = 0; i < 2u; i++) {
        tune_up(7, 69, 0, 0);
        cc(CC_GROOVE, 1);
        taps(11, SIX, 6, 4);
        until_step(12u * 16u + 1u);
        done = passes.done;
        until_step(12u * 16u + 9u);
        NEED(mus.groove.state == GRV_ANSWER && ons(2, 12u * 16u, 12u * 16u + 9u, 0, 0), "no answer to stop");
        if (i)
            cc(CC_GROOVE, 0);
        else
            ask(CMD_DROP, 6);
        until_step(16u * 16u + 1u);
        NEED(passes.done == done, "%s half a bar into an answer, and that time round was written down whole", i ? "left" : "a tap");
    }

    /* asked for while an ending rings, or tapped then: nothing, and nothing after the stop or after PLAY */
    tune_up(7, 74, 0, 0);
    until_step(2u * 16u);
    ask(CMD_END, 1);
    for (n = 0; n < 40000u && mus.playing && mus.perf.end != END_RINGS; n++)
        sub();
    NEED(mus.playing && mus.perf.end == END_RINGS, "the ending never rang");
    cc(CC_GROOVE, 1);
    ask(CMD_DROP, 6);
    for_subs(8);
    gone("asked while the ending rings");
    for_subs(40000);
    gone("after that ending");
    NEED(!mus.playing, "the ending did not stop");
    ask(CMD_PLAY, 1);
    for_subs(8);
    taps(mus.step / 16u + 1u, SIX, 6, 6);
    for_subs(20000);
    NEED(mus.playing && !mus.groove.round && mus.groove.state == GRV_OFF, "asked while an ending rang, and it answered after PLAY");

    /* three taps of which two are on the same step of two bars are still three: a two-bar rhythm, not a lead-in that folds to two */
    tune_up(7, 75, 0, 0);
    cc(CC_GROOVE, 1);
    taps(2, FOLD, 3, 6);
    until_step(4u * 16u + 2u);
    NEED(mus.groove.state == GRV_ANSWER && mus.groove.len == 32u && mus.groove.n == 3u, "14, 16 and 30: state %u, %u steps, %u onsets", mus.groove.state, mus.groove.len, mus.groove.n);

    /* ordinary play, with the experiment built in and not asked for: a white key bounces, hangs, is answered and is learned as it always was */
    tune_up(7, 70, 0, 0);
    {
        static const uint8_t TUNE[5] = {0, 3, 6, 8, 12}, KEYS[5] = {4, 6, 7, 4, 9};
        uint32_t r;
        for (r = 0; r < 2u; r++)
            for (i = 0; i < 5u; i++) {
                until_tick(((2u + 2u * r) * 16u + TUNE[i]) * MUS_TICKS);
                ask(CMD_DROP, KEYS[i]);
                if (!r && i == 4u) {
                    for_subs(8);
                    NEED(music_aloft(&mus, 0) == 5u && mus.nheard == 5u, "not asked for, and a key did not hang: %u in the air, %u heard", (unsigned)music_aloft(&mus, 0), mus.nheard);
                }
            }
        until_step(6u * 16u);
        NEED(mus.mine && !mus.groove.heard, "not asked for, and a tune played twice was not learned (mine %u)", mus.mine);
    }
    /* .. and asked for, the same hand teaches nothing: no tune of yours, nothing in the air, nothing in a caught tune */
    tune_up(7, 70, 0, 0);
    ask(CMD_CATCH, 1);
    for_subs(8);
    ph = mus.ph;
    cc(CC_GROOVE, 2);
    taps(2, SIX, 6, 99);
    taps(4, SIX, 6, 99);
    until_step(6u * 16u);
    ph.bars = mus.ph.bars, ph.cbar = mus.ph.cbar;
    memcpy(ph.pos, mus.ph.pos, sizeof ph.pos);
    NEED(!mus.mine && !mus.puts.in && !music_aloft(&mus, 0) && !memcmp(&ph, &mus.ph, sizeof ph), "asked for, and the taps went into the tune: mine %u, %u put in", mus.mine, mus.puts.in);

    /* the controller: 22 and nothing else; a value it does not know is left alone */
    tune_up(7, 71, 0, 0);
    cc(CC_GROOVE, 1);
    cc(CC_GROOVE, 9);
    NEED(mus.groove.state == GRV_LISTEN && mus.groove.way == GRV_LOW, "controller 22 at 9 did something");
    cc(23, 1);
    cc(CC_GROOVE, 0);
    gone("controller 22 at 0");
    printf("the rest: nothing is timed; two taps are not a rhythm, and old ones are forgotten; the last sixteenth keeps the bar line; two halves and a lead-in; a wall of taps, handfuls;\n"
           "  a tap over the answer; bed, the room, the song; PLAY, Stop, Start, another creation, a new tune, a finish; an ending that rings; only the sound changed; a time round not caught, nor one with a stopped answer; ordinary play as it was; the controller\n");
}

static void cost(void)
{
    struct timespec a, b;
    double ns[2];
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
            music_groove(&m, 1);
        clock_gettime(CLOCK_MONOTONIC, &a);
        for (i = 0; i < 4000000u; i++) {
            if (k && i % 37u == 0u)      /* a wall of taps, for ever: every bar line takes, thins and answers */
                music_drop(&m, i % 16u, 112);
            if (k && (i & 0xFFFFu) == 0u)
                music_groove(&m, 1u + (i >> 16 & 1u));
            music_tick(&m);
            m.nev = 0;
        }
        clock_gettime(CLOCK_MONOTONIC, &b);
        ns[k] = ((double)(b.tv_sec - a.tv_sec) * 1e9 + (double)(b.tv_nsec - a.tv_nsec)) / 4000000.0;
    }
    printf("groove_t %u bytes, all of it in music_t (%u bytes, of which a phrase_t, which is what a save has, is %u): none in a save\n", (unsigned)sizeof(groove_t), (unsigned)sizeof(music_t), (unsigned)sizeof(phrase_t));
    printf("the most it does in one step: a bar line, 32 steps looked at three times over; a step of the answer, as far as the next onset (16 steps) and back through the tune (32)\n");
    printf("a tick of the music on this computer, LASER POINTER with ZOOMIES at 100: %.1f ns as it is, %.1f ns with a key every 37 ticks being taken and answered. (This says nothing about an FM-1)\n", ns[0], ns[1]);
}

/* The ordinary build (TRIAL_GROOVE 1) has one way: whatever is asked for, whoever has the tune answers, and the low pattern is nobody's to borrow */
static void the_one(void)
{
#if TRIAL_GROOVE == 1
    uint32_t mask, v;
    doing = "the one way";
    for (v = 1; v < 128u; v = v == 1u ? 2u : v == 2u ? 64u : v == 64u ? 127u : 128u) {
        tune_up(7, 81, 0, 0);
        until_step(16u);
        keep();
        tune_up(7, 81, 0, 0);
        cc(CC_GROOVE, v);
        NEED(mus.groove.state == GRV_LISTEN && mus.groove.way == GRV_TUNE, "controller 22 at %u: state %u, way %u", (unsigned)v, mus.groove.state, mus.groove.way);
        taps(2, SIX, 6, 6);
        until_step(5u * 16u + 1u);
        ons(0, 4u * 16u, 5u * 16u, &mask, 4u * 16u);
        NEED(mus.groove.state == GRV_ANSWER && mus.groove.way == GRV_TUNE && mask == mus.groove.on, "at %u the tune plays %x of %x (state %u)", (unsigned)v, (unsigned)mask, (unsigned)mus.groove.on, mus.groove.state);
        cc(CC_GROOVE, 0);
        gone("left");
    }
    tune_up(7, 82, 0, 0);                /* the low pattern, the chords and the sparkles under an answer are what the same seed plays left alone */
    until_step(12u * 16u);
    keep();
    tune_up(7, 82, 0, 0);
    ask(CMD_GROOVE, GRV_LOW);            /* (even asked by name, through the queue the face uses) */
    for_subs(2);
    NEED(mus.groove.way == GRV_TUNE, "the low way was had: way %u", mus.groove.way);
    taps(2, SIX, 6, 6);
    until_step(10u * 16u);
    NEED(mus.groove.state == GRV_ANSWER && !differs(1, 0, 9u * 16u) && !differs(2, 0, 9u * 16u) && !differs(3, 0, 9u * 16u),
         "under the tune's answer (state %u) the others changed: %u, %u, %u notes", mus.groove.state, (unsigned)differs(1, 0, 9u * 16u), (unsigned)differs(2, 0, 9u * 16u), (unsigned)differs(3, 0, 9u * 16u));
    {                                    /* saved while one of them answers, as SAVE and the computer's copy do it (the music's phrase into a creation, app.c), and loaded again:
                                          * the file is byte for byte the one the same tune gives left alone, and what comes back has no rhythm and nobody answering */
        static uint8_t file[2][FILE_BYTES];
        creation_t c[2], back;
        uint32_t k, n[2];
        for (k = 0; k < 2u; k++) {
            tune_up(7, 83, 0, 0);
            if (k) {
                cc(CC_GROOVE, 1);
                taps(2, SIX, 6, 6);
            }
            until_step(10u * 16u);
            memset(&c[k], 0, sizeof c[k]);
            creation_fresh(&c[k], 7);
            c[k].vibe = 7, c[k].zoom = profile(7)->zoom, c[k].bpm10 = 2000, c[k].key = profile(7)->key, c[k].mood = profile(7)->mood, c[k].swing = profile(7)->swing;
            memcpy(c[k].p, profile(7)->p, NPARAM);
            music_take(&mus, &c[k].ph);
            n[k] = file_write(&c[k], file[k]);
        }
        NEED(mus.groove.state == GRV_ANSWER, "it was not answering when it was saved: state %u", mus.groove.state);
        NEED(n[0] == n[1] && n[1] == FILE_BYTES && !memcmp(file[0], file[1], FILE_BYTES), "a save made while it answers is not the save of the tune left alone (%u and %u bytes)", (unsigned)n[0], (unsigned)n[1]);
        NEED(file_read(file[1], n[1], &back) == SAVE_OK, "that save does not read back");
        play_become(&back, 0);
        for_subs(8);
        NEED(mus.groove.state == GRV_OFF && !mus.groove.on && !mus.groove.heard, "loaded again, something of it was left: state %u, rhythm %x, %u taps", mus.groove.state, (unsigned)mus.groove.on, mus.groove.heard);
        until_step(mus.step + 3u * 16u);
        NEED(mus.groove.state == GRV_OFF && !mus.groove.round, "and an answer came after the load: state %u, %u answers", mus.groove.state, mus.groove.round);
    }
    if (!fails)
        printf("saved while it answers and loaded again: the file is the tune's, byte for byte, and nothing of a rhythm comes back\n");
    if (!fails)
        printf("the one way: controller 22 at 1, 2, 64 and 127 asks, and the tune answers on the tapped steps; 0 leaves; the low pattern, the chords and the sparkles are as they were\n");
#else
    printf("the one way: this is the audition's build, which has two\n");
#endif
}

int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "place"))
        place((uint32_t)atoi(argv[2]) % NVIBES);
    else if (argc > 1 && !strcmp(argv[1], "rest"))
        the_rest();
    else if (argc > 1 && !strcmp(argv[1], "cost"))
        cost();
    else if (argc > 1 && !strcmp(argv[1], "one"))
        the_one();
    else
        return 2;
    if (fails)
        printf("%d FAILED\n", fails);
    return fails != 0;
}

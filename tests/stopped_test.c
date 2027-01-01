/* SPDX-License-Identifier: GPL-3.0-only */
/* Every note that goes out over MIDI is let go, whether the band plays or naps. With the real play.h and sound.c, and a pretend computer that keeps account of every
 * note: which are on, when each went on and off (in blocks of sound, which is the only clock there is while the band naps), and anything that came twice or for no note.
 *
 * What was wrong (in every release up to 1.12.0-beta1): a note's length was only counted down while the band played. A white key while it napped, or a key in the same
 * block as PLAY stopped it, sounded here for its length and stayed on at the other end until PLAY was pressed again.
 *
 * What a firmware cannot do is let go of a note over a cable that is no longer there. When one is plugged in again it is told all notes off, as before.
 *   cc ... -o stopped tests/stopped_test.c app/music/music.c app/save/creation.c -lm && ./stopped        (tests/run_tests.sh does) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sound/sound.c"
#include "play.h"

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

/* the computer at the other end */
static uint32_t block, space = 64, link_ = 1;
static int on[16][128];
static uint32_t went_on[16][128], last_len, last_off;    /* when, in blocks; how long the last note to be let go was on; and when that was */
static long twice, stray, ons, offs, clocks, starts, stops, others;
uint32_t plat_midi_out_link(void) { return link_; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return space; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    uint32_t st = p >> 8 & 0xFFu, a = p >> 16 & 0x7Fu, b = p >> 24 & 0x7Fu, ch = st & 15u;
    (void)to;
    NEED(space, "sent with no room");
    if (st >> 4 == 9u && b) {
        twice += on[ch][a] != 0;
        on[ch][a] = 1, went_on[ch][a] = block, ons++;
    } else if (st >> 4 == 8u || st >> 4 == 9u) {
        if (on[ch][a])
            on[ch][a] = 0, last_len = block - went_on[ch][a], last_off = block, offs++;
        else
            stray++;
    } else if (st >> 4 == 0xBu && a == 123u) {
        memset(on[ch], 0, sizeof on[ch]);
    } else if (st == 0xF8u) {
        clocks++;
    } else if (st == 0xFAu) {
        starts++;
    } else if (st == 0xFCu) {
        stops++;
    } else {
        others++;
    }
}
static uint32_t held(void)
{
    uint32_t c, n, k = 0;
    for (c = 0; c < 16u; c++)
        for (n = 0; n < 128u; n++)
            k += on[c][n] != 0;
    return k;
}

static int32_t lr[2 * SND_SUB];
static void sub(void) { block++; play_render(lr, SND_SUB, 1.0f); }
static void subs(uint32_t n) { while (n--) sub(); }
static void bars(uint32_t n) { uint32_t to = mus.now + n * 16u * MUS_TICKS, k = 0; while (mus.playing && (int32_t)(mus.now - to) < 0 && k++ < 2000000u) sub(); }
static void ask(uint32_t what, uint32_t v) { play_ask(what, v); }
/* how many blocks a key's note lasts, at the tempo it has: the same sum as play_render's, so the same length as the sound inside */
static uint32_t tick_blocks(uint32_t ticks) { return ticks * 65536u / (play_bpm10 * 498645u >> 16); }
static uint32_t key_blocks(void) { return tick_blocks(MUS_TICKS * 5u / 4u + 1u) + 1u; }

static void tune_up(uint32_t vibe, uint32_t seed)
{
    creation_t c;
    uint32_t i;
    play_init(seed, vibe);
    memset(&c, 0, sizeof c);
    c.ph.seed = seed;
    creation_fresh(&c, vibe);
    c.vibe = (uint8_t)vibe;
    c.zoom = profile(vibe)->zoom, c.bpm10 = 1200, c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
    memcpy(c.p, profile(vibe)->p, NPARAM);
    play_become(&c, 0);
    play_cmds();
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)profile(vibe)->p[i] / 100.0f);
    music_top(&mus);
    memset(on, 0, sizeof on);
    twice = stray = ons = offs = clocks = starts = stops = others = 0;
    space = 64, link_ = 1;
    subs(2);                             /* (it has seen the computer) */
}
static void nap(void) { ask(CMD_PLAY, 0); subs(4); NEED(!mus.playing && !held(), "stopped, and %u notes are on", (unsigned)held()); }
/* nothing is on, nothing came twice or for no note, and as many were let go as went on */
static void settled(const char *what)
{
    NEED(!held(), "%s: %u notes still on", what, (unsigned)held());
    NEED(!twice && !stray && ons == offs, "%s: %ld on and %ld off, %ld twice, %ld offs for no note", what, ons, offs, twice, stray);
}

int main(void)
{
    uint32_t i, k, len, tick;
    long was;

    /* ----------------------------------------------------------------------------------------- while it naps --- */
    doing = "a white key while it naps";
    tune_up(7, 11);
    bars(2);
    nap();
    was = ons, tick = mus.now;
    ask(CMD_DROP, 5);
    subs(2);
    NEED(ons == was + 1 && held() == 1u, "the key sent %ld notes, %u on", ons - was, (unsigned)held());
    subs(key_blocks() + 2u);
    NEED(!held(), "the note is still on %u blocks later, with nobody pressing PLAY", (unsigned)(key_blocks() + 4u));
    len = last_len;
    NEED(len + 1u >= tick_blocks(MUS_TICKS * 5u / 4u) && len <= key_blocks(), "it was on for %u blocks, and inside it sounds for %u: more than a tick apart", (unsigned)len, (unsigned)tick_blocks(MUS_TICKS * 5u / 4u));
    NEED(mus.now == tick && !mus.playing, "letting go of it moved the music on: tick %u, was %u", (unsigned)mus.now, (unsigned)tick);
    settled("a key while it naps");

    doing = "the same key again and again while it naps";
    tune_up(7, 12);
    bars(1);
    nap();
    for (i = 0; i < 12u; i++) {
        ask(CMD_DROP, 5);
        subs(1u + i % 5u);               /* (sooner than its length, and later) */
    }
    subs(key_blocks() + 4u);
    settled("twelve of one key");
    NEED(ons >= 12, "twelve presses were %ld notes", ons);

    doing = "a handful of keys while it naps";
    tune_up(7, 13);
    bars(1);
    nap();
    was = ons;
    for (i = 0; i < 10u; i++)
        ask(CMD_DROP, 2u + i);
    subs(2);
    NEED(ons - was == 10 && held() == 10u, "ten keys at once: %ld notes, %u on", ons - was, (unsigned)held());
    subs(key_blocks() + 2u);
    settled("ten keys at once");

    doing = "a note from outside while it naps";
    tune_up(7, 14);
    bars(1);
    nap();
    visit_from = NOTES_ALL;
    was = ons;
    play_visit(9u | 0x90u << 8 | 64u << 16 | 100u << 24, PORT_TRS);
    subs(2);
    NEED(ons == was + 1, "a note from outside sent %ld notes", ons - was);
    play_visit(8u | 0x80u << 8 | 64u << 16, PORT_TRS);          /* (its own note-off is read and dropped: its length is a ball's) */
    subs(key_blocks() + 2u);
    settled("a note from outside");

    /* ------------------------------------------------------------------------ a key and PLAY in the same block --- */
    doing = "a key, then PLAY to stop, in one block";
    tune_up(7, 15);
    bars(2);
    ask(CMD_DROP, 6);
    ask(CMD_PLAY, 0);
    subs(1);
    NEED(!mus.playing, "it did not stop");
    subs(key_blocks() + 4u);
    NEED(!held(), "%u notes still on after a key and a stop in one block", (unsigned)held());
    NEED(!twice && !stray, "%ld twice, %ld offs for no note", twice, stray);

    doing = "PLAY to stop, then a key, in one block";
    tune_up(7, 16);
    bars(2);
    ask(CMD_PLAY, 0);
    ask(CMD_DROP, 6);
    subs(1);
    NEED(!mus.playing && held() == 1u, "a stop and a key: playing %u, %u on", mus.playing, (unsigned)held());
    subs(key_blocks() + 4u);
    NEED(!held() && !twice && !stray, "%u notes still on, %ld twice, %ld for no note", (unsigned)held(), twice, stray);

    doing = "stop and start and stop, with keys between";
    tune_up(7, 17);
    bars(2);
    for (i = 0; i < 20u; i++) {
        ask(CMD_DROP, 3u + i % 9u);
        ask(CMD_PLAY, i & 1u);
        subs(1u + i % 4u);
        ask(CMD_DROP, 4u + i % 7u);
        subs(1u + i % 3u);
    }
    ask(CMD_PLAY, 0);
    subs(key_blocks() + 6u);
    NEED(!mus.playing && !held() && !twice && !stray, "%u notes still on, %ld twice, %ld offs for no note", (unsigned)held(), twice, stray);

    doing = "a key while it naps, and PLAY before its note is over";
    tune_up(7, 18);
    bars(1);
    nap();
    k = (uint32_t)music_note(&mus, 5);
    ask(CMD_DROP, 5);
    subs(2);
    ask(CMD_PLAY, 1);
    for (i = 0; i < 400u && on[0][k]; i++)
        sub();
    NEED(mus.playing && !on[0][k] && !stray && !twice && i <= key_blocks(), "the key's note over a PLAY: on %d after %u blocks, %ld twice, %ld for no note", on[0][k], (unsigned)i, twice, stray);

    /* -------------------------------------------------------------------------------- a slow or full computer --- */
    doing = "no room when the note is due to be let go";
    tune_up(7, 19);
    bars(1);
    nap();
    ask(CMD_DROP, 5);
    subs(2);
    space = 0;
    subs(key_blocks() + 20u);
    NEED(held() == 1u, "with no room it was let go anyway: %u on", (unsigned)held());
    space = 64;
    subs(2);
    settled("room again");

    doing = "no room when the key is pressed";
    tune_up(7, 20);
    bars(1);
    nap();
    space = 3;                            /* (less than a note needs to be sure of being let go: it is not sent at all) */
    was = ons;
    ask(CMD_DROP, 5);
    subs(key_blocks() + 4u);
    NEED(ons == was && !held(), "a key with no room: %ld notes, %u on", ons - was, (unsigned)held());
    space = 64;
    subs(4);
    settled("no room at the press");

    doing = "the cable out and in again while a note is on";
    tune_up(7, 21);
    bars(1);
    nap();
    ask(CMD_DROP, 5);
    subs(2);
    link_ = 2;                           /* (a computer, just plugged in: it is told all notes off on every channel, and nothing is owed it) */
    subs(key_blocks() + 4u);
    NEED(!held() && !stray, "after the cable: %u on, %ld offs for no note", (unsigned)held(), stray);

    /* -------------------------------------------------------------------------------- whose clock it is --- */
    doing = "the clock";
    tune_up(7, 22);
    bars(2);
    was = clocks;
    bars(4);
    NEED(clocks - was == 4 * 4 * 24, "four bars playing: %ld clocks", clocks - was);
    ask(CMD_PLAY, 0);
    subs(4);
    was = clocks, k = (uint32_t)starts;
    NEED(stops == 1, "%ld Stops for one stop", stops);
    for (i = 0; i < 40u; i++) {
        ask(CMD_DROP, 2u + i % 12u);
        subs(9);
    }
    subs(key_blocks() + 4u);
    NEED(clocks == was && starts == (long)k && stops == 1 && !others, "napping with keys: %ld clocks, %ld Starts, %ld Stops, %ld other messages", clocks - was, starts - (long)k, stops, others);
    settled("napping with keys");
    tick = mus.now;
    ask(CMD_PLAY, 1);
    subs(1);
    bars(1);
    NEED(mus.playing && starts == (long)k + 1 && (int32_t)(mus.now - tick) > 0, "PLAY again: %ld Starts", starts - (long)k);

    doing = "following somebody else's clock";
    tune_up(7, 23);
    bars(1);
    play_led(0xFA, PORT_TRS);
    for (i = 0; i < 24u * 8u; i++) {     /* two bars of their clock, at about our tempo */
        play_led(0xF8, PORT_TRS);
        subs(7);
    }
    NEED(led && mus.playing, "it does not follow: led %u, playing %u", led, mus.playing);
    was = clocks;
    ask(CMD_DROP, 5);
    play_led(0xFC, PORT_TRS);            /* their Stop, in the same block as a key */
    subs(1);
    ask(CMD_DROP, 7);
    subs(key_blocks() * 2u + 8u);
    NEED(!mus.playing && !held() && !twice && !stray, "their Stop and two keys: playing %u, %u on, %ld twice, %ld for no note", mus.playing, (unsigned)held(), twice, stray);
    NEED(clocks == was && !stops, "led: %ld clocks and %ld Stops of our own", clocks - was, stops);
    play_led(0xFA, PORT_TRS);
    ask(CMD_DROP, 5);
    for (i = 0; i < 24u * 4u; i++) {
        play_led(0xF8, PORT_TRS);
        subs(7);
    }
    NEED(mus.playing && !twice && !stray && clocks == was, "their Start again: playing %u, %ld twice, %ld for no note, %ld clocks of ours", mus.playing, twice, stray, clocks - was);

    if (fails)
        printf("%d FAILED\n", fails);
    else
        printf("notes over MIDI: a key while it naps is let go after its own length, as long as it sounds inside, with nobody pressing PLAY and the music not moved on;\n"
               "  the same key again and again, ten at once, a note from outside; a key and PLAY in one block, either way round; stops and starts with keys between;\n"
               "  a computer with no space, then space; the cable out and in; no clock, Start or Stop of ours while it naps, and none at all while somebody else leads\n");
    return fails != 0;
}

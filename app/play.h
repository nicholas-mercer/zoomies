/* SPDX-License-Identifier: GPL-3.0-only */
/* The music playing the sound. play_render runs in the audio interrupt and owns the music; the main loop asks for
 * things through a queue and looks at a copy. */
#pragma once
#include "plat.h"
#include "vibes.h"

enum { CMD_DROP, CMD_SEED, CMD_VIBE, CMD_ZOOM, CMD_PLAY, CMD_OCTAVE, CMD_TEMPO, CMD_KEY, CMD_MOOD,
       CMD_SWING, CMD_CATCH, CMD_CHAOS, CMD_TOY, CMD_CALL, CMD_CHARGE, CMD_SONG, CMD_BED, CMD_HOOK };
typedef struct { uint8_t what; uint32_t v; } cmd_t;
#define CMD_Q 64u                        /* a power of two */

static music_t mus;
static volatile cmd_t cmd_q[CMD_Q];
static volatile uint32_t cmd_w, cmd_r;
static volatile uint32_t play_seq;       /* goes up with every block: a copy taken across one is taken again */
static uint32_t play_frac, play_bpm10 = 1200;
static uint8_t chord_gone;

/* ---------------------------------------------------------------- MIDI --- */
/* Everyone plays out over USB on a channel of their own (1 Pancake and your yarn, 2 Zed, 3 G, 4 Mr. Pickles), with a clock.
 * The FM-1's jack is an in only: a drum machine there, or a computer, can lead instead, and then no clock is sent back. */
#define OWED 16u
static struct { uint8_t note, ch; uint16_t left; } owed[OWED];   /* the note-offs to come, in ticks; ch 0xFF: none */
static uint8_t start_due;                /* Start goes out on the next bar, so what follows us counts the same bars */
static uint32_t link;
static volatile uint8_t led;             /* following a clock that comes in */
static uint32_t led_at, led_n, led_from, led_quiet, play_block;
static int32_t led_err;
static volatile uint8_t play_said;       /* 1: a Start came in, 2: a Stop; the main loop takes it */

static void midi(uint32_t st, uint32_t a, uint32_t b)
{
    plat_midi_send(((st >= 0xF0u ? 0x0Fu : st >> 4) | st << 8 | a << 16 | b << 24), TO_USB);
}

static void midi_off(uint32_t i)
{
    midi(0x80u | owed[i].ch, owed[i].note, 0);
    owed[i].ch = 0xFF;
}

static void midi_all_off(uint32_t ch)    /* 16: everyone */
{
    uint32_t i;
    for (i = 0; i < OWED; i++)
        if (owed[i].ch != 0xFFu && (ch > 15u || owed[i].ch == ch))
            midi_off(i);
}

static void midi_note(uint32_t ch, uint32_t note, uint32_t vel, uint32_t ticks)
{
    uint32_t i, at = OWED, busy = 0;
    for (i = 0; i < OWED; i++) {
        if (owed[i].ch == ch && owed[i].note == note)
            midi_off(i);                 /* the same note again: let go first */
        if (owed[i].ch == 0xFFu)
            at = i;
        else
            busy++;
    }
    if (at == OWED || plat_midi_out_room(TO_USB) < busy + 4u)
        return;                          /* never a note that could not be let go of */
    midi(0x90u | ch, note, vel ? vel : 1u);
    owed[at].ch = (uint8_t)ch;
    owed[at].note = (uint8_t)note;
    owed[at].left = (uint16_t)ticks;
}

static void midi_tick(void)              /* before each tick of the music */
{
    uint32_t i;
    if (link != plat_midi_out_link()) {  /* a computer, just plugged in */
        link = plat_midi_out_link();
        start_due = 1;
    }
    if (led) {
        start_due = 1;                   /* (for when we lead again) */
    } else if (start_due && mus.now % (16u * MUS_TICKS) == 0u) {
        midi(0xFA, 0, 0);
        start_due = 0;
    }
    for (i = 0; i < OWED; i++)
        if (owed[i].ch != 0xFFu && owed[i].left != 0xFFFFu && !owed[i].left--)
            midi_off(i);
    if (!led && mus.now % (MUS_TICKS / 6u) == 0u)
        midi(0xF8, 0, 0);                /* 24 a beat */
}

static struct { int8_t deg[MUS_STEPS]; uint8_t rank[MUS_STEPS]; } hook_in;       /* the hook CMD_HOOK brings: filled first */

static int play_ask(uint32_t what, uint32_t v)       /* main loop; 0 when the queue is full */
{
    if (cmd_w - cmd_r >= CMD_Q)
        return 0;
    cmd_q[cmd_w % CMD_Q].what = (uint8_t)what;
    cmd_q[cmd_w % CMD_Q].v = v;
    cmd_w++;
    return 1;
}

static void play_look(music_t *to)       /* main loop: the music as it is now, whole */
{
    uint32_t s;
    do {
        s = play_seq;
        memcpy(to, &mus, sizeof mus);
    } while (s != play_seq);
}

static void play_vibe(const vibe_t *v)  /* its feel and its sound; key, mood and tempo are asked for apart: they may be yours */
{
    mus.feel = v->feel;
    mus.bass = v->bass;
    snd_vibe(&v->snd);
}

static void play_tempo(uint32_t bpm10)
{
    play_bpm10 = bpm10;
    snd_tempo(bpm10);
}

static uint8_t play_root(uint32_t key) { return (uint8_t)(key > 6u ? 36u + key : 48u + key); }     /* 43 .. 54 */

static void play_init(uint32_t seed, uint32_t vibe)
{
    uint32_t i;
    for (i = 0; i < OWED; i++)
        owed[i].ch = 0xFF;
    start_due = 1;
    snd_init();
    music_init(&mus, seed);
    play_vibe(&VIBES[vibe]);
    mus.root = play_root(VIBES[vibe].key);
    mus.mood = VIBES[vibe].mood;
    mus.swing = VIBES[vibe].swing;
    play_tempo(VIBES[vibe].bpm10);
    music_seed(&mus, seed);              /* again, in this vibe's feel */
}

static void play_resting(void)           /* those in bed let go of what they hold */
{
    if (!music_awake(&mus, WHO_PICKLES)) {
        snd_chord_off();
        midi_all_off(3);
    } else if (chord_gone) {
        music_chord(&mus);
    }
    chord_gone = !music_awake(&mus, WHO_PICKLES);
    if (!music_awake(&mus, WHO_G)) {
        snd_bass_off();
        midi_all_off(2);
    }
}

static void play_cmds(void)
{
    while (cmd_r != cmd_w) {
        uint32_t what = cmd_q[cmd_r % CMD_Q].what, v = cmd_q[cmd_r % CMD_Q].v;
        cmd_r++;
        switch (what) {
        case CMD_DROP: music_drop(&mus, v); break;
        case CMD_SEED: music_seed(&mus, v); break;
        case CMD_VIBE: play_vibe(&VIBES[v % NVIBES]); break;
        case CMD_ZOOM: mus.zoom = (uint8_t)v; break;
        case CMD_OCTAVE: mus.octave = (int8_t)((int32_t)v - 2); break;
        case CMD_TEMPO: play_tempo(v); break;
        case CMD_KEY: mus.root = play_root(v); break;
        case CMD_MOOD: mus.mood = (uint8_t)v; break;
        case CMD_SWING: mus.swing = (uint8_t)v; break;
        case CMD_CATCH:
            mus.caught = (uint8_t)v;
            if (v)
                music_settle(&mus);      /* what you caught is what Zed keeps them to, once it is let go */
            break;
        case CMD_CHAOS: mus.chaos[v >> 8 & 3u] = (uint8_t)v; break;
        case CMD_TOY: music_toy(&mus, v); break;
        case CMD_CALL:
            music_call(&mus, v & 3u);
            play_resting();
            break;
        case CMD_BED: mus.bed = (uint8_t)v; play_resting(); break;
        case CMD_HOOK: {
            uint32_t i;
            for (i = 0; i < MUS_STEPS; i++) {
                mus.hook[i].deg = hook_in.deg[i];
                mus.hook[i].rank = hook_in.rank[i];
            }
            music_settle(&mus);
            break;
        }
        case CMD_CHARGE: music_charge(&mus); break;
        case CMD_SONG:
            mus.song = (uint8_t)v;
            mus.section = v ? 1 : 0;
            mus.part_bar = mus.now / (16u * MUS_TICKS);
            mus.out = 0;
            break;
        case CMD_PLAY:
            if (mus.playing && !v && !led)
                midi(0xFC, 0, 0);
            if (!mus.playing && v)
                start_due = 1;
            mus.playing = (uint8_t)v;
            if (!v) {
                snd_rest();
                midi_all_off(16);
            }
            break;
        default: break;
        }
    }
}

static void play_events(void)
{
    uint32_t i;
    for (i = 0; i < mus.nev; i++) {
        const mevent_t *e = &mus.ev[i];
        float vel = (float)e->vel / 127.0f;
        switch (e->kind) {
        case EV_NOTE: midi_note(0, e->note, e->vel, MUS_TICKS * 5u / 4u); break;
        case EV_SPARK: midi_note(1, e->note, e->vel, MUS_TICKS * 3u / 4u); break;
        case EV_BASS: midi_note(2, e->note, e->vel, e->arg * MUS_TICKS * 7u / 8u); break;
        case EV_CHORD:
            if (!e->arg)
                midi_all_off(3);
            midi_note(3, e->note, e->vel, 0xFFFF);
            break;
        case EV_HUSH: midi_all_off(16); break;
        default: break;
        }
        switch (e->kind) {
        case EV_NOTE: snd_note(e->note, vel, (float)e->arg / 127.0f, 0); break;
        case EV_SPARK: snd_note(e->note, vel, (float)e->arg / 127.0f, 1); break;
        case EV_BASS: snd_bass(e->note, vel, (float)e->arg * 0.85f * 150.0f / (float)play_bpm10); break;
        case EV_CHORD: snd_chord(e->arg, e->note); break;
        case EV_RISE: snd_rise((float)e->arg * 150.0f / (float)play_bpm10); break;
        case EV_HUSH: snd_hush(); break;
        case EV_SLAM: snd_slam(e->note); break;
        default: snd_beat();
        }
    }
    mus.nev = 0;
}

/* a clock from outside: 24 a beat, 4 of our ticks each. Its messages are read once a block, so a single one says little:
 * the tempo comes from a beat of them, and where we are in the beat is steered, never jumped */
static void play_led(uint32_t st)
{
    if (st == 0xF8u) {
        uint32_t beat = 24u;
        led_quiet = 0;
        if (!led_n++)
            led_from = play_block;
        if (led_n > beat && (led_n - 1u) % beat == 0u) {
            uint32_t blocks = play_block - led_from;     /* since the first: the longer it runs the surer it is */
            uint32_t beats = (led_n - 1u) / beat;
            if (blocks) {                                /* bpm10 = beats * 600 / (blocks * 256 / 44100) */
                uint32_t t = beats * 103360u / blocks;
                if (t >= 300u && t <= 3000u)
                    play_tempo(t);
            }
            led = 1;
            if (beats >= 8u) {                           /* and starts again, to go along with a tempo that changes */
                led_n = 1;
                led_from = play_block;
            }
        }
        led_at += 4u;
        led_err = (int32_t)(led_at - mus.now);
        if (led_err > 48 || led_err < -48) {             /* half a beat out: it was never together. This is the beat now */
            led_at = mus.now;
            led_err = 0;
        }
    } else if (st == 0xFAu || st == 0xFBu) {
        if (st == 0xFAu)
            music_top(&mus);
        play_frac = 0;
        led_at = mus.now - 4u;                           /* the first clock after Start is the downbeat */
        led_n = 0;
        mus.playing = 1;
        play_said = 1;
    } else if (st == 0xFCu) {
        mus.playing = 0;
        snd_rest();
        midi_all_off(16);
        play_said = 2;
    }
}

static void play_render(int32_t *lr, uint32_t n, float gain)
{
    /* ticks in SND_SUB frames, in 1/65536: bpm / 60 * 96 ticks a second, so bpm10 * 7.60871 (no 64-bit divide: the
     * FM-1 has none to spare in the audio interrupt) */
    uint32_t inc = play_bpm10 * 498645u >> 16, i;
    play_block++;
    if (led || led_n) {
        if (++led_quiet > 172u) {        /* a second without: on our own again, at the tempo it had */
            led = 0;
            led_n = 0;
        } else if (led) {
            inc = (uint32_t)((int32_t)inc + (int32_t)(inc >> 7) * (led_err > 12 ? 12 : led_err < -12 ? -12 : led_err));
        }
    }
    play_seq++;
    play_cmds();
    play_events();
    for (i = 0; i < n; i += SND_SUB) {
        play_frac += inc;
        while (play_frac >= 65536u) {
            play_frac -= 65536u;
            if (mus.playing)
                midi_tick();
            music_tick(&mus);
            play_events();
        }
        snd_render(lr + 2u * i, SND_SUB, gain);
    }
    play_seq++;
}

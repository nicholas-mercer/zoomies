/* SPDX-License-Identifier: GPL-3.0-only */
/* The music playing the sound. play_render runs in the audio interrupt and owns the music; the main loop asks for
 * things through a queue and looks at a copy. */
#pragma once
#include "vibes.h"

enum { CMD_DROP, CMD_SEED, CMD_VIBE, CMD_ZOOM, CMD_PLAY, CMD_OCTAVE };
typedef struct { uint8_t what; uint32_t v; } cmd_t;
#define CMD_Q 32u                        /* a power of two */

static music_t mus;
static volatile cmd_t cmd_q[CMD_Q];
static volatile uint32_t cmd_w, cmd_r;
static volatile uint32_t play_seq;       /* goes up with every block: a copy taken across one is taken again */
static uint32_t play_frac, play_bpm10 = 1200;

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

static void play_vibe(const vibe_t *v)
{
    mus.mood = v->mood;
    mus.root = v->root;
    play_bpm10 = v->bpm10;
    snd_tempo(v->bpm10);
    snd_vibe(&v->snd);
}

static void play_init(uint32_t seed, uint32_t vibe)
{
    snd_init();
    music_init(&mus, seed);
    play_vibe(&VIBES[vibe]);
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
        case CMD_PLAY:
            mus.playing = (uint8_t)v;
            if (!v)
                snd_bass_off();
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
        if (e->kind == EV_NOTE)
            snd_note(e->note, (float)e->vel / 127.0f, (float)e->pan / 127.0f);
        else if (e->kind == EV_BASS)
            snd_bass(e->note);
        else
            snd_beat();
    }
    mus.nev = 0;
}

static void play_render(int32_t *lr, uint32_t n, float gain)
{
    /* ticks in SND_SUB frames, in 1/65536: bpm / 60 * 96 ticks a second, so bpm10 * 7.60871 (no 64-bit divide: the
     * FM-1 has none to spare in the audio interrupt) */
    uint32_t inc = play_bpm10 * 498645u >> 16, i;
    play_seq++;
    play_cmds();
    play_events();
    for (i = 0; i < n; i += SND_SUB) {
        play_frac += inc;
        while (play_frac >= 65536u) {
            play_frac -= 65536u;
            music_tick(&mus);
            play_events();
        }
        snd_render(lr + 2u * i, SND_SUB, gain);
    }
    play_seq++;
}

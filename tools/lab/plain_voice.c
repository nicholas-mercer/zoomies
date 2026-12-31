/* SPDX-License-Identifier: GPL-3.0-only */
/* Another sound behind sound.h, for the lab and never for an FM-1: a sine for each note, exactly as long as it was asked to be, exactly in tune, no effects.
 * It is here for two reasons. What the music asks can be measured without a real voice in the way: start, length and pitch are known to the frame. And it shows that sound.h
 * is all a voice has to be: nothing in music/ or play.h knows which one it has. (docs/design-by-playing/SOUND.md) */
#include <math.h>
#include <string.h>
#include "sound/sound.h"

#define NV 11u                           /* six, the bass, three for the chord, and one to spare */
#define RAMP 88.0                        /* frames up and down: 2 ms, so that it doesn't click */
static struct { double ph, inc, amp, level, left; uint32_t note; } v[NV];

static void start(uint32_t i, uint32_t note, double level, double secs)
{
    v[i].note = note, v[i].inc = 440.0 * pow(2, ((double)note - 69) / 12) / 44100, v[i].level = level, v[i].left = secs * 44100;
    v[i].ph = v[i].amp > 0 ? v[i].ph : 0;
}
void snd_init(void) { snd_silence(); }
void snd_silence(void) { memset(v, 0, sizeof v); }
void snd_vibe(const snd_vibe_t *p) { (void)p; }
void snd_set(uint32_t p, float x) { (void)p, (void)x; }
void snd_tempo(uint32_t b) { (void)b; }
void snd_note(uint32_t note, float vel, float pan, int spark, float secs)
{
    uint32_t i, at = 0;
    (void)pan, (void)spark;
    for (i = 1; i < SND_VOICES; i++)     /* whoever has let go; or whoever will first */
        at = v[i].left < v[at].left ? i : at;
    start(at, note, 0.12 * vel, secs);
}
void snd_bass(uint32_t note, float vel, float secs) { start(6, note, 0.2 * vel, secs); }
void snd_chord(uint32_t which, uint32_t note, float vel) { if (which < 3u) start(7u + which, note, 0.08 * vel, 1e9); }
void snd_bass_off(void) { v[6].left = 0; }
void snd_chord_off(void) { v[7].left = v[8].left = v[9].left = 0; }
void snd_rest(void) { uint32_t i; for (i = 0; i < NV; i++) v[i].left = 0; }
void snd_beat(void) {}
void snd_rise(float s) { (void)s; }
void snd_hush(void) {}
void snd_slam(uint32_t n) { (void)n; }
void snd_dive(int on) { (void)on; }
void snd_voices(uint32_t n) { (void)n; }
float snd_wave(float t, float s) { (void)s; return (float)sin(2 * M_PI * t); }
float snd_curl(float x, float a, float b) { (void)a, (void)b; return x; }
float snd_limiting(void) { return 1; }
void snd_scope(int8_t *out) { memset(out, 0, SND_SCOPE); }
void snd_probe(snd_probe_t *to)
{
    uint32_t i;
    memset(to, 0, sizeof *to);
    to->limit = 1;
    for (i = 0; i < SND_VOICES; i++)
        to->voice[i] = (snd_gate_t){(float)v[i].note, (float)v[i].amp, (float)(v[i].left / 44100), 0};
    to->bass = (snd_gate_t){(float)v[6].note, (float)v[6].amp, (float)(v[6].left / 44100), 0};
    to->chord = (snd_gate_t){0, (float)v[7].amp, v[7].left > 0, 0};
}
void snd_render(int32_t *lr, uint32_t n, float gain)
{
    uint32_t i, j;
    for (j = 0; j < n; j++) {
        double x = 0;
        for (i = 0; i < NV; i++) {
            double to = v[i].left > 0 ? v[i].level : 0, by = 0.2 / RAMP;
            v[i].left -= 1;
            v[i].amp += to > v[i].amp ? fmin(by, to - v[i].amp) : -fmin(by, v[i].amp - to);
            if (v[i].amp <= 0)
                continue;
            x += v[i].amp * sin(2 * M_PI * v[i].ph);
            v[i].ph += v[i].inc;
            v[i].ph -= v[i].ph >= 1;
        }
        lr[2 * j] = lr[2 * j + 1] = (int32_t)(x * gain * 8300000.0);
    }
}
#ifdef SND_TIMED                         /* (from 1.8.0 on. Nobody bends this voice) */
void snd_lean(uint32_t what, float amount) { (void)what, (void)amount; }
void snd_timed(uint32_t mask) { (void)mask; }
void snd_where(uint32_t tick, float part, int playing) { (void)tick, (void)part, (void)playing; }
#endif

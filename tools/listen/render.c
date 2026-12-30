/* SPDX-License-Identifier: GPL-3.0-only */
/* To hear it: the real play.h and the real sound.c, as the FM-1 has them, into a WAV. No limiter, no makeup: what differs between two of them is the music.
 *   render out=NAME.wav [seed=1] [vibe=0] [secs=30] [from=0] [zoom= key= mood= bpm= swing= pN=] [song=0] [flat=1] [plain=1] [do=BAR:WHAT:N[:N],...]
 *     from=0,600 out=x-%u.wav: several in one go, seconds in, named by the minute. What comes before is played and not written
 *     plain=1: not our sound, but a plain voice that hears only the MIDI that goes out: what somebody else's synth would be told. It is the same for every build
 *     shuffle=1 (with plain=1): a control. Each part's own notes, in any order, and late by anything up to half a bar
 *     flat=1: nobody has a place or an accent of their own (music.h). sound=VIBE: that one's sound under this one's music
 *     do=: gestures, at a bar (4 or 4.5): tangle:PART:N, leash:PART:N (PART 4: everybody), catch:0|1, key:0..15, note:MIDI, call:WHO, drop, zoom:N */
#include "tune.h"
#include "play.h"
#include <math.h>

/* the plain voice: rounded, a little decay, as loud as the velocity says */
#define VOICES 24u
static struct { double at, step, amp, env, let; uint8_t on, ch, note; } voice[VOICES];
static uint32_t oldest;
static int shuffled;                     /* the control */
static struct { uint32_t in; uint8_t ch, note, vel; } later[64];
static uint8_t pool[16][32];
static uint32_t pooled[16];
static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 4) % n; }
static void strike(uint32_t ch, uint32_t note, uint32_t vel)
{
    uint32_t i;
    for (i = 0; i < VOICES && voice[(oldest + i) % VOICES].env > 1e-4; i++)
        ;
    oldest += i % VOICES;
    i = oldest++ % VOICES;
    voice[i].at = 0, voice[i].step = 440.0 * pow(2, ((double)note - 69) / 12) / 44100, voice[i].amp = pow(vel / 127.0, 1.6) * (ch == 3u ? 0.07 : ch == 1u ? 0.10 : 0.17);
    voice[i].env = 1, voice[i].let = 0, voice[i].on = (uint8_t)!shuffled, voice[i].ch = (uint8_t)ch, voice[i].note = (uint8_t)note;
}
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    uint32_t st = p >> 8 & 0xF0u, ch = p >> 8 & 15u, note = p >> 16 & 127u, vel = p >> 24 & 127u, i;
    (void)to;
    if ((p >> 8 & 0xFFu) >= 0xF0u)
        return;
    if (st == 0x90u && vel) {
        if (shuffled) {
            pool[ch][pooled[ch]++ & 31u] = (uint8_t)note;
            for (i = 0; i < 63u && later[i].in; i++)
                ;
            later[i].in = 1u + rnd(8) * 22u, later[i].ch = (uint8_t)ch, later[i].vel = (uint8_t)vel;       /* (22 blocks: about a sixteenth) */
            later[i].note = pool[ch][rnd(pooled[ch] < 32u ? pooled[ch] : 32u)];
        } else
            strike(ch, note, vel);
    } else if (st == 0x80u || st == 0x90u)
        for (i = 0; i < VOICES; i++)
            if (voice[i].on && voice[i].ch == ch && voice[i].note == note)
                voice[i].on = 0;
}
static double plainly(void)
{
    double s = 0;
    uint32_t i;
    for (i = 0; i < VOICES; i++)
        if (voice[i].env > 1e-4) {
            double w = 2 * M_PI * voice[i].at;
            s += voice[i].amp * voice[i].env * (sin(w) + 0.25 * sin(2 * w) + 0.11 * sin(3 * w)) * (voice[i].let < 1 ? voice[i].let : 1);
            voice[i].let += 1 / 130.0;
            voice[i].at += voice[i].step;
            voice[i].at -= voice[i].at >= 1;
            voice[i].env *= voice[i].on ? 0.99998 : shuffled ? 0.9999 : 0.9994;
        }
    return s;
}

static void le(FILE *f, uint32_t v, uint32_t n) { while (n--) { fputc((int)(v & 255u), f); v >>= 8; } }
static int argn;
static char **args;
static const char *arg(const char *name, const char *none)
{
    int i;
    size_t n = strlen(name);
    for (i = 1; i < argn; i++)
        if (!strncmp(args[i], name, n) && args[i][n] == '=')
            return args[i] + n + 1;
    return none;
}
static int num(const char *name, int none) { const char *a = arg(name, 0); return a ? atoi(a) : none; }

static const char *next_do;
static void gestures(void)
{
    char what[12];
    double bar;
    int a, b, got;
    while (next_do && *next_do && (got = sscanf(next_do, "%lf:%11[a-z]:%d:%d", &bar, what, &a, &b)) >= 2 && (double)mus.now >= bar * BAR) {
        if (got < 3)
            a = 0;
        if (!strcmp(what, "catch")) play_ask(CMD_CATCH, (uint32_t)a);
        if (!strcmp(what, "key")) play_ask(CMD_DROP, (uint32_t)a);
        if (!strcmp(what, "call")) play_ask(CMD_CALL, (uint32_t)a);
        if (!strcmp(what, "drop")) play_ask(CMD_CHARGE, 0);
        if (!strcmp(what, "zoom")) play_ask(CMD_ZOOM, (uint32_t)a);
#ifndef BASELINE
        if (!strcmp(what, "tangle")) play_ask(CMD_TANGLE, (uint32_t)a << 8 | (uint32_t)b);
        if (!strcmp(what, "leash")) play_ask(CMD_LEASH, (uint32_t)a << 8 | (uint32_t)b);
        if (!strcmp(what, "note")) play_visit(9u | 0x90u << 8 | (uint32_t)a << 16 | 100u << 24, 0);
#endif
        next_do = strchr(next_do, ',');
        next_do = next_do ? next_do + 1 : 0;
    }
}

static int plain;
static void block(int32_t *lr)
{
    uint32_t i;
    gestures();
    for (i = 0; i < 64u; i++)
        if (later[i].in && !--later[i].in)
            strike(later[i].ch, later[i].note, later[i].vel);
    play_render(lr, 256, 1.0f);
    for (i = 0; plain && i < 256u; i++)
        lr[2u * i] = lr[2u * i + 1u] = (int32_t)(plainly() * 8388607.0);
}

int main(int argc, char **argv)
{
    static int32_t lr[512];
    creation_t c;
    uint32_t i, blocks, skip, b = 0, vibe, sound;
    char *from, froms[200], knob[8];
    argn = argc, args = argv;
    if (!arg("out", 0))
        return 2;
    vibe = (uint32_t)num("vibe", 0) % NVIBES;
    sound = (uint32_t)num("sound", (int)vibe) % NVIBES;
    tune_creation(&c, (uint32_t)num("seed", 1), vibe);
    c.zoom = (uint8_t)num("zoom", c.zoom);
    c.key = (uint8_t)num("key", c.key);
    c.mood = (uint8_t)num("mood", c.mood);
    c.bpm10 = (uint16_t)num("bpm", c.bpm10);
    c.swing = (uint8_t)num("swing", c.swing);
    memcpy(c.p, THE_PROFILE(sound)->p, P_TANGLE);
    for (i = 0; i < NPARAM; i++) {
        snprintf(knob, sizeof knob, "p%u", (unsigned)i);
        c.p[i] = (uint8_t)num(knob, c.p[i]);
    }
    plain = num("plain", 0);
    shuffled = num("shuffle", 0);
    next_do = arg("do", 0);
    blocks = (uint32_t)num("secs", 30) * 44100u / 256u;
    play_init(c.ph.seed, c.vibe);
    play_become(&c);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)c.p[i] / 100.0f);
    play_cmds();
    snd_vibe(&THE_PROFILE(sound)->snd);
    if (!num("song", 1))
        music_song(&mus, 0);
#ifndef BASELINE
    mus.flat = (uint8_t)num("flat", 0);
#endif
    music_top(&mus);
    snprintf(froms, sizeof froms, "%s", arg("from", "0"));
    for (from = strtok(froms, ","); from; from = strtok(0, ",")) {
        char name[300];
        double sum = 0, peak = 0, held = 0;
        uint32_t n = 0, end;
        FILE *f;
        snprintf(name, sizeof name, arg("out", ""), (unsigned)atoi(from) / 60u);
        f = fopen(name, "wb");
        if (!f)
            return 2;
        skip = (uint32_t)atoi(from) * 44100u / 256u;
        for (end = skip + blocks; b < skip; b++)
            block(lr);
        fwrite("RIFF", 1, 4, f), le(f, 36u + blocks * 1024u, 4), fwrite("WAVEfmt ", 1, 8, f), le(f, 16, 4), le(f, 1, 2), le(f, 2, 2), le(f, 44100, 4), le(f, 176400, 4), le(f, 4, 2), le(f, 16, 2);
        fwrite("data", 1, 4, f), le(f, blocks * 1024u, 4);
        for (; b < end; b++) {
            block(lr);
            held += snd_limiting() < 0.89f;          /* a decibel or more */
            for (i = 0; i < 512u; i++) {
                double x = lr[i] / 256.0;            /* 24 bits to 16 */
                sum += x * x, n++;
                peak = fabs(x) > peak ? fabs(x) : peak;
                x = x > 32767 ? 32767 : x < -32768 ? -32768 : x;
                le(f, (uint32_t)(int32_t)lrint(x) & 0xFFFFu, 2);
            }
        }
        fclose(f);
#ifndef BASELINE
        if (mus.mine)
            printf("%s: the tune is one that was thrown in\n", name);
#endif
        printf("%s: rms %.1f dB, peak %.1f dB, limiter at work %.0f%% of the time\n", name, 10 * log10(sum / n / 32768 / 32768 + 1e-12), 20 * log10(peak / 32768 + 1e-9), plain ? 0 : 100 * held / blocks);
    }
    return 0;
}

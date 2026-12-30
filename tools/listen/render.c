/* SPDX-License-Identifier: GPL-3.0-only */
/* To hear it: the real play.h and the real sound.c, as the FM-1 has them, into a WAV. No limiter, no makeup: what differs between two of them is the music.
 *   render out=NAME.wav [engine=1] [seed=1] [vibe=0] [secs=30] [from=0]
 *     from=0,600,1200 out=x-%u.wav: several in one go, seconds in, named by the minute. What comes before is played and not written
 *     look=0: the vibes as they were to 1.2.4-beta1, and in the first living band. sound=VIBE: that one's sound and knobs under this one's music. key= bpm= mood= swing= zoom=: instead of the vibe's own, to compare two at the same
 *     p12=40: a knob. trim=60: the vibe's trim, in % of what it is. dive=1: under water. up=1: everything G plays an octave higher, which is not in the instrument (line.sh). forge=0 first | 1 best | 2 bank: where its two tunes come from (forge.h) */
#include "forge.h"
#define snd_bass(note, vel, secs) snd_bass((note) + 12u * g_up, vel, secs)
static unsigned g_up;
#include "../../app/play.h"
#undef snd_bass
#include <math.h>

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { (void)p, (void)to; }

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

int main(int argc, char **argv)
{
    static int32_t lr[512];
    creation_t c;
    snd_vibe_t snd;
    uint32_t i, blocks, skip, b = 0, vibe, sound, look;
    char *from, froms[200], knob[8];
    argn = argc, args = argv;
    if (!arg("out", 0))
        return 2;
    vibe = (uint32_t)num("vibe", 0) % NVIBES;
    look = num("engine", 1) ? (uint32_t)num("look", LOOK_NOW) % NLOOKS : LOOK_FIRST;
    sound = (uint32_t)num("sound", (int)vibe) % NVIBES;
    tune_creation(&c, (uint32_t)num("seed", 1), vibe, (uint32_t)num("engine", 1) % NENGINES, look);
    c.zoom = (uint8_t)num("zoom", c.zoom);
    c.key = (uint8_t)num("key", c.key);
    c.mood = (uint8_t)num("mood", c.mood);
    c.bpm10 = (uint16_t)num("bpm", c.bpm10);
    c.swing = (uint8_t)num("swing", c.swing);
    memcpy(c.p, profile(look, sound)->p, P_TANGLE);
    for (i = 0; i < NPARAM; i++) {
        snprintf(knob, sizeof knob, "p%u", (unsigned)i);
        c.p[i] = (uint8_t)num(knob, c.p[i]);
    }
    creation_fresh(&c, profile(look, vibe)->feel);
    if (arg("forge", 0)) {
        mind_t mind;
        uint32_t how = (uint32_t)num("forge", 1) % 3u;
        if (how == 2u)
            bank_make(profile(look, vibe)->feel);
        band_unpack(c.ph.mind, &mind);
        forged(&mind.subj[SUBJ_HOME], c.ph.seed, profile(look, vibe)->feel, how);
        forged(&mind.subj[SUBJ_OTHER], c.ph.seed + 5000u, profile(look, vibe)->feel, how);
        band_pack(&mind, c.ph.mind);
    }
    g_up = num("up", 0) != 0;
    blocks = (uint32_t)num("secs", 30) * 44100u / 256u;
    play_init(c.ph.seed, c.vibe);
    play_become(&c);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)c.p[i] / 100.0f);
    play_cmds();
    snd = profile(look, sound)->snd;
    snd.trim *= (float)num("trim", 100) / 100.0f;
    snd_vibe(&snd);
    snd_dive(num("dive", 0));
    music_top(&mus);
    snprintf(froms, sizeof froms, "%s", arg("from", "0"));
    for (from = strtok(froms, ","); from; from = strtok(0, ",")) {
        char name[300];
        double sum = 0, peak = 0, held = 0, least = 1;
        uint32_t n = 0, end;
        FILE *f;
        snprintf(name, sizeof name, arg("out", ""), (unsigned)atoi(from) / 60u);
        f = fopen(name, "wb");
        if (!f)
            return 2;
        skip = (uint32_t)atoi(from) * 44100u / 256u;
        for (end = skip + blocks; b < skip; b++)
            play_render(lr, 256, 1.0f);
        fwrite("RIFF", 1, 4, f), le(f, 36u + blocks * 1024u, 4), fwrite("WAVEfmt ", 1, 8, f), le(f, 16, 4), le(f, 1, 2), le(f, 2, 2), le(f, 44100, 4), le(f, 176400, 4), le(f, 4, 2), le(f, 16, 2);
        fwrite("data", 1, 4, f), le(f, blocks * 1024u, 4);
        for (; b < end; b++) {
            play_render(lr, 256, 1.0f);
            held += snd_limiting() < 0.89f;          /* a decibel or more */
            least = snd_limiting() < least ? snd_limiting() : least;
            for (i = 0; i < 512u; i++) {
                double x = lr[i] / 256.0;            /* 24 bits to 16 */
                sum += x * x, n++;
                peak = fabs(x) > peak ? fabs(x) : peak;
                x = x > 32767 ? 32767 : x < -32768 ? -32768 : x;
                le(f, (uint32_t)(int32_t)lrint(x) & 0xFFFFu, 2);
            }
        }
        fclose(f);
        printf("%s: rms %.1f dB, peak %.1f dB, limiter at work %.0f%% of the time, %.1f dB at most\n", name, 10 * log10(sum / n / 32768 / 32768 + 1e-12), 20 * log10(peak / 32768 + 1e-9), 100 * held / blocks, 20 * log10(least));
    }
    return 0;
}

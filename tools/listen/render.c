/* SPDX-License-Identifier: GPL-3.0-only */
/* To hear it: the real play.h and the real sound.c, as the FM-1 has them, into a WAV. No limiter, no makeup: what differs between two of them is the music.
 *   render ENGINE SEED VIBE SECONDS FROM out.wav [zoom] [0 first | 1 best | 2 bank]     0 the loop, 1 the band; FROM: seconds in, played but not written.
 *   FROM 0,600,1200 and out-%u.wav: several in one go, named by the minute.
 *   zoom -1: the vibe's. The last: where its two tunes come from (forge.h), to hear whether it matters */
#include "forge.h"
#include "../../app/play.h"
#include <math.h>

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { (void)p, (void)to; }

static void le(FILE *f, uint32_t v, uint32_t n) { while (n--) { fputc((int)(v & 255u), f); v >>= 8; } }

int main(int argc, char **argv)
{
    static int32_t lr[512];
    creation_t c;
    uint32_t i, blocks, skip, b = 0;
    char *from;
    if (argc < 7)
        return 2;
    tune_creation(&c, (uint32_t)atoi(argv[2]), (uint32_t)atoi(argv[3]) % NVIBES, (uint32_t)atoi(argv[1]) % NENGINES);
    if (argc > 7 && atoi(argv[7]) >= 0) {
        c.zoom = (uint8_t)atoi(argv[7]);
        creation_fresh(&c, VIBES[c.vibe].feel);
    }
    if (argc > 8) {
        mind_t mind;
        uint32_t how = (uint32_t)atoi(argv[8]) % 3u;
        if (how == 2u)
            bank_make(VIBES[c.vibe].feel);
        band_unpack(c.ph.mind, &mind);
        forged(&mind.subj[SUBJ_HOME], c.ph.seed, VIBES[c.vibe].feel, how);
        forged(&mind.subj[SUBJ_OTHER], c.ph.seed + 5000u, VIBES[c.vibe].feel, how);
        band_pack(&mind, c.ph.mind);
    }
    blocks = (uint32_t)atoi(argv[4]) * 44100u / 256u;
    play_init(c.ph.seed, c.vibe);
    play_become(&c);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)c.p[i] / 100.0f);
    play_cmds();
    music_top(&mus);
    for (from = strtok(argv[5], ","); from; from = strtok(0, ",")) {
        char name[300];
        double sum = 0, peak = 0;
        uint32_t n = 0, end;
        FILE *f;
        snprintf(name, sizeof name, argv[6], (unsigned)atoi(from) / 60u);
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
            for (i = 0; i < 512u; i++) {
                double x = lr[i] / 256.0;            /* 24 bits to 16 */
                sum += x * x, n++;
                peak = fabs(x) > peak ? fabs(x) : peak;
                x = x > 32767 ? 32767 : x < -32768 ? -32768 : x;
                le(f, (uint32_t)(int32_t)lrint(x) & 0xFFFFu, 2);
            }
        }
        fclose(f);
        printf("%s: rms %.1f dB, peak %.1f dB\n", name, 10 * log10(sum / n / 32768 / 32768 + 1e-12), 20 * log10(peak / 32768 + 1e-9));
    }
    return 0;
}

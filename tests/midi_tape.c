/* SPDX-License-Identifier: GPL-3.0-only */
/* What the instrument really sends over USB, message by message, for tests/route_test.py: the real play.h, and a computer that reads all of it at once.
 *   midi_tape SEED SECONDS      a line each: ms, and the bytes in hex. It is told to nap half a second before the end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"

static uint32_t block_n;
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    uint32_t st = p >> 8 & 0xFFu;
    (void)to;
    printf("%.2f %02X", block_n * 256000.0 / 44100.0, st);
    if (st < 0xF0u)
        printf(" %02X %02X", p >> 16 & 0x7Fu, p >> 24 & 0x7Fu);
    printf("\n");
}

int main(int argc, char **argv)
{
    static int32_t lr[512];
    uint32_t seed = argc > 1 ? (uint32_t)atoi(argv[1]) : 1u, n = (argc > 2 ? (uint32_t)atoi(argv[2]) : 10u) * 44100u / 256u;
    play_init(seed, seed % NVIBES);
    music_seed(&mus, seed);
    mus.zoom = 95;
    mus.song = 1;
    for (block_n = 0; block_n < n; block_n++) {
        if (block_n == n - 86u)
            play_ask(CMD_PLAY, 0);
        play_render(lr, 256, 1.0f);
    }
    return 0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* The most the music ever does in one tick, against what a block of sound costs, on this computer. It says which tick is the heavy one and how it compares;
 * it says nothing certain about an FM-1, whose memory is another matter: docs/implementation/FM1-MEASURING.md is how to know. Each tick is timed 15 times from
 * the same state and the fastest counts, so what else this computer does stays out of it. */
#include "tune.h"
#include "../../app/play.h"
#include <stddef.h>
#include <time.h>
uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { (void)p, (void)to; }
static uint64_t ns(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

int main(void)
{
    static music_t m, was;
    static passes_t log;
    static int32_t lr[512];
    creation_t c;
    uint32_t e, v, t, k, i;
    double block = 1e18;
    play_init(1, 0);
    for (i = 0; i < 4000u; i++) {
        uint64_t a = ns();
        for (k = 0; k < 8u; k++)
            play_render(lr, 256, 1.0f);
        a = ns() - a;
        if (i > 400u && a / 8.0 < block)
            block = a / 8.0;
    }
    printf("a block of sound (256 frames, one core, everything playing): %.1f us at its lightest\n", block / 1000);
    for (e = 0; e < NENGINES; e++) {
        uint64_t worst[33] = {0}, put = 0, fresh = ~0ull;
        for (v = 0; v < NSHELF; v++) {
            tune_creation(&c, 77u + v, SHELF[e == ENGINE_LOOP ? LOOK_FIRST : LOOK_NOW][v], e, e == ENGINE_LOOP ? LOOK_FIRST : LOOK_NOW);
            tune_begin(&m, &c);
            m.log = &log;
            for (t = 0; t < 400u * BAR; t++) {
                m.nev = 0;
                if (t % MUS_TICKS == 0u || m.swing) {
                    uint64_t best = ~0ull;
                    was = m;
                    for (k = 0; k < 15u; k++) {
                        uint64_t a = ns();
                        m = was;
                        a = ns();
                        music_tick(&m);
                        a = ns() - a;
                        best = a < best ? a : best;
                    }
                    k = t / MUS_TICKS % 32u;
                    worst[k] = best > worst[k] ? best : worst[k];
                } else {
                    music_tick(&m);
                }
            }
            for (i = 0; i < 40u; i++) {
                uint64_t best = ~0ull;
                music_take(&m, &c.ph);
                for (k = 0; k < 15u; k++) {
                    uint64_t a = ns();
                    music_put(&m, &c.ph);
                    a = ns() - a;
                    best = a < best ? a : best;
                }
                put = best > put ? best : put;
                for (t = 0; t < 8u * BAR; t++)
                    m.nev = 0, music_tick(&m);
            }
            for (k = 0; k < 50u; k++) {
                uint64_t a = ns();
                creation_fresh(&c, PROFILE[LOOK_FIRST][v].feel);
                a = ns() - a;
                fresh = a < fresh ? a : fresh;
            }
        }
        printf("%s: the heaviest tick, by step of the two bars, in us:", e ? "the band" : "the loop");
        for (k = 0; k < 32u; k++)
            printf(" %.2f", worst[k] / 1000.0);
        for (k = 1; k < 32u; k++)
            worst[0] = worst[k] > worst[0] ? worst[k] : worst[0];
        printf("\n  the heaviest of all %.2f us, %.1f%% of a block; opening a creation %.2f us, %.1f%%; a new tune (main loop) %.1f us\n", worst[0] / 1000.0, 100.0 * worst[0] / block, put / 1000.0, 100.0 * put / block, fresh / 1000.0);
    }
    printf("music_t %u bytes, of which the band's %u; a time round %u\n", (unsigned)sizeof(music_t), (unsigned)(sizeof(music_t) - offsetof(music_t, engine)), (unsigned)sizeof(pass_t));
    return 0;
}

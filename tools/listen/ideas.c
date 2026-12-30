/* SPDX-License-Identifier: GPL-3.0-only */
/* What each seed decides, before anything is played: ideas VIBE FIRST_SEED HOW_MANY. A line a tune. It has music.c itself in it, so what it says is what is done.
 *   seed kind line len0..3 pace g zed dog | the first 16 steps of the tune as it is heard at the vibe's own ZOOMIES: accent + 1, or . | values | the bass's */
#include "../../app/music/music.c"
#include "tune.h"

int main(int argc, char **argv)
{
    static music_t m;
    creation_t c;
    uint32_t n, i, vibe, from, many;
    if (argc < 4)
        return 2;
    vibe = (uint32_t)atoi(argv[1]) % NVIBES, from = (uint32_t)atoi(argv[2]), many = (uint32_t)atoi(argv[3]);
    for (n = 0; n < many; n++) {
        const world_t *w;
        uint32_t what = purpose(PAT_TUNE, 0);
        tune_creation(&c, from + n, vibe);
        tune_begin(&m, &c);
        m.stir = c.zoom;
        w = world(m.made);
        printf("%u %u %u %u %u %u %u %u %u %u %u ", from + n, one_of(w->onsets, luck(m.seed, what + L_ONSET, 0)), one_of(w->lines, luck(m.seed, what + L_LINE, 0)),
               m.len[0], m.len[1], m.len[2], m.len[3], m.pace, m.g, m.zed, m.dog);
        for (i = 0; i < 32u; i++) {
            step_t s = music_look(&m, PAT_TUNE, i % m.len[PAT_TUNE]);
            putchar(s.on ? (int)('1' + s.acc) : '.');
        }
        putchar(' ');
        for (i = 0; i < 32u; i++)
            printf("%s%u", i ? "," : "", cell_val(m.home[i % m.len[PAT_TUNE]]));
        putchar(' ');
        for (i = 0; i < 16u; i++)
            putchar(music_look(&m, PAT_BASS, i % m.len[PAT_BASS]).on ? 'x' : '.');
        putchar('\n');
    }
    return 0;
}

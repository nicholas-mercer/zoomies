/* SPDX-License-Identifier: GPL-3.0-only */
/* What the band does with something tapped, written down: probe VIBE SEED BARS [taps=TICK:KEY[:VEL],...] [arm=TICK:WAY,...] [song=1] [zoom=N] [bed=BITS] [visit=1]
 * (docs/borrow-my-groove/README.md). Only the music, as tools/listen/events.c has it: no sound, no app. Ticks are from the start, 24 a sixteenth, 384 a bar, and a tap may be
 * anywhere between two steps, as a hand is. arm=: only with -DTRIAL_GROOVE=1, WAY 1 (the low pattern answers) or 2 (the tune does), 0 leaves (groove.h).
 *
 *   n TICK KIND NOTE VEL LEN    a note: KIND 0 tune, 1 sparkles, 2 bass, 3 chord, 4 yarn (a ball's length: your key, its bounces, what hangs, Pancake's answer)
 *   g TICK STATE LEN            with the experiment: it listens (1), answers a rhythm LEN steps long (2), or is off (0)
 *   m EVENTS WAITS              at the end: the most that happened in one tick (of MUS_EVENTS), and the most that waited to sound at once (of MUS_WAITS)
 *   b BAR MINE NHEARD REPLY ALOFT HASH [GROOVE..]   at the end of each bar: the tune is yours; notes he has heard; steps his answer hangs on; yarn in the air; the patterns */
#include "../listen/tune.h"

static uint32_t hash(const phrase_t *h)
{
    uint32_t i, x = 2166136261u;
    for (i = 0; i < PAT_CELLS; i++)
        x = (x ^ h->cur[i]) * 16777619u;
    for (i = 0; i < NPATS; i++)
        x = (x ^ h->len[i]) * 16777619u;
    return (x ^ h->g) * 16777619u;
}

int main(int argc, char **argv)
{
    static music_t m;
    static struct { uint32_t t, key, vel; } tap[256];
    static struct { uint32_t t, way; } arm[16];
    creation_t c;
    uint32_t vibe, seed, bars, ntap = 0, narm = 0, t, i, song = 0, visit = 0, bed = 0, was = 0, most_ev = 0, most_wait = 0, live;
    int a, zoom = -1;
    (void)was;
    if (argc < 4)
        return 2;
    vibe = (uint32_t)atoi(argv[1]) % NVIBES, seed = (uint32_t)atoi(argv[2]), bars = (uint32_t)atoi(argv[3]);
    for (a = 4; a < argc; a++) {
        const char *p = strchr(argv[a], '=');
        if (!strncmp(argv[a], "song=", 5)) song = (uint32_t)atoi(p + 1);
        if (!strncmp(argv[a], "zoom=", 5)) zoom = atoi(p + 1);
        if (!strncmp(argv[a], "bed=", 4)) bed = (uint32_t)atoi(p + 1);
        if (!strncmp(argv[a], "visit=", 6)) visit = (uint32_t)atoi(p + 1);
        if (!strncmp(argv[a], "taps=", 5))
            for (; p && p[1] && ntap < 256u; p = strchr(p + 1, ',')) {
                unsigned tt = 0, k = 0, v = 112;
                sscanf(p + 1, "%u:%u:%u", &tt, &k, &v);
                tap[ntap].t = tt, tap[ntap].key = k, tap[ntap++].vel = v;
            }
        if (!strncmp(argv[a], "arm=", 4))
            for (; p && p[1] && narm < 16u; p = strchr(p + 1, ',')) {
                unsigned tt = 0, w = 0;
                sscanf(p + 1, "%u:%u", &tt, &w);
                arm[narm].t = tt, arm[narm++].way = w;
            }
    }
    tune_creation(&c, seed, vibe);
    if (zoom >= 0)
        c.zoom = (uint8_t)zoom;
    tune_begin(&m, &c);
    music_song(&m, song);
    for (i = 0; i < NWHO; i++)
        if (bed >> i & 1u)
            music_call(&m, i);
    printf("= %u %u %u %u %u %u\n", vibe, seed, c.bpm10, m.root, m.mood, m.len[PAT_TUNE]);
    for (t = 0; t < bars * BAR; t++) {
        m.nev = 0;
        for (i = 0; i < narm; i++)
            if (arm[i].t == t) {
#if TRIAL_GROOVE
                music_groove(&m, arm[i].way);
#endif
            }
        for (i = 0; i < ntap; i++)
            if (tap[i].t == t) {
                if (visit)
                    music_visit(&m, tap[i].key, tap[i].vel);
                else
                    music_drop(&m, tap[i].key, tap[i].vel);
            }
        music_tick(&m);
        most_ev = m.nev > most_ev ? m.nev : most_ev;
        for (i = 0, live = 0; i < MUS_WAITS; i++)
            live += m.wait[i].live;
        most_wait = live > most_wait ? live : most_wait;
        for (i = 0; i < m.nev; i++)
            if (m.ev[i].kind <= EV_CHORD)
                printf("n %u %u %u %u %u\n", t, m.ev[i].kind == EV_NOTE && m.ev_len[i] == MUS_TICKS * 5u / 4u ? 4u : m.ev[i].kind, m.ev[i].note, m.ev[i].vel, m.ev_len[i]);
#if TRIAL_GROOVE
        if (m.groove.state != was) {
            was = m.groove.state;
            printf("g %u %u %u\n", t, was, was == GRV_ANSWER ? m.groove.len : 0u);
        }
#endif
        if (t % BAR == BAR - 1u) {
            printf("b %u %u %u %u %u %08x", t / BAR, m.mine, m.nheard, m.reply, music_aloft(&m, 0) + music_aloft(&m, 1), hash(&m.ph));
#if TRIAL_GROOVE
            printf(" %u %u %u %u %u", m.groove.state, m.groove.n, m.groove.round, m.groove.len, m.groove.on);
#endif
            printf("\n");
        }
    }
    printf("m %u %u\n", most_ev, most_wait);
    return 0;
}

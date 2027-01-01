/* SPDX-License-Identifier: GPL-3.0-only */
/* CHOP and SNAG (app/sound/punch.h, a trial: -DTRIAL_PUNCH=1), with the real play.h and sound.c. tests/punch_test.py builds it and runs its parts side by side.
 * Every claim is made of two runs of the same place, seed and knobs, one with a hand on a key and one without: whatever differs is the hand.
 *   punch_test place VIBE(0..8)   both, each of its four keys: heard, G's low end kept, never too loud, no jump, no knob moved, the music not told, and the band back afterwards
 *   punch_test rest               on the grid; what SNAG does to the echo's memory; PLAY, from the top, silence, FX, a tempo and a knob turned meanwhile
 *   punch_test cost               what a block takes on this computer */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/wait.h>
#define link link_of_unistd       /* (play.h has a link of its own) */
#include <unistd.h>
#undef link
#include "sound/sound.c"
#include "play.h"
#if !TRIAL_PUNCH
#error "a trial's test: -DTRIAL_PUNCH=1"
#endif

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to) { (void)p; (void)to; }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }

static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 40) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
#define CHOP (1u << LEAN_BLOOM)
#define SNAG (1u << LEAN_PUMP)
#define SUBS(s) ((uint32_t)((s) * 44100.0 / SND_SUB))
static const float DEEP[4] = {0.4375f, 0.625f, 0.8125f, 1.0f};         /* app.c's lean(): keys 1 to 4 of a group */

static int32_t lr[2 * SND_SUB];
static uint32_t subs;
static void tune_up(uint32_t vibe, uint32_t bpm10)
{
    creation_t c;
    uint32_t i;
    play_init(7, vibe);
    memset(&c, 0, sizeof c);
    creation_fresh(&c, vibe);
    c.vibe = (uint8_t)vibe;
    c.zoom = profile(vibe)->zoom, c.bpm10 = (uint16_t)(bpm10 ? bpm10 : profile(vibe)->bpm10), c.key = profile(vibe)->key, c.mood = profile(vibe)->mood, c.swing = profile(vibe)->swing;
    memcpy(c.p, profile(vibe)->p, NPARAM);
    c.ph.seed = 7, c.ph.song = 1;
    play_become(&c, 0);
    play_cmds();
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)profile(vibe)->p[i] / 100.0f);
    snd_timed(SND_TIMED);
    subs = 0;
}
static void hand(uint32_t keys, float deep)
{
    uint32_t k;
    for (k = 0; k < NLEANS; k++)
        snd_lean(k, keys >> k & 1u ? deep : 0.0f);
}
static void tick_(void) { play_render(lr, SND_SUB, 1.0f); subs++; }
static void run(uint32_t to) { while (subs < to) tick_(); }
static uint32_t memory(void)             /* the echo's, all of it */
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < ECHO_N; i++)
        h = (h ^ (uint16_t)echo_l[i]) * 16777619u, h = (h ^ (uint16_t)echo_r[i]) * 16777619u;
    return h;
}

/* a take: 22 s of a place, a hand down from the 8th second to the 12th (or never), a knob turned at the 10th. What was heard, and what the sound's own numbers were */
#define TAKE SUBS(22)
#define FROM SUBS(8)
#define TO SUBS(12)
typedef struct { float *x; uint32_t eff, want, rescued; music_t mus; double peak, step; } take_t;
static void take_(take_t *t, uint32_t vibe, uint32_t keys, float deep);
static take_t *take(uint32_t vibe, uint32_t keys, float deep)      /* each in a process of its own, from the very same beginning: a second take in one process is not the first, to the sample */
{
    size_t n = sizeof(take_t) + sizeof(float) * 2u * SND_SUB * TAKE;
    take_t *t = mmap(0, n, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    pid_t p;
    int st = 0;
    fflush(stdout);
    if (!(p = fork())) {
        t->x = (float *)(t + 1);
        take_(t, vibe, keys, deep);
        _exit(0);
    }
    waitpid(p, &st, 0);
    if (st) { printf("FAIL a take fell over\n"); exit(1); }
    return t;
}
static void take_(take_t *t, uint32_t vibe, uint32_t keys, float deep)
{
    uint32_t i, k;
    float was_l = 0, was_r = 0;
    t->eff = t->want = 2166136261u, t->peak = t->step = 0;
    tune_up(vibe, 0);
    while (subs < TAKE) {
        if (subs == FROM) hand(keys, deep);
        if (subs == TO) hand(0, 0);
        if (subs == SUBS(10)) snd_set(P_BRIGHT, 0.62f), snd_set(P_ECHO, 0.41f);
        tick_();
        for (i = 0; i < 2u * SND_SUB; i += 2) {
            float l = (float)lr[i] / 8388608.0f, r = (float)lr[i + 1] / 8388608.0f;
            t->x[2u * SND_SUB * (subs - 1u) + i] = l, t->x[2u * SND_SUB * (subs - 1u) + i + 1] = r;
            t->peak = fmax(t->peak, fmax(fabsf(l), fabsf(r)));
            t->step = fmax(t->step, fmax(fabsf(l - was_l), fabsf(r - was_r)));
            was_l = l, was_r = r;
        }
        for (k = 0; k < NPARAM; k++) {
            uint32_t a, b;
            float w = want[k];
            memcpy(&a, &eff[k], 4), memcpy(&b, &w, 4);
            t->eff = (t->eff ^ a) * 16777619u, t->want = (t->want ^ b) * 16777619u;
        }
    }
    t->mus = mus;
    t->rescued = rescued;
}
static double db(double e) { return 10 * log10(e + 1e-13); }
static double apart(const take_t *a, const take_t *b, uint32_t from, uint32_t to)      /* how loud what differs is, next to how loud it is: dB */
{
    double d = 0, e = 0;
    uint32_t i;
    for (i = 2u * SND_SUB * from; i < 2u * SND_SUB * to; i++)
        d += (double)(a->x[i] - b->x[i]) * (a->x[i] - b->x[i]), e += (double)a->x[i] * a->x[i];
    return db(d) - db(e);
}
static double loud(const take_t *a, uint32_t from, uint32_t to, int low)               /* low: what is under about 110 Hz, both sides together */
{
    double e = 0, y1 = 0, y2 = 0, y3 = 0;
    uint32_t i;
    for (i = 2u * SND_SUB * from; i < 2u * SND_SUB * to; i += 2) {
        double m = 0.5 * (a->x[i] + a->x[i + 1]);
        if (low) {
            y1 += (m - y1) * 0.0155, y2 += (y1 - y2) * 0.0155, y3 += (y2 - y3) * 0.0155;
            m = y3;
        }
        e += m * m;
    }
    return db(e / ((to - from) * SND_SUB));
}

static void place(uint32_t v)
{
    take_t *none_ = take(v, 0, 0), *again = take(v, 0, 0);
#define none (*none_)
    uint32_t g, k;
    NEED(!memcmp(none.x, again->x, sizeof(float) * 2u * SND_SUB * TAKE), "%s: two takes with no hand differ: nothing here can be compared", VIBES[v].name);
    for (g = 0; g < 2u; g++)
        for (k = 0; k < 4u; k++) {
            const char *bad = 0;
            double was, heard, low, back;
            take_t *held_ = take(v, g ? SNAG : CHOP, DEEP[k]);
#define held (*held_)
            was = apart(&none, &held, 0, FROM), heard = apart(&none, &held, FROM, TO), back = apart(&none, &held, SUBS(20), TAKE);
            low = loud(&held, FROM + SUBS(0.3), TO, 1) - loud(&none, FROM + SUBS(0.3), TO, 1);
            if (was > -120) bad = "it differs before the key is down";
            else if (heard < -30) bad = "it cannot be heard";
            else if (held.peak > 0.99) bad = "too loud";
            else if (loud(&held, FROM, TO, 0) - loud(&none, FROM, TO, 0) > 3) bad = "louder by more than 3 dB";
            else if (low < -2 || low > 3) bad = "G's low end is not as it was";
            else if (held.step > none.step * 1.5 + 0.02) bad = "a jump";
            else if (held.eff != none.eff || held.want != none.want) bad = "it moved a knob";
            else if (memcmp(&held.mus, &none.mus, sizeof(music_t))) bad = "the music noticed";
            else if (back > -40) bad = "8 s after it is let go of, the band is not back";
            else if (held.rescued) bad = "a sum went wrong";
            printf("  %-15s %s key %u  heard %+6.1f dB, all of it %+5.1f dB, low end %+5.2f dB, peak %.2f (%.2f), step %.3f (%.3f), 8 s on %+6.1f dB%s%s\n", VIBES[v].name, g ? "SNAG" : "CHOP", k + 1u, heard,
                   loud(&held, FROM, TO, 0) - loud(&none, FROM, TO, 0), low, held.peak, none.peak, held.step, none.step, back, bad ? "  FAIL: " : "", bad ? bad : "");
            fails += bad != 0;
            munmap(held_, sizeof(take_t) + sizeof(float) * 2u * SND_SUB * TAKE);
#undef held
        }
#undef none
}

static float duck_was;
static int beat(void) { int b = duck > duck_was; duck_was = duck; return b; }      /* the music has struck one, in the last 32 frames */
static void grid(void)                   /* CHOP: open on every beat, shut half-way to the next piece; key 1 not all the way, 3 and 4 in smaller pieces */
{
    static const uint32_t PER[4] = {48, 48, 24, 12};
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        uint32_t beats = 0, open_on_beat = 0, shut = 0, n = 0, turns = 0;
        float least = 1, was = 1;
        tune_up(VIBE_BIG_ROOM, 1000);
        run(SUBS(4));
        hand(CHOP, DEEP[k]);
        run(subs + SUBS(0.2));
        duck_was = duck;
        while (subs < SUBS(9)) {
            tick_();
            if (beat())
                beats++, open_on_beat += punch.gate > 0.99f;
            shut += punch.gate < 0.99f, n++;
            turns += (punch.gate < 0.99f) != (was < 0.99f), was = punch.gate;
            least = fminf(least, punch.gate);
        }
        NEED(beats >= 7 && open_on_beat == beats, "CHOP key %u: open on %u of %u beats", k + 1u, open_on_beat, beats);
        NEED(fabs((double)shut / n - 0.5) < 0.03, "CHOP key %u: shut %.2f of the time", k + 1u, (double)shut / n);
        NEED(k ? least < 0.01f : fabsf(least - 0.35f) < 0.02f, "CHOP key %u: shuts to %.2f", k + 1u, least);
        NEED(punch.per == PER[k] && abs((int)turns - (int)(2u * beats * 96u / PER[k])) <= 3, "CHOP key %u: %u ticks a piece, %u turns in %u beats", k + 1u, punch.per, turns, beats);
        hand(0, 0);
        run(subs + SUBS(0.1));
        NEED(punch.chop == 0.0f && punch.gate == 1.0f && fabsf(punch.gate_now - 1.0f) < 0.001f, "CHOP key %u: 100 ms after it is let go of it is at %.3f", k + 1u, punch.gate_now);
    }
}

static void caught(void)                 /* SNAG: the echo's memory is read and not written; as long as the key says; the next key from the next time round; a tempo turned does not bend it */
{
    uint32_t k, w, m, len;
    for (k = 0; k < 4u; k++) {
        tune_up(VIBE_SUNBEAM, 1000);
        run(SUBS(5));
        hand(SNAG, DEEP[k]);
        tick_();
        w = echo_w, m = memory(), len = punch.len;
        NEED(punch.held && len == (uint32_t)(44100 * 0.5 * 0.6) >> k, "SNAG key %u: %u frames of the echo's, for %u", k + 1u, len, (uint32_t)(44100 * 0.5 * 0.6) >> k);
        run(subs + SUBS(1));
        play_ask(CMD_TEMPO, 1700);
        run(subs + SUBS(1.5));
        NEED(echo_w == w && memory() == m, "SNAG key %u: the echo's memory was written to while it was held", k + 1u);
        NEED(punch.len == len && punch.snag_now > 0.99f, "SNAG key %u: after a tempo, %u frames; in by %.2f", k + 1u, punch.len, punch.snag_now);
        hand(SNAG, DEEP[(k + 1u) % 4u]);                 /* another key of the four, without letting go */
        run(subs + SUBS(1.5));
        NEED(punch.held && punch.len != len && echo_w == w && memory() == m, "SNAG key %u: another key: %u frames, was %u", k + 1u, punch.len, len);
        hand(0, 0);
        run(subs + SUBS(0.05));
        NEED(!punch.held && punch.snag_now < 0.01f && echo_w != w, "SNAG key %u: 50 ms after it is let go of: in by %.3f", k + 1u, punch.snag_now);
    }
    tune_up(VIBE_SOFA, 400);   /* the slowest there is: a beat is 1.5 s, and the memory holds one */
    run(SUBS(5));
    hand(SNAG, DEEP[0]);
    tick_();
    NEED(punch.held && punch.len + P_XF + 2u <= ECHO_N && punch.len == (uint32_t)(44100 * 0.5 * 1.5) >> 1, "SNAG at 40: %u frames", punch.len);
    tune_up(VIBE_LASER, 2200);
    run(SUBS(5));
    hand(SNAG, DEEP[3]);
    tick_();
    NEED(punch.held && punch.len >= 4u * P_XF, "SNAG at 220, key 4: %u frames", punch.len);
}

static int home(void) { return !punch.held && punch.snag == 0.0f && punch.snag_now < 0.001f && punch.chop == 0.0f && punch.gate == 1.0f && fabsf(punch.gate_now - 1.0f) < 0.001f; }
static void interrupted(void)
{
    uint32_t g;
    for (g = 0; g < 2u; g++) {
        const char *name = g ? "SNAG" : "CHOP";
        uint32_t keys = g ? SNAG : CHOP;
        tune_up(VIBE_3AM, 0);            /* our own PLAY */
        run(SUBS(5));
        hand(keys, 1.0f);
        run(subs + SUBS(1));
        NEED(!home(), "%s: it does nothing", name);
        play_ask(CMD_PLAY, 0);
        run(subs + SUBS(0.2));
        NEED(home(), "%s: PLAY, and it is not home 200 ms later", name);
        play_ask(CMD_PLAY, 1);
        run(subs + SUBS(4));
        NEED(home(), "%s: PLAY again with the key still down, and it went off by itself", name);
        hand(0, 0);
        run(subs + SUBS(0.1));
        play_ask(CMD_PLAY, 0);
        run(subs + SUBS(0.2));
        hand(keys, 1.0f);                /* pressed with nothing playing */
        run(subs + SUBS(1));
        play_ask(CMD_PLAY, 1);
        run(subs + SUBS(3));
        NEED(home(), "%s: pressed while it was quiet, it went off later", name);
        hand(0, 0);
        run(subs + SUBS(0.1));
        hand(keys, 1.0f);
        run(subs + SUBS(0.5));
        NEED(!home(), "%s: and pressed again it does nothing", name);

        tune_up(VIBE_BIG_ROOM, 0);       /* from the top: the beat that was meant is gone */
        run(SUBS(5));
        hand(keys, 1.0f);
        run(subs + SUBS(1));
        play_ask(CMD_PLAY, 1);
        run(subs + SUBS(0.3));
        NEED(home() || mus.now > 96u, "%s: started over from the top, and it is still on", name);

        tune_up(VIBE_BIG_ROOM, 0);       /* FX: not in time any more. BLOOM and PUMP are on those keys, and it goes home */
        run(SUBS(5));
        hand(keys, 1.0f);
        run(subs + SUBS(1));
        snd_timed(0);
        run(subs + SUBS(0.2));
        NEED(home(), "%s: FX, and it is not home 200 ms later", name);
        NEED(snd_leaning(g ? LEAN_PUMP : LEAN_BLOOM) > 0.1f, "%s: FX, and the key that is down is not %s", name, g ? "PUMP" : "BLOOM");

        tune_up(VIBE_RUST_CLAWS, 0);     /* silence (panic, another creation): whatever is held has to go down again */
        run(SUBS(5));
        hand(keys, 1.0f);
        run(subs + SUBS(1));
        snd_silence();
        NEED(home() && punch.is[g] == T_DEAD, "%s: silence", name);
        run(subs + SUBS(2));
        NEED(home(), "%s: after silence it came back by itself", name);
    }
    tune_up(VIBE_BIG_ROOM, 0);           /* both at once, and the other two with them */
    run(SUBS(5));
    hand(15, 1.0f);
    run(subs + SUBS(3));
    NEED(punch.held && punch.chop > 0.99f && timed.level[LEAN_WOBBLE] > 0.5f, "all four at once");
    hand(0, 0);
    run(subs + SUBS(0.2));
    NEED(home() && !rescued, "all four, let go of");
}

static int upward(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static void cost(void)
{
    static const struct { const char *name; uint32_t keys; } WAY[] = {{"nothing held", 0}, {"CHOP", CHOP}, {"SNAG", SNAG}, {"all four", 15}};
    static const uint32_t AT[] = {VIBE_BIG_ROOM, VIBE_RUST_CLAWS, VIBE_3AM};
    static double t[4][1500];
    static int32_t big[512];
    uint32_t v, w, r, b;
    for (v = 0; v < 3u; v++) {
        for (w = 0; w < 4u; w++) for (b = 0; b < 1500u; b++) t[w][b] = 1e9;
        for (r = 0; r < 9u; r++)
            for (w = 0; w < 4u; w++) {
                tune_up(AT[v], 0);
                mus.zoom = 95;
                for (b = 0; b < 1700u; b++) {
                    struct timespec x, y;
                    double d;
                    if (b == 200u) hand(WAY[w].keys, 1.0f);
                    clock_gettime(CLOCK_MONOTONIC, &x);
                    play_render(big, 256, 1.0f);
                    clock_gettime(CLOCK_MONOTONIC, &y);
                    d = (double)(y.tv_sec - x.tv_sec) * 1e6 + (double)(y.tv_nsec - x.tv_nsec) / 1e3;
                    if (b >= 200u && d < t[w][b - 200u]) t[w][b - 200u] = d;
                }
            }
        for (w = 0; w < 4u; w++) {
            qsort(t[w], 1500, sizeof(double), upward);
            printf("  %-20s %-14s median %5.1f us, 99th %5.1f, most %5.1f\n", VIBES[AT[v]].name, WAY[w].name, t[w][750], t[w][1485], t[w][1499]);
        }
    }
    printf("  punch.h's own memory: %u bytes, fixed. SNAG reads the echo's %u\n", (unsigned)sizeof punch, (unsigned)sizeof echo_l);
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "cost")) {
        cost();
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "place")) place((uint32_t)atoi(argv[2]) % NVIBES);
    else if (argc > 1 && !strcmp(argv[1], "rest")) grid(), caught(), interrupted();
    else return 2;
    if (fails)
        printf("%s: %d things wrong\n", argv[1], fails);
    return fails != 0;
}

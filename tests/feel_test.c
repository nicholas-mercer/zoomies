/* SPDX-License-Identifier: GPL-3.0-only */
/* The experiments of app/sound/feel.h, from the inside of the sound: built with -DFEEL_MOVE= by tests/feel_test.py. What is asked is what feel.h and
 * docs/movement-and-touch/README.md say of them, in numbers. Whether it is nicer is for ears.  feel_test FROM TO: those places only */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/sound/sound.c"
#include "../app/play.h"

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 0; }
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t pkt, uint32_t to) { (void)pkt; (void)to; }
static int fails;
static uint32_t from_, to_ = NVIBES;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 30) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static int32_t lr[2u * SND_SUB];

static void place(uint32_t v)
{
    uint32_t p;
    snd_init();
    snd_vibe(&profile(v)->snd);
    for (p = 0; p < NPARAM; p++)
        snd_set(p, profile(v)->p[p] / 100.0f);
    snd_tempo(1200);
    snd_silence();
}
static double go(double secs)
{
    double most = 0;
    uint32_t i, n = (uint32_t)(secs * 44100 / SND_SUB);
    while (n--) {
        snd_render(lr, SND_SUB, 1.0f);
        for (i = 0; i < 2u * SND_SUB; i++)
            most = fmax(most, fabs(lr[i] / 8388608.0));
    }
    return most;
}

#if FEEL_MOVE
static void movement(void)
{
    static const made_t MADE[3] = {{MADE_WAVE, 0, 0, 0, 0}, {MADE_STRING, 0, 0.6f, 0, 0}, {MADE_THROAT, 0, 0.9f, 0, 0}};
    uint32_t k, v, i;
    float note, from, deep;
    double most = 0;
    for (k = 0; k < 3u; k++)
        for (note = 24; note < 104; note += 7)
            for (deep = 0; deep <= 2.2f; deep += 0.1f) {
                float last = -99;
                for (from = 6; from < 20; from += 0.05f) {
                    float r = room_for(from, note, &MADE[k], deep);
                    NEED(r >= 0 && r <= 3.0f * deep + 1e-6f, "room: %.2f octaves for a wiggle of %.2f", r, deep);
                    NEED(from - r >= last - 1e-5f, "room: BRIGHT goes backwards at %.2f", from);
                    last = from - r;
                }
                NEED(room_for(19, note, &MADE[k], 0) == 0.0f, "with AMOUNT at nothing something moves");
            }
    /* AMOUNT 0: whatever SPEED and WHERE say, and wherever the wiggle is, the same sound to the last bit */
    for (v = from_; v < to_; v++) {
        uint32_t h[3] = {0, 0, 0};
        for (k = 0; k < 3u; k++) {
            place(v);
            snd_set(P_AMOUNT, 0), snd_set(P_WHERE, k ? 0.3f * (float)k : 0.0f), snd_set(P_SPEED, k ? 0.9f : 0.1f), snd_set(P_BRIGHT, 0.9f);
            snd_silence();
            snd_note(60, 0.8f, 0.5f, 0, 1), snd_note(76, 0.8f, 0.5f, 1, 1);
            for (i = 0; i < 1500u; i++) {
                uint32_t j;
                snd_render(lr, SND_SUB, 1.0f);
                for (j = 0; j < 2u * SND_SUB; j++)
                    h[k] = h[k] * 31u + (uint32_t)lr[j];
            }
        }
        NEED(h[0] == h[1] && h[1] == h[2], "%s: AMOUNT is at nothing, and SPEED or WHERE is heard", VIBES[v].name);
    }
    /* WHERE goes over: never a step, all of it is somewhere, and in the end it is exactly at one */
    place(0);
    for (k = 0; k < 6u; k++) {
        float was[4], step = 0;
        snd_set(P_WHERE, (float)(k * 3u % 4u) / 4.0f + 0.12f);
        for (i = 0; i < 1500u; i++) {
            uint32_t j;
            float all = 0;
            memcpy(was, at_where, sizeof was);
            snd_render(lr, SND_SUB, 1.0f);
            for (j = 0; j < 4u; j++)
                step = fm_maxf(step, fabsf(at_where[j] - was[j])), all += at_where[j];
            NEED(fabsf(all - 1.0f) < 0.002f, "WHERE goes over, and %.3f of the wiggle is somewhere", all);
        }
        NEED(step < 0.021f, "WHERE goes over in a step of %.3f", step);
        NEED(at_where[k * 3u % 4u] == 1.0f, "WHERE never gets there");
    }
    /* where each note is in it: never past the ends, never stuck, and smooth from block to block even at its quickest and across a change of place */
    for (v = from_; v < to_; v++) {
        double lo[SND_VOICES], hi[SND_VOICES], last[SND_VOICES], jump = 0;
        place(v);
        snd_set(P_SPEED, 1);
        go(0.4);
        for (i = 0; i < SND_VOICES; i++)
            lo[i] = 9, hi[i] = -9, last[i] = moves(i);
        for (k = 0; k < 20000u; k++) {
            if (k == 10000u)
                snd_vibe(&profile(v + 1u)->snd);
            snd_render(lr, SND_SUB, 1.0f);
            for (i = 0; i < SND_VOICES; i++) {
                double y = moves(i);
                jump = fmax(jump, fabs(y - last[i])), last[i] = y;
                if (k < 10000u)
                    lo[i] = fmin(lo[i], y), hi[i] = fmax(hi[i], y);
            }
        }
        for (i = 0; i < SND_VOICES; i++)
            NEED(lo[i] < -0.7 && hi[i] > 0.7 && lo[i] > -1.03 && hi[i] < 1.03, "%s: note %u goes from %.2f to %.2f", VIBES[v].name, i, lo[i], hi[i]);
        NEED(jump < 0.10, "%s: the wiggle jumps by %.3f in 0.7 ms", VIBES[v].name, jump);
        most = fmax(most, jump);
    }
    printf("  the wiggle: it finds room, BRIGHT never goes backwards, nothing at AMOUNT 0, WHERE glides; at 8 a second its biggest step is %.3f\n", most);
}
#endif


/* a hand on PAWS ON, any of the four, timed or not, with knobs turned under it: when it has let go, everything that says how it sounds is what the same turns without a hand have made of it.
 * (WOBBLE quickens the wiggle while it is held, so where in its turn the wiggle is afterwards is not the same, and never was) */
typedef struct { float eff[NPARAM], want[NPARAM], cut, own; feel_t of; now_t w; } state_t;
static void hand(uint32_t v, uint32_t mask, uint32_t in_time, state_t *s, float *high)
{
    uint32_t i, b;
    place(v);
    snd_timed(in_time ? SND_TIMED : 0);
    *high = -9;
    for (b = 0; b < 13u * 1378u; b++) {
        if (b == 1378u || b == 4u * 1378u)
            for (i = 0; i < NLEANS; i++)
                if (mask >> i & 1u)
                    snd_lean(i, b == 1378u ? 1.0f : 0.0f);
        if (b == 2u * 1378u)
            snd_set(P_WHERE, 0.6f), snd_set(P_AMOUNT, 0.8f), snd_set(P_BRIGHT, 0.7f), snd_set(P_DREAMY, 0.7f);
        if (b == 3u * 1378u)
            snd_set(P_WHERE, 0.1f), snd_set(P_SOFT, 0.6f), snd_set(P_LENGTH, 0.8f), snd_set(P_BOUNCY, 0.3f);
        if (b % 400u == 0u)
            snd_note(55u + b / 400u % 12u, 0.8f, 0.5f, b / 400u & 1u, 0.25f);
        snd_where(b * SND_SUB / 230u, 0, 1);
        snd_render(lr, SND_SUB, 1.0f);
        if (b > 3u * 1378u && b < 4u * 1378u)
            *high = fm_maxf(*high, cutoff_oct);
    }
    memset(s, 0, sizeof *s);
    memcpy(s->eff, eff, sizeof eff), memcpy(s->want, (const void *)want, sizeof s->want);
    s->cut = cutoff_oct, s->own = cut_own, s->w = block_;
#if FEEL_MOVE
    s->of = feel;
#endif
    s->w.lfo_cut = 0, s->w.growl = s->w.shape = s->w.mix = s->w.q = s->w.per = 0;        /* (where the wiggle is) */
}
static void hands(void)
{
    static state_t none, one;
    uint32_t v, mask, t;
    for (v = from_; v < to_; v++)
        for (t = 0; t < 2u; t++) {
            float low, high;
            hand(v, 0, t, &none, &low);
            for (mask = 1; mask < 16u; mask++) {
                hand(v, mask, t, &one, &high);
                NEED(!memcmp(&one, &none, sizeof one), "%s, hands %u%s: it did not come back to where the knobs are", VIBES[v].name, mask, t ? ", in time" : "");
                if (mask & 2u && !t)
                    NEED(high > low + 1.0f || high >= LEAN_TOP - 0.01f, "%s, hands %u: SHINE opens %.2f octaves", VIBES[v].name, mask, high - low);
            }
        }
    printf("  hands: every mix of the four, by itself and in time, with eight knobs turned under it, comes back to exactly the knobs\n");
}

int main(int argc, char **argv)
{
    if (argc > 2)
        from_ = (uint32_t)atoi(argv[1]), to_ = (uint32_t)atoi(argv[2]);
#if FEEL_MOVE
    movement();
#endif
    hands();
    printf("move %d: %s\n", FEEL_MOVE, fails ? "BROKEN" : "as it says");
    return fails != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* What sound.h and params.h promise to the music, and to whoever writes the next voice: docs/design-by-playing/SOUND.md. Each promise is tried, not read.
 *   contract_test owners FROM TO   every knob in vibes FROM .. TO - 1: whom it touches
 *   contract_test                  the rest: gates, taking over, times */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/play.h"
#include "../app/sound/params.h"

uint32_t plat_lock(void) { return 0; }
void plat_unlock(uint32_t f) { (void)f; }
uint32_t plat_midi_out_link(void) { return 1; }
static uint32_t ringing;
uint32_t plat_midi_out_room(uint32_t to) { (void)to; return 64; }
void plat_midi_send(uint32_t p, uint32_t to)
{
    (void)to;
    ringing += (p >> 12 & 15u) == 9u;
    ringing -= (p >> 12 & 15u) == 8u;
}
static int fails;
#define NEED(ok, ...) do { if (!(ok) && fails++ < 30) { printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static snd_probe_t in;

static void quiet_room(uint32_t v)       /* that vibe's voices, and nothing of the effects: only what is asked for sounds */
{
    uint32_t p;
    snd_init();
    snd_vibe(&profile(v)->snd);
    for (p = 0; p < NPARAM; p++)
        snd_set(p, profile(v)->p[p] / 100.0f);
    snd_set(P_ECHO, 0), snd_set(P_ROOMY, 0), snd_set(P_DREAMY, 0.5f), snd_set(P_BOUNCY, 0.5f);
    snd_tempo(1200);
    snd_silence();
}
static double go(double secs, double *step)              /* -> its loudest; step: the biggest move from one frame to the next */
{
    int32_t lr[2u * SND_SUB];
    static double last;
    double most = 0;
    uint32_t i, n = (uint32_t)(secs * 44100 / SND_SUB);
    while (n--) {
        snd_render(lr, SND_SUB, 1.0f);
        for (i = 0; i < SND_SUB; i++) {
            double x = lr[2u * i] / 8388608.0;
            if (step && fabs(x - last) > *step)
                *step = fabs(x - last);
            last = x;
            most = fabs(x) > most ? fabs(x) : most;
        }
    }
    snd_probe(&in);
    return most;
}
static uint32_t open_gates(void)
{
    uint32_t i, n = 0;
    snd_probe(&in);
    for (i = 0; i < SND_VOICES; i++)
        n += in.voice[i].gate > 0;
    return n + (in.bass.gate > 0) + (in.chord.gate > 0);
}

static void gates(void)
{
    static int32_t lr[512];
    uint32_t v, i, k;
    for (v = 0; v < NVIBES; v++) {
        double most;
        quiet_room(v);
        go(0.2, 0);
        snd_note(60, 0.8f, 0.5f, 0, 9), snd_note(72, 0.8f, 0.5f, 1, 9), snd_bass(40, 0.8f, 9), snd_chord(0, 57, 0.7f);
        go(0.3, 0);
        NEED(open_gates() == 4u, "%s: four long notes, and %u gates open", VIBES[v].name, open_gates());
        snd_rest();
        go(0.01, 0);
        NEED(!open_gates(), "%s: told to rest, and %u gates are open", VIBES[v].name, open_gates());
        most = go(0.3, 0);
        go(9, 0);
        NEED(go(0.5, 0) < most / 100 + 1e-4, "%s: nine seconds after it let go it is still there", VIBES[v].name);
        snd_bass(40, 0.8f, 0.2f), snd_note(60, 0.8f, 0.5f, 0, 0.2f);         /* and by themselves, when their time is up */
        go(0.15, 0);
        k = open_gates();
        go(1.0, 0);
        NEED(k == 2u && !open_gates(), "%s: a note of a fifth of a second: %u gates open in it and %u after", VIBES[v].name, k, open_gates());
    }
    /* the band stops, changes place, goes to bed and is put away in the middle of things: every gate and every MIDI note is let go */
    for (v = 0; v < NVIBES; v++)
        for (k = 0; k < 6u; k++) {
            ringing = 0;
            play_init(40u + k, v);
            for (i = 0; i < NPARAM; i++)
                snd_set(i, profile(v)->p[i] / 100.0f);
            if (k == 1u || k == 2u)
                play_ask(CMD_SONG, 0);                           /* (or calling one that rests would get them up) */
            for (i = 0; i < 400u + 171u * k; i++)
                play_render(lr, 256, 1.0f);
            if (k == 1u || k == 2u)
                for (i = 0; i < 4u; i++)
                    play_ask(CMD_CALL, i);                       /* all four to bed. Pancake's and Zed's notes ring to their end: four beats at most */
            else if (k == 3u) {
                static creation_t c;
                memset(&c, 0, sizeof c);
                c.vibe = (uint8_t)((v + 1u) % NVIBES), c.zoom = 50, c.bpm10 = 1200, c.mood = profile(c.vibe)->mood;
                c.ph.bed = 15;
                creation_fresh(&c, c.vibe);
                c.ph.bed = 15;
                play_become(&c, 0);                                 /* another place, where nobody is up */
            } else
                play_ask(CMD_PLAY, 0);
            for (i = 0; i < (k && k < 4u ? 172u * 4u : 2u); i++)
                play_render(lr, 256, 1.0f);
            NEED(!open_gates() && !ringing, "%s, way %u: %u gates open and %u notes on", VIBES[v].name, k, open_gates(), ringing);
            NEED(!in.rescued, "%s: a sum went wrong", VIBES[v].name);
        }
}

static void taking_over(void)            /* six are ringing and a seventh comes: the quietest makes way, and nothing jumps */
{
    uint32_t v, i;
    double worst = 0;
    for (v = 0; v < NVIBES; v++) {
        double usual = 0, then = 0;
        uint32_t at = 0, gone = 0;
        snd_probe_t was;
        quiet_room(v);
        snd_set(P_AIR, 0);
        go(0.3, 0);
        for (i = 0; i < SND_VOICES; i++) {
            snd_note(48u + 5u * i, 0.5f + 0.08f * (float)i, 0.5f, 0, 6);
            go(0.05, i ? &usual : 0);
        }
        go(0.25, &usual);
        was = in;
        for (i = 1; i < SND_VOICES; i++)
            at = was.voice[i].level < was.voice[at].level ? i : at;
        snd_note(90, 0.9f, 0.5f, 0, 1);
        go(0.004, &then);
        for (i = 0; i < SND_VOICES; i++)
            gone += in.voice[i].note != was.voice[i].note;
        NEED(gone == 1u && in.voice[at].note == 90.0f, "%s: %u notes made way, and the quietest was %u", VIBES[v].name, gone, at);
        NEED(then < usual * 1.5 + 0.02, "%s: a note is taken over and it jumps by %.3f, where %.3f is usual", VIBES[v].name, then, usual);
        worst = then / usual > worst ? then / usual : worst;
    }
    printf("  a seventh note: the quietest makes way, and the biggest step then is %.2f of the usual biggest\n", worst);
}

static void other_side(void)             /* a note takes over one that is still loud, and belongs at the other ear: heard at the ear that loses it */
{
    uint32_t v, i, k;
    double worst = 0;
    for (v = 0; v < NVIBES; v++)
        for (k = 0; k < 3u; k++) {                /* (the third: softer ones of Pancake's, by louder ones of Zed's) */
            double usual = 0, then = 0;
            quiet_room(v);
            snd_set(P_AIR, 0), snd_set(P_BRIGHT, 0.25f), snd_set(P_FUZZY, 0.2f), snd_set(P_SHAPE, 0), snd_set(P_GRIT, 0), snd_set(P_GROWL, 0), snd_set(P_METAL, 0), snd_set(P_CHONK, 0), snd_set(P_SNAP, 0);
            go(0.3, 0);
            for (i = 0; i < SND_VOICES; i++)
                snd_note(45u + 5u * i, k == 2u ? 0.3f : 0.8f, k ? 0.0f : 0.5f, k < 2u, 6);
            go(0.06, 0);
            go(0.02, &usual);
            for (i = 0; i < SND_VOICES; i++)
                snd_note(45u + 5u * i, 0.8f, 1.0f, 1, 6);
            go(0.004, &then);
            NEED(then < usual * 1.5 + 0.002, "%s: notes go over to the other ear and this one jumps by %.4f, where %.4f is usual", VIBES[v].name, then, usual);
            worst = then / usual > worst ? then / usual : worst;
        }
    printf("  six notes taken over by six at the other ear: the biggest step then is %.2f of the usual biggest\n", worst);
}

static void moving_house(void)           /* a bass note is ringing and the place changes under it: G has two kinds of voice, and going over is not a click */
{
    uint32_t v, w;
    double worst = 0;
    for (v = 0; v < NVIBES; v++)
        for (w = 0; w < NVIBES; w++) {
            double usual = 0, then = 0;
            quiet_room(v);
            snd_set(P_BRIGHT, 0.25f), snd_set(P_FUZZY, 0.2f), snd_set(P_AIR, 0), snd_set(P_SNAP, 0), snd_set(P_GRIT, 0);
            go(0.3, 0);
            snd_bass(33, 0.8f, 4);
            go(0.7, 0);
            go(0.3, &usual);
            snd_vibe(&profile(w)->snd);
            go(0.02, &then);
            go(0.3, &usual);
            NEED(then < usual * 1.5 + 0.002, "%s to %s: the bass jumps by %.4f, where %.4f is usual", VIBES[v].name, VIBES[w].name, then, usual);
            worst = then / usual > worst ? then / usual : worst;
        }
    printf("  from any place to any other under a bass note: the biggest step then is %.2f of the usual biggest\n", worst);
}

static void again(void)                  /* from silence the same calls give the same sound, to the last bit: noise, tuning and all */
{
    uint32_t v, k;
    for (v = 0; v < NVIBES; v++) {
        uint32_t h[2] = {0, 0};
        for (k = 0; k < 2u; k++) {
            static int32_t lr[512];
            uint32_t i, j;
            play_init(5, v);
            for (i = 0; i < NPARAM; i++)
                snd_set(i, profile(v)->p[i] / 100.0f);
            snd_silence();
            for (i = 0; i < 1500u + 777u * (1u - k); i++)        /* (and the first time it goes on for a while, to leave something behind) */
                for (play_render(lr, 256, 1.0f), j = 0; j < 512u && i < 1500u; j++)
                    h[k] = h[k] * 31u + (uint32_t)lr[j];
        }
        NEED(h[0] == h[1], "%s: twice from silence, and it isn't the same", VIBES[v].name);
    }
}

static void times(void)                  /* SOFT in seconds, as params.h says it: the rise is 1 - 1/e of the way there after that long */
{
    uint32_t i;
    for (i = 0; i < 5u; i++) {
        double x = i / 4.0, says = SND_PARAM[P_SOFT].lo * pow(2, x * SND_PARAM[P_SOFT].oct), t = 0;
        quiet_room(0);
        snd_set(P_SOFT, (float)x);
        go(1.5, 0);
        snd_note(60, 1, 0.5f, 0, 4);
        do {
            go(SND_SUB / 44100.0 + 1e-6, 0);
            t += SND_SUB / 44100.0;
        } while (in.voice[0].rise < 1 - exp(-1.0) && t < 3);
        NEED(fabs(t - says) < says * 0.03 + 2.0 * SND_SUB / 44100, "SOFT at %.2f says %.4f s and takes %.4f", x, says, t);
    }
}

/* whom each knob touches: one of them plays, twice from the same silence, with the knob at two places. The same to the last bit: not theirs */
static uint32_t one(uint32_t v, uint32_t who, uint32_t p, float at, double *level)
{
    static int32_t lr[2u * SND_SUB];
    uint32_t h = 2166136261u, i, k;
    double e = 0;
    quiet_room(v);
    if (p == P_SPEED || p == P_WHERE)
        snd_set(P_AMOUNT, 1);
    if (p == P_GAP)
        snd_set(P_ECHO, 1);
    if (p != P_WIDE || who != 2u)
        snd_set(P_WIDE, 0.5f);
    snd_set(P_LENGTH, 0.6f), snd_set(P_TAIL, 0.6f), snd_set(P_AIR, 0), snd_set(P_FUZZY, 0.5f), snd_set(P_GRIT, 0.3f);
    snd_set(p, at);
    snd_silence();
    for (i = 0; i < 2000u; i++) {
        if (i == 1300u) {                /* (by now every knob is where it was put) */
            if (who == 0u) snd_note(60, 0.8f, 0.5f, 0, 0.3f);
            if (who == 1u) snd_note(76, 0.8f, 0.5f, 1, 0.3f);
            if (who == 2u) snd_bass(40, 0.8f, 0.3f);
            if (who == 3u) for (k = 0; k < 3u; k++) snd_chord(k, 57u + 4u * k, 0.7f);
            snd_beat();
        }
        snd_render(lr, SND_SUB, 1.0f);
        for (k = 0; i >= 1300u && k < 2u * SND_SUB; k++) {
            h = (h ^ (uint32_t)(lr[k] >> 12)) * 16777619u;               /* (a few bits are left out: rounding is not a touch) */
            e += (double)lr[k] * lr[k];
        }
    }
    *level = e;
    return h;
}
static void owners(uint32_t from, uint32_t to)
{
    uint32_t v, p, who, claims = 0;
    for (v = from; v < to; v++)
        for (p = 0; p < P_TANGLE; p++)
            for (who = 0; who < 4u; who++) {
                double a, b;
                uint32_t moved, ours = SND_PARAM[p].who >> who & 1u;
                uint32_t h = one(v, who, p, 0.1f, &a), g = one(v, who, p, 0.9f, &b);
                moved = h != g;
                claims += moved && ours;
                NEED(a + b > 1e6, "%s: %u did not sound at all", VIBES[v].name, who);
                NEED(!(moved && !ours), "%s: knob %u moves %u, and params.h doesn't say so", VIBES[v].name, p, who);
                NEED(moved || !ours || v != 0u, "%s: params.h says knob %u is %u's, and nothing happens", VIBES[v].name, p, who);
            }
    printf("  knobs, vibes %u to %u: %u times one of them moved somebody it says it moves\n", from, to - 1u, claims);
}

/* the kinds of voice (sound.h). Whatever a note is made of, it is the same note, it is there, it ends, and one kind may take over from another in mid-note */
static snd_vibe_t made_of(uint32_t v, uint32_t kind)
{
    static const made_t MADE[NMADE] = {[MADE_STRING] = {MADE_STRING, 0.25f, 0.4f, 0.0f, 1.0f}, [MADE_THROAT] = {MADE_THROAT, 0.25f, 0.6f, 0.0f, 0.7f}};
    snd_vibe_t to = profile(v)->snd;
    to.pancake = to.zed = MADE[kind];
    return to;
}
static double hums(uint32_t note, double *level)         /* -> how far from its pitch it is, in cents: the turn of its own sine between two moments */
{
    static int32_t lr[2u * SND_SUB];
    double w = 2 * M_PI * 440 * pow(2, ((double)note - 69) / 12) / 44100, re[2] = {0}, im[2] = {0}, e = 0, off;
    uint32_t i, k, n = 300, span = n * SND_SUB;
    for (k = 0; k < 2u; k++)
        for (i = 0; i < span; i++) {
            double x, at = w * (double)(k * span + i), win = 0.5 - 0.5 * cos(2 * M_PI * i / span);
            if (i % SND_SUB == 0u)
                snd_render(lr, SND_SUB, 1.0f);
            x = lr[2u * (i % SND_SUB)] / 8388608.0;
            re[k] += win * x * cos(at), im[k] -= win * x * sin(at), e += x * x;
        }
    off = atan2(im[1], re[1]) - atan2(im[0], re[0]);
    off = remainder(off, 2 * M_PI);
    *level = 10 * log10(e / (2.0 * span) + 1e-12);
    return off / (w * span) * 1200 / log(2);
}
static double second(uint32_t note)         /* a string's second partial against its first, dB, half a second in: what the line loses between two frames took it away, up high */
{
    static int32_t lr[2u * SND_SUB];
    double w = 2 * M_PI * 440 * pow(2, ((double)note - 69) / 12) / 44100, re[2] = {0}, im[2] = {0};
    snd_vibe_t to = made_of(3, MADE_STRING);
    uint32_t i, k, span = 60u * SND_SUB;              /* (43 ms: wide enough an ear for a note some cents off) */
    to.pancake.stiff = 0.0f;                          /* (or its partials aren't where they are looked for) */
    quiet_room(3);
    snd_vibe(&to);
    snd_set(P_WIDE, 0), snd_set(P_AMOUNT, 0), snd_set(P_AIR, 0), snd_set(P_CHONK, 0), snd_set(P_METAL, 0), snd_set(P_GROWL, 0), snd_set(P_LENGTH, 0.8f), snd_set(P_TAIL, 0.8f), snd_set(P_SOFT, 0);
    go(0.3, 0);
    snd_note(note, 0.8f, 0.5f, 0, 2);
    go(0.5, 0);
    for (i = 0; i < span; i++) {
        double x, win = 0.5 - 0.5 * cos(2 * M_PI * i / span);
        if (i % SND_SUB == 0u)
            snd_render(lr, SND_SUB, 1.0f);
        x = win * lr[2u * (i % SND_SUB)];
        for (k = 0; k < 2u; k++)
            re[k] += x * cos(w * (k + 1u) * i), im[k] += x * sin(w * (k + 1u) * i);
    }
    return 10 * log10((re[1] * re[1] + im[1] * im[1]) / (re[0] * re[0] + im[0] * im[0]));
}
static void up_high(void)                /* evenly thinner, note by note, as far up as the music goes (103): never all at once */
{
    uint32_t n;
    double most = 0, last = 0;
    for (n = 84; n <= 103u; n++) {
        double now = second(n);
        if (n > 84u && fabs(now - last) > most)
            most = fabs(now - last);
        NEED(now > -26.0, "a string at note %u has %.0f dB of a second partial left", n, now);
        last = now;
    }
    NEED(most < 8.0, "a string's second partial jumps by %.0f dB from one note to the next", most);
    printf("  strings from note 84 to 103: the second partial moves by %.1f dB at most from one to the next, and has %.0f left at the top\n", most, last);
}
static void kinds(void)
{
    static const uint8_t NOTE[] = {33, 45, 60, 76, 90, 102};
    static const uint8_t HARD[] = {P_SHAPE, P_METAL, P_GROWL, P_SQUELCH, P_WIDE, P_AIR, P_SNAP, P_CHONK, P_AMOUNT, P_SPEED};
    uint32_t v, k, i, j, who;
    double worst = 0, off = 0, jump = 0, tune[sizeof NOTE];
    for (who = 0; who < 2u; who++)
        for (i = 0; i < sizeof NOTE; i++) {
            double was = 0, loud = 0;
            for (k = 0; k < NMADE; k++) {
                snd_vibe_t to = made_of(0, k);
                double level, c;
                quiet_room(0);
                snd_vibe(&to);
                snd_set(P_WIDE, 0), snd_set(P_AMOUNT, 0), snd_set(P_AIR, 0), snd_set(P_CHONK, 0), snd_set(P_METAL, 0), snd_set(P_GROWL, 0), snd_set(P_LENGTH, 0.8f), snd_set(P_TAIL, 0.8f), snd_set(P_SOFT, 0);
                go(0.3, 0);
                snd_note(NOTE[i], 0.8f, 0.5f, (int)who, 2);
                go(0.05, 0);
                c = hums(NOTE[i], &level);
                if (k == MADE_WAVE)
                    loud = level;
                if (k == MADE_WAVE && who == 0u)
                    tune[i] = c;
                was = k == MADE_WAVE ? c : tune[i];      /* (Pancake's wave: in Zed's a bell dies away, which is a bend) */
                NEED(fabs(c - was) < 3.0, "kind %u of %u's, note %u: %.1f cents from where the wave is", k, who, NOTE[i], c - was);
                NEED(level > loud - 16.0, "kind %u of %u's, note %u: %.0f dB, and the wave is %.0f", k, who, NOTE[i], level, loud);
                off = fabs(c - was) > off ? fabs(c - was) : off;
                snd_set(P_LENGTH, 0.2f), snd_set(P_TAIL, 0.2f);
                go(4.0, 0);
                NEED(go(0.1, 0) < 1e-4, "kind %u of %u's, note %u: it does not end", k, who, NOTE[i]);
            }
        }
    for (v = 0; v < NVIBES; v++)                         /* everything all the way up, high, low, short and one on another */
        for (k = 0; k < NMADE; k++) {
            snd_vibe_t to = made_of(v, k);
            double most;
            quiet_room(v);
            snd_vibe(&to);
            for (i = 0; i < sizeof HARD; i++)
                snd_set(HARD[i], 1);
            for (i = 0; i < 60u; i++) {
                snd_note(24u + i * 37u % 97u, 1, 0.5f, i & 1u, i % 5u ? 0.03f : 0.8f);
                snd_set(P_SOFT, i % 3u ? 0.0f : 0.7f);
                most = go(i % 7u ? 0.03 : 0.3, 0);
                worst = most > worst ? most : worst;
            }
            NEED(!in.rescued && worst < 1.0, "%s, kind %u, all of it: %.2f at most, and a sum went wrong %u times", VIBES[v].name, k, worst, in.rescued);
        }
    for (k = 0; k < NMADE; k++)                          /* the place changes, and the next note is another kind, where one is still loud */
        for (j = 0; j < NMADE; j++) {
            snd_vibe_t from = made_of(6, k), to = made_of(6, j);
            double usual = 0, then = 0;
            quiet_room(6);
            snd_vibe(&from);
            snd_set(P_AIR, 0), snd_set(P_BRIGHT, 0.3f), snd_set(P_FUZZY, 0.3f), snd_set(P_SHAPE, 0), snd_set(P_SNAP, 0), snd_set(P_METAL, 0), snd_set(P_CHONK, 0), snd_set(P_SOFT, 0.5f);
            go(0.3, 0);
            for (i = 0; i < SND_VOICES; i++)
                snd_note(45u + 5u * i, 0.8f, 0.5f, 0, 6);
            go(0.1, 0);
            go(0.02, &usual);
            snd_vibe(&to);
            for (i = 0; i < SND_VOICES; i++)
                snd_note(45u + 5u * i, 0.8f, 0.5f, 0, 6);
            go(0.006, &then);
            NEED(then < usual * 1.6 + 0.002, "from kind %u to kind %u it jumps by %.4f, where %.4f is usual", k, j, then, usual);
            jump = then / usual > jump ? then / usual : jump;
        }
    printf("  the kinds of voice: at most %.1f cents apart, %.2f at the loudest with everything up, and one after another the biggest step is %.2f of the usual\n", off, worst, jump);
}

int main(int argc, char **argv)
{
    if (argc > 3)
        owners((uint32_t)atoi(argv[2]), (uint32_t)atoi(argv[3]));
    else {
        gates();
        taking_over();
        other_side();
        moving_house();
        again();
        times();
        kinds();
        up_high();
    }
    printf("contract: %s\n", fails ? "BROKEN" : "kept");
    return fails != 0;
}

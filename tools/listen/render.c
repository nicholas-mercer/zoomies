/* SPDX-License-Identifier: GPL-3.0-only */
/* To hear it: the real play.h and the real sound.c, as the FM-1 has them, into a WAV. No limiter, no makeup: what differs between two of them is the music.
 *   render out=NAME.wav [seed=1] [vibe=0] [secs=30] [from=0] [zoom= key= mood= bpm= swing= pN=] [song=0] [flat=1] [plain=1] [do=BAR:WHAT:N[:N],...]
 *     from=0,600 out=x-%u.wav: several in one go, seconds in, named by the minute. What comes before is played and not written
 *     plain=1: not our sound, but a plain voice that hears only the MIDI that goes out: what somebody else's synth would be told. It is the same for every build
 *     shuffle=1 (with plain=1): a control. Each part's own notes, in any order, and late by anything up to half a bar
 *     flat=1: nobody has a place or an accent of their own (music.h). sound=VIBE: that one's sound under this one's music
 *     zed=N, chords=N: keep only N in 100 of Zed's steps, or of Mr. Pickles' strikes, always the same ones; for hearing a place with more room in it
 *     log=FILE (built with -DLAB, by tools/lab): everything that happened and when, to the frame; and once a second how it is. bits=24: nothing is rounded away
 *     say=SECS:WHO:NOTE:VEL:LONG,... (-DLAB): no music, only these notes (and :PAN, 0..1, if it matters), asked of sound.h directly: lead, spark, bass, chord (0 as loud: off), knob (NOTE is which, VEL where), vibe, rest, slam. dry=1: no echo, no room, nothing by chance
 *     only=1: of what is thrown, only what comes round. No bounces, and Pancake doesn't answer or learn: for hearing whether a return is known again
 *     do=: gestures, at a bar (4 or 4.5): tangle:PART:N, leash:PART:N (PART 4: everybody), catch:0|1, key:0..15, note:MIDI, call:WHO, drop, zoom:N
 *     and with app/trial.h's TRIAL_PERFORM: room:N (1 to 4 how deep, 0 back), finish:1 (0: never mind). They come in as the two controllers do (play_perform) */
#include "tune.h"
#include <math.h>
#ifdef LAB
/* play.h goes through these, so what is written down is what the sound is asked, on the frame it is asked. The sound itself is untouched */
#include "sound/sound.h"
static FILE *logged;
static uint32_t frame;                   /* rendered so far */
#define SAID(...) do { if (logged) { fprintf(logged, "%u,", (unsigned)frame); fprintf(logged, __VA_ARGS__); fputc('\n', logged); } } while (0)
static void log_note(uint32_t n, float v, float pan, int spark, float secs) { SAID("%s,%u,%.4f,%.5f,%.3f", spark ? "spark" : "lead", (unsigned)n, v, secs, pan); snd_note(n, v, pan, spark, secs); }
static void log_bass(uint32_t n, float v, float secs) { SAID("bass,%u,%.4f,%.5f,", (unsigned)n, v, secs); snd_bass(n, v, secs); }
static void log_chord(uint32_t w, uint32_t n, float v) { SAID("chord,%u,%.4f,,%u", (unsigned)n, v, (unsigned)w); snd_chord(w, n, v); }
static void log_chord_off(void) { SAID("chord_off,,,,"); snd_chord_off(); }
static void log_bass_off(void) { SAID("bass_off,,,,"); snd_bass_off(); }
static void log_rest(void) { SAID("rest,,,,"); snd_rest(); }
static void log_beat(void) { SAID("beat,,,,"); snd_beat(); }
static void log_rise(float s) { SAID("rise,,,%.4f,", s); snd_rise(s); }
static void log_hush(void) { SAID("hush,,,,"); snd_hush(); }
static void log_slam(uint32_t n) { SAID("slam,%u,,,", (unsigned)n); snd_slam(n); }
static void log_render(int32_t *lr, uint32_t n, float gain) { snd_render(lr, n, gain); frame += n; }
#define snd_note log_note
#define snd_bass log_bass
#define snd_chord log_chord
#define snd_chord_off log_chord_off
#define snd_bass_off log_bass_off
#define snd_rest log_rest
#define snd_beat log_beat
#define snd_rise log_rise
#define snd_hush log_hush
#define snd_slam log_slam
#define snd_render log_render
#endif
#include "play.h"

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
#ifdef LAB
    if ((p >> 8 & 0xFFu) < 0xF0u)
        SAID("%s,%u,%.4f,,%u", st == 0x90u && vel ? "midi_on" : st == 0xB0u ? "midi_all_off" : "midi_off", (unsigned)note, vel / 127.0, (unsigned)ch + 1u);
    else if ((p >> 8 & 0xFFu) == 0xF8u)
        SAID("midi_clock,,,,");
#endif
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
        if (!strcmp(what, "play")) play_ask(CMD_PLAY, (uint32_t)a);
        if (!strcmp(what, "knob")) snd_set((uint32_t)a, (float)b / 100.0f);
        if (!strcmp(what, "zoom")) play_ask(CMD_ZOOM, (uint32_t)a);
#ifndef BASELINE
        if (!strcmp(what, "tangle")) play_ask(CMD_TANGLE, (uint32_t)a << 8 | (uint32_t)b);
        if (!strcmp(what, "leash")) play_ask(CMD_LEASH, (uint32_t)a << 8 | (uint32_t)b);
        if (!strcmp(what, "note")) play_visit(9u | 0x90u << 8 | (uint32_t)a << 16 | 100u << 24, PORT_TRS);           /* (the jack: what a new FM-1 listens to) */
#endif
#if defined TRIAL_PERFORM && TRIAL_PERFORM
        if (!strcmp(what, "room")) play_perform(11u | 0xB0u << 8 | CC_ROOM << 16 | (uint32_t)a << 24);
        if (!strcmp(what, "finish")) play_perform(11u | 0xB0u << 8 | CC_END << 16 | (a ? 127u : 0u) << 24);
#endif
#if defined TRIAL_GROOVE && TRIAL_GROOVE   /* groove:N, as controller 22 has it: 1 the low pattern answers what is tapped, 2 the tune does, 0 leave */
        if (!strcmp(what, "groove")) play_groove(11u | 0xB0u << 8 | CC_GROOVE << 16 | (uint32_t)a << 24);
#endif
#ifdef SND_TIMED                         /* (a build from before 1.8.0 has none) lean:WHAT:N, a hand on PAWS ON; tempo:N, ten times the BPM. timed=MASK says which are in time */
        if (!strcmp(what, "lean")) snd_lean((uint32_t)a, (float)b / 100.0f);
        if (!strcmp(what, "tempo")) play_ask(CMD_TEMPO, (uint32_t)a);
#endif
        next_do = strchr(next_do, ',');
        next_do = next_do ? next_do + 1 : 0;
    }
}

#ifdef LAB
static const char *next_say;
static void say(void)                    /* from the block it is due in */
{
    char who[8];
    double at, vel, secs, pan = 0.5;
    int note;
    while (next_say && *next_say && sscanf(next_say, "%lf:%7[a-z]:%d:%lf:%lf:%lf", &at, who, &note, &vel, &secs, &pan) >= 5 && frame >= at * 44100) {
        if (!strcmp(who, "lead") || !strcmp(who, "spark")) snd_note((uint32_t)note, (float)vel, (float)pan, who[0] == 's', (float)secs);
        if (!strcmp(who, "bass")) snd_bass((uint32_t)note, (float)vel, (float)secs);
        if (!strcmp(who, "chord")) { if (vel > 0) snd_chord((uint32_t)secs, (uint32_t)note, (float)vel); else snd_chord_off(); }
        if (!strcmp(who, "knob")) { SAID("knob,%u,%.4f,,", (unsigned)note, vel); snd_set((uint32_t)note, (float)vel); }
        if (!strcmp(who, "vibe")) { SAID("vibe,%u,,,", (unsigned)note); snd_vibe(&profile((uint32_t)note % NVIBES)->snd); }
        if (!strcmp(who, "rest")) snd_rest();
        if (!strcmp(who, "slam")) snd_slam((uint32_t)note);
        pan = 0.5;
        next_say = strchr(next_say, ',');
        next_say = next_say ? next_say + 1 : 0;
    }
}
static void once_a_second(const int32_t *lr)     /* of all of it, however long: what a WAV of a night would have to be read for */
{
    static double peak, sum, mean[2], limit = 1;
    static uint32_t n;
    snd_probe_t p;
    uint32_t i, gates = 0;
    snd_probe(&p);
    limit = p.limit < limit ? p.limit : limit;
    for (i = 0; i < 512u; i++) {
        double x = lr[i] / 8388608.0;
        peak = fabs(x) > peak ? fabs(x) : peak, sum += x * x, mean[i & 1u] += x;
    }
    if (++n < 172u)
        return;
    for (i = 0; i < SND_VOICES; i++)
        gates += p.voice[i].gate > 0;
    gates += (p.bass.gate > 0) + (p.chord.gate > 0);
    SAID("second,%u,%.6f,%.6f,%.6f/%.3f/%u", (unsigned)gates, peak, sqrt(sum / (512.0 * n)), fmax(fabs(mean[0]), fabs(mean[1])) / (256.0 * n), limit, (unsigned)p.rescued);
    peak = sum = mean[0] = mean[1] = 0, limit = 1, n = 0;
}
#endif

static int plain;
static void block(int32_t *lr)
{
    uint32_t i;
    gestures();
    for (i = 0; i < 64u; i++)
        if (later[i].in && !--later[i].in)
            strike(later[i].ch, later[i].note, later[i].vel);
#ifdef LAB
    say();
    play_render(lr, 256, 1.0f);
#ifndef BASELINE
    if (num("only", 0))
        for (mus.nheard = 0, i = 0; i < MUS_BOUNCES; i++)
            mus.bounce[i].live = 0;
#endif
    once_a_second(lr);
#else
    play_render(lr, 256, 1.0f);
#endif
    for (i = 0; plain && i < 256u; i++)
        lr[2u * i] = lr[2u * i + 1u] = (int32_t)(plainly() * 8388607.0);
}

int main(int argc, char **argv)
{
    static int32_t lr[512];
    creation_t c;
    uint32_t i, blocks, skip, b = 0, vibe, sound, bytes;
    char *from, froms[200], knob[8];
    argn = argc, args = argv;
    if (!arg("out", 0))
        return 2;
    bytes = num("bits", 16) == 24 ? 3u : 2u;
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
#ifndef BASELINE
    for (i = 0; i < 16u && num("zed", 100) < 100; i++)
        if ((i * 41u + 17u) % 100u >= (uint32_t)num("zed", 100))
            c.ph.home[32u + i] = c.ph.cur[32u + i] = (uint8_t)(c.ph.home[32u + i] & 127u);
#endif
#ifndef BASELINE
    for (i = 1; i < 16u && num("chords", 100) < 100; i++)                /* (never the first) */
        if ((i * 41u + 17u) % 100u >= (uint32_t)num("chords", 100))
            c.ph.home[64u + i] = c.ph.cur[64u + i] = (uint8_t)(c.ph.home[64u + i] & 127u);
#endif
    plain = num("plain", 0);
    shuffled = num("shuffle", 0);
    next_do = arg("do", 0);
    blocks = (uint32_t)num("secs", 30) * 44100u / 256u;
    play_init(c.ph.seed, c.vibe);
    play_become(&c, 0);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)c.p[i] / 100.0f);
    play_cmds();
#ifdef MADE_LEAST                        /* (a build from before there were kinds has none) */
    {
        static snd_vibe_t as;            /* kind=K: Pancake is made of that (sound.h MADE_*); zkind=K: Zed; stiff=, dull=, breath= in hundredths, for both; string=N: G's */
        as = THE_PROFILE(sound)->snd;
        as.pancake.kind = (uint8_t)num("kind", as.pancake.kind), as.zed.kind = (uint8_t)num("zkind", as.zed.kind);
        if (arg("stiff", 0)) as.pancake.stiff = as.zed.stiff = (float)num("stiff", 0) / 100.0f;
        if (arg("dull", 0)) as.pancake.dull = as.zed.dull = (float)num("dull", 0) / 100.0f;
        if (arg("breath", 0)) as.pancake.breath = as.zed.breath = (float)num("breath", 0) / 100.0f;
        if (arg("string", 0)) as.voice.string = (float)num("string", 0) / 100.0f;
        if (arg("touch", 0)) as.chord.touch = (float)num("touch", 0) / 100.0f;
        if (arg("cross", 0)) as.chord.cross = (float)num("cross", 0) / 100.0f;   /* (tools/mono: -100 .. 100) */
        snd_vibe(&as);
    }
#else
    snd_vibe(&THE_PROFILE(sound)->snd);
#endif
#ifdef SND_TIMED
    snd_timed((uint32_t)num("timed", 0));
#endif
    if (!num("song", 1))
        music_song(&mus, 0);
#ifndef BASELINE
    mus.flat = (uint8_t)num("flat", 0);
#endif
    music_top(&mus);
#ifdef LAB
    logged = arg("log", 0) ? fopen(arg("log", 0), "w") : 0;
    if (logged) {
        fprintf(logged, "# vibe %u %s, seed %u, bpm10 %u, swing %u, world %u\nframe,what,note,vel,secs,more\n", (unsigned)vibe, VIBES[vibe].name, (unsigned)c.ph.seed, (unsigned)play_bpm10, (unsigned)mus.swing, (unsigned)mus.made);
    }
    next_say = arg("say", 0);
    if (next_say)
        mus.playing = 0;
    if (num("dry", 0))
        snd_set(P_ECHO, 0), snd_set(P_ROOMY, 0), snd_set(P_SWIRL, 0), snd_set(P_PUMP, 0), snd_set(P_AIR, 0), snd_set(P_AMOUNT, 0);
    if (next_say || num("settled", 0))
        snd_silence();                   /* (the knobs are where they were put, from the first frame) */
#endif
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
        fwrite("RIFF", 1, 4, f), le(f, 36u + blocks * 512u * bytes, 4), fwrite("WAVEfmt ", 1, 8, f), le(f, 16, 4), le(f, 1, 2), le(f, 2, 2), le(f, 44100, 4), le(f, 88200u * bytes, 4), le(f, 2u * bytes, 2), le(f, 8u * bytes, 2);
        fwrite("data", 1, 4, f), le(f, blocks * 512u * bytes, 4);
        for (; b < end; b++) {
            block(lr);
            held += snd_limiting() < 0.89f;          /* a decibel or more */
            for (i = 0; i < 512u; i++) {
                double x = lr[i] / 256.0;            /* 24 bits to 16 */
                sum += x * x, n++;
                peak = fabs(x) > peak ? fabs(x) : peak;
                if (bytes == 3u) {
                    le(f, (uint32_t)lr[i] & 0xFFFFFFu, 3);
                    continue;
                }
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

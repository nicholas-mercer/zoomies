/* SPDX-License-Identifier: GPL-3.0-only */
/* The music playing the sound. Who owns what:
 *
 *   the audio interrupt (play_render)  mus, the MIDI out, the clock that comes in. Nobody else writes them
 *   the main loop                      the player's settings (app.c). It asks through a queue: it alone moves cmd_w, the
 *                                      interrupt alone moves cmd_r, and a request is written before cmd_w says it is there
 *   both, under plat_lock              coming (a whole creation, taken in one go) and play_look's copy of mus
 *
 * All of it is on the first core (the second only works out voices, inside snd_render, and is done before that returns), and
 * the interrupt runs whole between two instructions of the main loop. A full queue drops a request and
 * says so (play_missed): the main loop then sends everything again, whole. */
#pragma once
#include "plat.h"
#include "vibes.h"
#include "save/creation.h"

enum { CMD_DROP, CMD_ZOOM, CMD_PLAY, CMD_OCTAVE, CMD_TEMPO, CMD_KEY, CMD_MOOD, CMD_SWING, CMD_CATCH, CMD_CHAOS, CMD_TOY,
       CMD_CALL, CMD_CHARGE, CMD_SONG, CMD_CHEER, CMD_TANGLE, CMD_LEASH, CMD_BECOME, CMD_MINE,
#if TRIAL_PERFORM
       CMD_ROOM, CMD_END,               /* music/perform.h: how deep, 0 back; 1 end it, 0 never mind */
#endif
#if TRIAL_GROOVE
       CMD_GROOVE,                      /* music/groove.h: GRV_TUNE your rhythm is listened for, 0 leave */
#endif
};
enum { MINE_AIR_OUT, MINE_AIR_BACK, MINE_OUT, MINE_BACK };  /* CMD_MINE: what you threw, out of the air or a caught tune, and back */
typedef struct { uint8_t what; uint32_t v; } cmd_t;
#define CMD_Q 64u                        /* a power of two */
_Static_assert(NVIBES == SAVE_VIBES, "save/creation.h: SAVE_VIBES");

_Static_assert(MUS_TICKS == 24, "sound/timed.h: a beat, and a bar of 16 steps");
static music_t mus;
static passes_t passes;                  /* the last times round, as they were heard: play_last */
static volatile cmd_t cmd_q[CMD_Q];
static volatile uint32_t cmd_w, cmd_r;
static uint8_t play_missed;              /* main loop: a request found no room */
static creation_t coming;                /* what CMD_BECOME brings: always the latest */
static puts_t coming_puts;               /* .. and which notes in its tune are yours */
static volatile uint8_t coming_new;      /* .. and it has not been taken yet */
static uint32_t play_frac, play_bpm10 = 1200;
static uint8_t chord_gone;

/* ---------------------------------------------------------------- MIDI --- */
/* Everyone plays out over USB on a channel of their own (1 Pancake and your yarn, 2 Zed, 3 G, 4 Mr. Pickles), with a clock.
 * The FM-1's jack is an in only: a drum machine there, or a computer, can lead instead, and then no clock is sent back.
 * Notes that come in are yarn (play_visit).
 * A note goes out only with room left to let go of every one that is on, and a note-off that finds no room waits. */
#define OWED 16u
#define HOLD 0xFFFFu
static struct { uint8_t note, ch, over; uint16_t left; } owed[OWED];     /* the note-offs to come, in ticks; ch 0xFF: none;
                                                                         * over: due, and still waiting for room */
#define SENT 16u
static struct { uint8_t note; uint32_t block; } sent[SENT];     /* the last notes that went out, and when: so what comes straight back is known for what it is */
static uint32_t sent_w;
static struct { uint32_t from, n, last, seen, ours, many; uint8_t who; } visit;         /* play_visit */
static volatile uint8_t visit_from;      /* NOTES_*: whose notes count. The main loop's to say, the interrupt's to read */
static uint8_t start_due;                /* Start goes out on the next bar, so what follows us counts the same bars */
static uint8_t stop_due;
static uint32_t link;
static volatile uint8_t led;             /* following a clock that comes in */
static uint8_t led_new;                  /* told to start, its tempo not known yet: a tick waits for its clock */
static int led_port;                     /* .. from here, and from nowhere else until it has been quiet for a second */
static uint32_t led_at, led_n, led_from, led_quiet, play_block;
static int32_t led_err;
static volatile uint8_t play_said;       /* 1: a Start came in, 2: a Stop; the main loop takes it. (3, with TRIAL_PERFORM: it ended by itself) */

static int midi(uint32_t st, uint32_t a, uint32_t b)     /* 0: no room, or nobody there */
{
    if (!plat_midi_out_room(TO_USB))
        return 0;
    plat_midi_send(((st >= 0xF0u ? 0x0Fu : st >> 4) | st << 8 | a << 16 | b << 24), TO_USB);
    return 1;
}

static int midi_off(uint32_t i)
{
    owed[i].over = !midi(0x80u | owed[i].ch, owed[i].note, 0);
    if (!owed[i].over)
        owed[i].ch = 0xFF;
    return !owed[i].over;
}

static void midi_all_off(uint32_t ch)    /* 16: everyone */
{
    uint32_t i;
    for (i = 0; i < OWED; i++)
        if (owed[i].ch != 0xFFu && (ch > 15u || owed[i].ch == ch))
            midi_off(i);
}

static void midi_note(uint32_t ch, uint32_t note, uint32_t vel, uint32_t ticks)
{
    uint32_t i, at = OWED, busy = 0;
    for (i = 0; i < OWED; i++) {
        if (owed[i].ch == ch && owed[i].note == note && !midi_off(i))
            return;                      /* the same note again: let go first, or not at all */
        if (owed[i].ch == 0xFFu)
            at = i;
        else
            busy++;
    }
    if (at == OWED || plat_midi_out_room(TO_USB) < busy + 4u)
        return;                          /* never a note that could not be let go of */
    midi(0x90u | ch, note, vel ? vel : 1u);
    owed[at].ch = (uint8_t)ch;
    owed[at].note = (uint8_t)note;
    owed[at].over = 0;
    owed[at].left = (uint16_t)ticks;
    sent[sent_w % SENT].note = (uint8_t)note;
    sent[sent_w++ % SENT].block = play_block;
}

static void midi_catch_up(void)          /* every block, playing or not: what is still waiting to go out */
{
    uint32_t i;
    if (link != plat_midi_out_link()) {  /* a computer, just plugged in: it knows of nothing we had on */
        if (plat_midi_out_room(TO_USB) < 8u)
            return;
        link = plat_midi_out_link();
        for (i = 0; i < 4u; i++)
            midi(0xB0u | i, 123, 0);     /* (and if it was only the cable, whatever it still holds) */
        for (i = 0; i < OWED; i++)
            owed[i].ch = 0xFF;
        start_due = 1;
        stop_due = 0;
    }
    for (i = 0; i < OWED; i++)
        if (owed[i].ch != 0xFFu && owed[i].over)
            midi_off(i);
    if (stop_due && midi(0xFC, 0, 0))
        stop_due = 0;
}

/* Each tick of the tempo, whether the band plays or naps: the notes that are on are a tick nearer to being let go. Ticks go by at the tempo while it naps too
 * (play_render), and only the music stands still: so a key pressed then is on for as long over MIDI as it sounds inside, and is let go without anybody pressing PLAY */
static void midi_let_go(void)
{
    uint32_t i;
    for (i = 0; i < OWED; i++)
        if (owed[i].ch != 0xFFu && !owed[i].over && owed[i].left != HOLD && !owed[i].left--)
            midi_off(i);
}

static void midi_tick(void)              /* before each tick of the music */
{
    if (led || led_new)
        start_due = 1;                   /* (for when we lead again) */
    else if (start_due && !stop_due && mus.now % (16u * MUS_TICKS) == 0u && midi(0xFA, 0, 0))
        start_due = 0;
    midi_let_go();
    if (!led && !led_new && mus.now % (MUS_TICKS / 6u) == 0u)
        midi(0xF8, 0, 0);                /* 24 a beat */
}

/* ---------------------------------------------------- the main loop asks --- */
static int play_ask(uint32_t what, uint32_t v)           /* 0 when the queue is full */
{
    if (cmd_w - cmd_r >= CMD_Q) {
        play_missed = 1;
        return 0;
    }
    cmd_q[cmd_w % CMD_Q].what = (uint8_t)what;
    cmd_q[cmd_w % CMD_Q].v = v;
    cmd_w++;
    return 1;
}

static void play_become(const creation_t *c, const puts_t *yours)        /* all of it at once, or none of it yet. yours 0: nobody knows whose notes are whose */
{
    static const puts_t NONE;
    uint32_t f = plat_lock();
    coming = *c;
    coming_puts = yours ? *yours : NONE;
    coming_new = 1;
    plat_unlock(f);
    play_ask(CMD_BECOME, 0);
}

static void play_look(music_t *to)       /* the music as it is now, whole; or as it will be, if it has yet to change */
{
    uint32_t f = plat_lock();
    memcpy(to, &mus, sizeof mus);
    plat_unlock(f);
    to->log = 0;                         /* (a copy writes nothing down) */
    if (coming_new) {                    /* (only the main loop writes coming, so it is still what was asked for) */
        music_put(to, &coming.ph);
        to->puts = coming_puts;
    }
}

static void mine(music_t *m, uint32_t what)              /* CMD_MINE: the interrupt's on mus, the main loop's on its copy */
{
    switch (what) {
    case MINE_AIR_OUT: music_clear_air(m); break;
    case MINE_AIR_BACK: music_air_back(m); break;
    case MINE_OUT: music_take_out(m); break;
    default: music_put_back(m);
    }
}

static uint32_t play_last(pass_t *to)    /* the last whole time round. -> how many there have been */
{
    uint32_t f = plat_lock(), n = passes.done;
    *to = passes.pass[passes.at ^ 1u];
    plat_unlock(f);
    return n;
}

static void play_vibe(uint32_t vibe)     /* its world and its sound; key, mood and tempo are asked for apart: they may be yours */
{
    mus.feel = (uint8_t)vibe;
    snd_vibe(&profile(vibe)->snd);
}

static void play_tempo(uint32_t bpm10)
{
    play_bpm10 = bpm10;
    snd_tempo(bpm10);
}

static uint8_t play_root(uint32_t key) { return (uint8_t)(key > 6u ? 36u + key : 48u + key); }     /* 43 .. 54 */

static void play_init(uint32_t seed, uint32_t vibe)
{
    const profile_t *v;
    uint32_t i;
    for (i = 0; i < OWED; i++)
        owed[i].ch = 0xFF;
    start_due = 1;
    stop_due = led = led_new = coming_new = play_missed = play_said = 0;
    led_n = 0;
    cmd_r = cmd_w;
    play_frac = play_block = 0;
    memset(&visit, 0, sizeof visit);
    sent_w = 0;
    snd_init();
    music_init(&mus, seed);
    memset(&passes, 0, sizeof passes);
    mus.log = &passes;
    v = profile(vibe);
    play_vibe(vibe);
    mus.root = play_root(v->key);
    mus.mood = v->mood;
    mus.swing = v->swing;
    play_tempo(v->bpm10);
    music_seed(&mus, seed);              /* again, in this vibe's world */
}

static void play_resting(void)           /* those in bed let go of what they hold */
{
    if (!music_awake(&mus, WHO_PICKLES)) {
        snd_chord_off();
        midi_all_off(3);
    } else if (chord_gone) {
        music_chord(&mus);
    }
    chord_gone = !music_awake(&mus, WHO_PICKLES);
    if (!music_awake(&mus, WHO_G)) {
        snd_bass_off();
        midi_all_off(2);
    }
}

static void play_take(void)              /* CMD_BECOME */
{
    const creation_t *c = &coming;
    uint32_t i;
    play_vibe(c->vibe);
    mus.zoom = c->zoom;
    mus.octave = c->octave;
    mus.root = play_root(c->key);
    mus.mood = c->mood;
    mus.swing = c->swing;
    if (!led)
        play_tempo(c->bpm10);
    for (i = 0; i < NCHAOS; i++)
        mus.chaos[i] = c->p[P_TANGLE + i];
    music_put(&mus, &c->ph);
    mus.puts = coming_puts;
    play_resting();
    coming_new = 0;
}

static void play_cmds(void)
{
    while (cmd_r != cmd_w) {
        uint32_t what = cmd_q[cmd_r % CMD_Q].what, v = cmd_q[cmd_r % CMD_Q].v;
        cmd_r++;
        switch (what) {
        case CMD_DROP: music_drop(&mus, v, 112); break;
        case CMD_ZOOM: mus.zoom = (uint8_t)v; break;
        case CMD_OCTAVE: mus.octave = (int8_t)((int32_t)v - 2); break;
        case CMD_TEMPO:
            if (!led)                    /* (while a clock leads, the tempo is its) */
                play_tempo(v);
            break;
        case CMD_KEY: mus.root = play_root(v); break;
        case CMD_MOOD: mus.mood = (uint8_t)v; break;
        case CMD_SWING: mus.swing = (uint8_t)v; break;
        case CMD_CATCH: music_catch(&mus, v); break;
        case CMD_CHAOS: mus.chaos[v >> 8 & 3u] = (uint8_t)v; break;
        case CMD_TOY: music_toy(&mus, v); break;
        case CMD_CALL:
            music_call(&mus, v & 3u);
            play_resting();
            break;
        case CMD_CHARGE: music_charge(&mus); break;
        case CMD_TANGLE: music_tangle(&mus, v >> 8, v & 0xFFu); break;
        case CMD_LEASH: music_leash(&mus, v >> 8, v & 0xFFu); break;
        case CMD_SONG:
            music_song(&mus, v);
            play_resting();
            break;
        case CMD_CHEER: mus.cheer_next = (uint8_t)v; break;
        case CMD_BECOME: play_take(); break;
        case CMD_MINE: mine(&mus, v); break;
#if TRIAL_PERFORM
        case CMD_ROOM: music_room(&mus, v); break;
        case CMD_END: music_end(&mus, v); break;
#endif
#if TRIAL_GROOVE
        case CMD_GROOVE: music_groove(&mus, v); break;
#endif
        case CMD_PLAY:
            if (mus.playing && !v && !led)
                stop_due = 1;
            if (!mus.playing && v)
                start_due = 1;
#if TRIAL_PERFORM
            if (!v)
                music_halt(&mus);        /* (an ending that was on its way, or ringing, is over at once: PLAY never waits) */
#endif
            mus.playing = (uint8_t)v;
            if (!v) {
                snd_rest();
                midi_all_off(16);
            }
            break;
        default: break;
        }
    }
}

static void play_events(void)
{
    uint32_t i;
    for (i = 0; i < mus.nev; i++) {
        const mevent_t *e = &mus.ev[i];
        float vel = (float)e->vel / 127.0f, secs;
        uint32_t ticks = mus.ev_len[i];
        secs = (float)ticks * 6.25f / (float)play_bpm10;         /* (the same length inside as over MIDI) */
        switch (e->kind) {
        case EV_NOTE: midi_note(0, e->note, e->vel, ticks); break;
        case EV_SPARK: midi_note(1, e->note, e->vel, ticks); break;
        case EV_BASS: midi_note(2, e->note, e->vel, ticks); break;
        case EV_CHORD:
            if (!e->arg)
                midi_all_off(3);
            midi_note(3, e->note, e->vel, HOLD);
            break;
        case EV_LIFT: midi_all_off(3); break;
        case EV_HUSH: midi_all_off(16); break;
#if TRIAL_PERFORM
        case EV_LOW_OFF: midi_all_off(2); break;
#endif
        default: break;
        }
        switch (e->kind) {
        case EV_NOTE: snd_note(e->note, vel, (float)e->arg / 127.0f, 0, secs); break;
        case EV_SPARK: snd_note(e->note, vel, (float)e->arg / 127.0f, 1, secs); break;
        case EV_BASS: snd_bass(e->note, vel, secs); break;
        case EV_CHORD: snd_chord(e->arg, e->note, vel); break;
        case EV_LIFT: snd_chord_off(); break;
        case EV_RISE: snd_rise((float)e->arg * 150.0f / (float)play_bpm10); break;
        case EV_HUSH: snd_hush(); break;
        case EV_SLAM: snd_slam(e->note); break;
#if TRIAL_PERFORM
        case EV_LOW_OFF: snd_bass_off(); break;
#endif
        default: snd_beat();
        }
    }
    mus.nev = 0;
}

/* a clock from outside: 24 a beat, 4 of our ticks each. Its messages are read once a block, so a single one says little:
 * the tempo comes from a beat of them, and where we are in the beat is steered, never jumped */
static void play_led(uint32_t st, int port)
{
    if ((led || led_n || led_new) && port != led_port)
        return;                          /* two clocks at once: the first one leads until it stops */
    led_port = port;
    if (st == 0xF8u) {
        uint32_t beat = 24u;
        led_quiet = 0;
        if (!led_n++)
            led_from = play_block;
        if (led_n > beat && (led_n - 1u) % beat == 0u) {
            uint32_t blocks = play_block - led_from;     /* since the first: the longer it runs the surer it is */
            uint32_t beats = (led_n - 1u) / beat;
            if (blocks) {                                /* bpm10 = beats * 600 / (blocks * 256 / 44100) */
                uint32_t t = beats * 103360u / blocks;
                if (t >= 300u && t <= 3000u)
                    play_tempo(t);
            }
            led = 1;
            led_new = 0;
            if (beats >= 8u) {                           /* and starts again, to go along with a tempo that changes */
                led_n = 1;
                led_from = play_block;
            }
        }
        led_at += 4u;
        led_err = (int32_t)(led_at - mus.now);
        if (!led_new && (led_err > 48 || led_err < -48)) {             /* half a beat out: it was never together. This is the beat now */
            led_at = mus.now;
            led_err = 0;
        }
    } else if (st == 0xFAu || st == 0xFBu) {
        if (st == 0xFAu)
        {
            puts_t yours = mus.puts;     /* (from the first bar again, but the tune is the same, and so are yours in it) */
            music_top(&mus);
            mus.puts = yours;
        }
        play_frac = 0;
        led_at = mus.now - 4u;                           /* the first clock after Start is the downbeat */
        led_n = 0;
        led_quiet = 0;
        led_new = !led;
        mus.playing = 1;
        play_said = 1;
    } else if (st == 0xFCu) {
        led_new = 0;
#if TRIAL_PERFORM
        music_halt(&mus);
#endif
        mus.playing = 0;
        snd_rest();
        midi_all_off(16);
        play_said = 2;
    }
}

/* A note from outside, over USB or into the jack: yarn, like a white key, the one nearest to it in the mood we have. It never moves the key, the mood or the
 * tempo, it doesn't wake a band that naps, and it leaves what you caught alone. Called in the audio interrupt, so everything here is bounded:
 *
 *   from where         visit_from. To begin with, only the jack: nothing of ours goes out there, so an echo of us can't come in by it unless somebody has wired one.
 *                      A computer hands on whatever it is told to, our own notes too, so its notes count only once you have said so
 *   what counts        a note-on that is louder than 0. Its length is a ball's: note-offs (and note-ons at 0), held notes, pedals, wheels, pressure and
 *                      programs are read and dropped, so nothing can be left hanging, whatever is unplugged when
 *   whose              any channel but 10 (drums). Whoever plays first is who we listen to, port and channel, until two seconds have gone by without them
 *   how many           VISITS in half a second. The rest is dropped, and counted
 *   our own, back      a computer that sends us what we send would have us chase our own tail. A note that went out less than SAME_MS ago is not a visitor.
 *                      What we can't know: one that comes back later than that, or moved to another note. Then VISITS is what keeps it small,
 *                      and visit_from is what stops it */
#define VISITS 8u
#define SAME_BLOCKS 52u                  /* 0.3 s */
static void play_visit(uint32_t pkt, int port)
{
    uint32_t st = pkt >> 8 & 0xFFu, note = pkt >> 16 & 0x7Fu, vel = pkt >> 24 & 0x7Fu, who = 0x80u | ((uint32_t)port & 7u) << 4 | (st & 15u), i;
    if ((pkt & 15u) != 9u || st >> 4 != 9u || !vel || (st & 15u) == 9u || visit_from == NOTES_NONE || (visit_from == NOTES_JACK && port != PORT_TRS))
        return;
    for (i = 0; i < SENT && i < sent_w; i++)
        if (sent[i].note == note && play_block - sent[i].block < SAME_BLOCKS) {
            visit.ours++;
            return;
        }
    if (visit.who != who && visit.who && play_block - visit.last < 345u)
        return;
    visit.who = (uint8_t)who;
    visit.last = play_block;
    if (play_block - visit.from >= 86u) {
        visit.from = play_block;
        visit.n = 0;
    }
    if (visit.n >= VISITS) {
        visit.many++;
        return;
    }
    visit.n++;
    visit.seen++;
    music_visit(&mus, music_key(&mus, note), vel);
}

#if TRIAL_PERFORM
/* The experiment's own way in, so that it can be played with a mouse, one hand or any controller while the keys it may one day have are still to be chosen
 * (docs/little-performance/CONTRACT.md): controller 20 is the room, 0 back and 1 to 4 how deep; controller 21 the ending, 64 and up end it, under that never mind.
 * Any channel, USB or the jack, whatever NOTES IN says: these are no notes. Called in the audio interrupt, which the music is: so they are done on the spot. 1: it was one */
#define CC_ROOM 20u
#define CC_END 21u
static int play_perform(uint32_t pkt)
{
    uint32_t cc = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu;
    if ((pkt & 15u) != 11u || (pkt >> 12 & 15u) != 11u || (cc != CC_ROOM && cc != CC_END))
        return 0;
    if (cc == CC_ROOM)
        music_room(&mus, v > 4u ? 4u : v);
    else
        music_end(&mus, v >= 64u);
    return 1;
}
#endif

#if TRIAL_GROOVE
/* Borrow my groove from outside, for a controller or one hand (docs/borrow-my-groove/CONTRACT.md): controller 22, on any channel, USB or the jack. 0 leaves, anything
 * else asks, and whoever has the tune answers. (PAWS ON's fourth face is its place on the instrument: app.c.) In the audition's build (TRIAL_GROOVE 2) it is 0 leave,
 * 1 the low pattern answers, 2 the tune does, and anything else is left alone. In the audio interrupt, as the room's are. 1: it was one */
#define CC_GROOVE 22u
static int play_groove(uint32_t pkt)
{
    uint32_t cc = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu;
    if ((pkt & 15u) != 11u || (pkt >> 12 & 15u) != 11u || cc != CC_GROOVE)
        return 0;
#if TRIAL_GROOVE > 1
    if (v <= GRV_TUNE)
        music_groove(&mus, v);
#else
    music_groove(&mus, v ? GRV_TUNE : 0u);
#endif
    return 1;
}
#endif

static void play_render(int32_t *lr, uint32_t n, float gain)
{
    /* ticks in SND_SUB frames, in 1/65536: bpm / 60 * 96 ticks a second, so bpm10 * 7.60871 (no 64-bit divide: the
     * FM-1 has none to spare in the audio interrupt) */
    uint32_t inc = play_bpm10 * 498645u >> 16, i;
    play_block++;
    midi_catch_up();
    if (led || led_n || led_new) {
        if (++led_quiet > 172u) {        /* a second without: on our own again, at the tempo it had. We never stop for it */
            led = led_new = 0;
            led_n = 0;
        } else if (led) {
            inc = (uint32_t)((int32_t)inc + (int32_t)(inc >> 7) * (led_err > 12 ? 12 : led_err < -12 ? -12 : led_err));
        }
    }
    if (led_new) {                       /* the first beat after a Start: along with its clocks, one by one */
        int32_t behind = (int32_t)(led_at + 4u - mus.now);
        inc = behind <= 0 ? 0u : behind > 8 ? inc * 4u : inc;
    }
    play_cmds();
    play_events();
    for (i = 0; i < n; i += SND_SUB) {
        play_frac += inc;
        while (play_frac >= 65536u) {
            play_frac -= 65536u;
            if (mus.playing)
                midi_tick();
            else
                midi_let_go();           /* (no clock and no Start while it naps: only what is still on) */
            music_tick(&mus);
            play_events();
#if TRIAL_PERFORM
            if (mus.perf.ended) {        /* it has ended by itself: every note was let go a step ago, so the Stop that follows cuts nothing. Following a clock, none is sent */
                mus.perf.ended = 0;
                stop_due = !led;
                snd_rest();
                midi_all_off(16);
                play_said = 3;
            }
#endif
        }
        snd_where(mus.now ? mus.now - 1u : 0u, mus.now ? (float)play_frac * (1.0f / 65536.0f) : 0.0f, mus.playing);       /* (the tick that sounds, and how far into it) */
        snd_render(lr + 2u * i, SND_SUB, gain);
    }
}

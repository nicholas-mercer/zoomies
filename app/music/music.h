/* SPDX-License-Identifier: GPL-3.0-only */
/* The music: four patterns, one a pet, each as long as it likes, over one pulse and one harmony. docs/design-by-playing/DESIGN.md has the why.
 *
 * A pattern is steps: a value, an accent, and whether anything sounds there. Every sixteenth each head moves on by one, and comes round when its own
 * pattern does. A step may change just before it sounds (TANGLE), never after: so what is stored is always what was last heard.
 *
 * Whole numbers only, so the browser and the FM-1 always agree, and it knows nothing of the screen or the sound. Every chance is a hash of the seed, the
 * bar and the place: a key pressed or a screen drawn uses up nobody's luck. Every loop is as long as a pattern, a table or a queue, never longer. */
#pragma once
#include <stdint.h>
#include "../trial.h"

#define MUS_TICKS 24                     /* a sixteenth */
#define MUS_STEPS 32                     /* the most steps a pattern has, and the two bars your yarn hangs in */
#define MUS_EVENTS 16
#define MUS_WAITS 24u                    /* notes thought of and not sounded yet */
#define MUS_AHEAD 6u                     /* ticks: how early a step is thought about, so a part can come in before the beat */
#define MUS_BOUNCES 4
#define MUS_KEEP 4                       /* dropped yarn stays this many times round */
#define MUS_HEARD 8                      /* the most of what you threw that Pancake answers */
#define MUS_PAUSE 8                      /* steps of nothing from you, and it is his turn */
#define MUS_ROUND 4u                     /* bars: a time round, for catching it afterwards */
#define MUS_PUTS 24u                     /* notes of yours in a caught tune that can still be told apart and taken out. More: the oldest is the tune's */
#define MUS_WAYS 8u                      /* the most chords before they start over */

enum { MOOD_MOODY, MOOD_MIDNIGHT, MOOD_SPOOKY, MOOD_SUNNY, MOOD_COZY, NMOODS };

enum { EV_NOTE, EV_SPARK, EV_BASS, EV_CHORD, EV_BEAT, EV_RISE, EV_HUSH, EV_SLAM, EV_LIFT };
enum { WHO_PANCAKE, WHO_ZED, WHO_G, WHO_PICKLES, NWHO };         /* who plays: a bit each in out and bed */
/* the patterns, in the same order. Under the sofa G has the tune, and Pancake what would have been G's: music_does */
enum { PAT_TUNE, PAT_SPARK, PAT_BASS, PAT_CHORD, NPATS };
#define PAT_CELLS 80u                    /* 32 for the tune, 16 for each of the others */
/* the mischief, 0..100 each. TANGLE and LEASH are only what the knobs say: each pattern has its own, tan[] and len[] */
enum { CH_TANGLE, CH_LEAP, CH_TRIP, CH_LEASH, NCHAOS };
enum { TOY_STUTTER = 1, TOY_REVERSE = 2, TOY_FAST = 4, TOY_UP = 8 };    /* while a key is held */
enum { CHARGE_NO, CHARGE_ASKED, CHARGE_BUILD, CHARGE_RUN };      /* Mr. Pickles: on the next bar he wakes, a bar later he is through */
#define MUS_SECTIONS 7
typedef struct { uint8_t kind, note, vel, arg; } mevent_t;      /* arg: pan 0..127; a bass note's sixteenths; which chord note */

typedef uint8_t cell_t;                  /* a step: bit 7 it sounds, 5..6 the accent, 0..4 the value */
#define CELL(on, acc, val) ((cell_t)((on) << 7 | (acc) << 5 | (val)))
static inline uint32_t cell_on(cell_t c) { return c >> 7; }
static inline uint32_t cell_acc(cell_t c) { return c >> 5 & 3u; }
static inline uint32_t cell_val(cell_t c) { return c & 31u; }

/* what a premise is made of: worlds.h says which of these a vibe allows */
enum { ON_EVEN, ON_THREES, ON_RUN, ON_SPARSE, ON_OFF, ON_PICKUP, ON_CALL, ON_PULSE, ON_GALLOP, NONSETS };
enum { LINE_ARCH, LINE_FALL, LINE_RISE, LINE_ZIG, LINE_PEDAL, LINE_LEAP, LINE_RIFF, LINE_WAVE, NLINES };
enum { G_LOCK, G_GAPS, G_PULSE, G_HOLD, G_OFF, G_OWN, G_THREES, G_WALK, NG };    /* what G does with the tune. LOCK: he hears its accents, live */
enum { ZED_BELL, ZED_FOLLOW, ZED_FIGURE, ZED_GAPS, ZED_DOUBLE, ZED_DRIP, NZED }; /* FOLLOW: what Pancake played, as many steps ago as her pattern is long */
enum { DOG_HOLD, DOG_OFF, DOG_BACK, DOG_LONG, DOG_PUSH, DOG_HALF, NDOG };

/* All that is remembered of how it goes: in a save, a box, undo and a caught time round, whole. The heads and the bar count are those at the start of the bar
 * it is in. Not in it, for it passes by itself: yarn in the air, held keys, notes still ringing, Mr. Pickles on his way */
typedef struct {
    uint32_t seed, bars;                 /* bars: since the tune was new. Luck goes by it */
    cell_t cur[PAT_CELLS], home[PAT_CELLS];      /* as it goes, and how it should be, which Zed knows */
    uint8_t way[MUS_WAYS], away[MUS_WAYS];       /* the chords as they go, and at home: 0 home .. 5, by what each does, so it holds in every mood */
    uint8_t len[NPATS], tan[NPATS], pos[NPATS];  /* steps (Mr. Pickles: chords); 0..100; the head. pos of his is a bar's step, always 0 */
    uint8_t pace, cbar;                  /* bars a chord lasts: 1, 2 or 4; bars into the round of them */
    uint8_t gen[NPATS], chapter;         /* which idea each pattern is on, 0 its first; how many nights there have been */
    uint8_t section, left;               /* the part of the song, and the bars left of it */
    uint8_t zed, g, dog;                 /* ZED_*, G_*, DOG_* */
    uint8_t led, mine, made;             /* led: G has the tune; mine: the tune came from you; made: the world it was made in, which says how it is played */
    uint8_t caught, held, song, bed, out, cheer;
} phrase_t;

/* one time round, MUS_ROUND bars, as it was last heard. whole: nothing opened, caught or dropped in it */
typedef struct { phrase_t ph; uint32_t turn; uint8_t whole; } pass_t;
typedef struct { pass_t pass[2]; uint8_t at; volatile uint32_t done, since; } passes_t;  /* pass[at] is being played, the other is the last one;
                                                                 * done: how many have ended; since: how often another tune came */

typedef struct { uint8_t live, deg, vel, hop; uint32_t from, to; } bounce_t;    /* steps */
typedef struct { uint32_t step; uint8_t key, vel; } thrown_t;
typedef struct { uint32_t due; uint16_t len; int8_t n, up; uint8_t kind, who, vel, arg, live; } wait_t;  /* n: a degree, or semitones from the key */

/* What you added, so that it can be shown and taken out again. Not in a save: a box keeps the notes, not whose they were.
 * put[0 .. in): in the tune, oldest first, with what was there before; the next `out` of them: taken out, and can go back */
typedef struct { uint8_t step, was, home, is; } put_t;   /* cells */
typedef struct { put_t put[MUS_PUTS]; uint8_t in, out, latest; uint32_t first, last; } puts_t;  /* latest: 1, nothing loose was thrown since; first: which of them begin a handful, a bit each; last: the step of the latest */
typedef struct { uint8_t drop[MUS_STEPS], keep[MUS_STEPS], any; uint32_t reply, his; } aired_t;      /* yarn that was taken out of the air */

#if TRIAL_PERFORM
/* The room and the ending (perform.h, docs/little-performance/CONTRACT.md). Over the music, never in it: none of this is in a phrase_t, so none of it is in a save, a box,
 * undo or a caught time round, and a stop, a new tune or a Start from outside leaves nothing of it behind */
enum { ROOM_OFF, ROOM_ON, ROOM_BACK };   /* BACK: on its way, and everybody is there again on the bar line `back` */
enum { END_NO, END_ARMED, END_RINGS };   /* ARMED: it ends on the bar line `end_step`. RINGS: the last notes are held, nothing more is thought of, and then it is stopped */
#define EV_LOW_OFF (EV_LIFT + 1u)        /* G lets go of what he holds: he has been asked to wait */
typedef struct {
    uint8_t room, depth;                 /* ROOM_*; 1..4 */
    uint8_t rest, spare;                 /* who waits while it is on, a bit each (WHO_*): chosen as it begins. spare: called up by hand meanwhile, so not made to wait */
    uint8_t end, ended;                  /* END_*; it has just ended by itself, and whoever plays it has not been told yet (play.h) */
    uint32_t from, back_from, back;      /* steps: when the room began; when it was asked back; the bar line it is back on */
    uint32_t landed;                     /* .. and the one it came back on, + 1: the song's own drop waits two bars after it. 0: never */
    uint32_t end_step, until;            /* the bar line it ends on, a step; the tick its last notes have been let go by */
} perform_t;
#endif

#if TRIAL_GROOVE
/* Borrow my groove (groove.h, docs/borrow-my-groove/CONTRACT.md). Over the music, never in it, as the room is: none of this is in a phrase_t */
enum { GRV_OFF, GRV_LISTEN, GRV_ANSWER };        /* LISTEN: it is your turn, for as long as you like. ANSWER: one pet plays its own notes on the steps you tapped */
#define GRV_LEAST 3u                     /* taps: two are a gap, three are a rhythm */
#define GRV_REST 2u                      /* your last tap is this many steps before a bar line, or more (the last sixteenth is free), and that bar line is the band's */
#define GRV_BARS 8u                      /* how long the answer stays. Nobody has listened to this number */
#define GRV_MOST 10u                     /* onsets in a bar before a run of them is thinned to every other step */
enum { GRV_LOW = 1, GRV_TUNE };          /* who answers: whoever has the tune; or, in the audition only (TRIAL_GROOVE 2), whoever has the low pattern */
typedef struct {
    uint8_t state, way, len, n;          /* GRV_*; GRV_LOW or GRV_TUNE; the rhythm's steps, 16 or 32; how many of them sound */
    uint32_t taps, last;                 /* what you tapped in the last two bars, a bit a step (step % 32); the step of the latest */
    uint32_t on, strong;                 /* the rhythm that is answered, a bit a step from its bar line; which of those are leaned on */
    uint32_t from;                       /* the bar line the answer began on, a step */
    uint16_t heard, round;               /* taps taken since it was asked for; answers begun. For whoever shows it */
} groove_t;
#endif

typedef struct {
    passes_t *log;                       /* 0: nobody writes it down */
    uint32_t now, step;                  /* ticks since the start; the next step to think about */
    union { phrase_t ph; struct {        /* (the same, by shorter names) */
        uint32_t seed, bars;
        cell_t cur[PAT_CELLS], home[PAT_CELLS];
        uint8_t way[MUS_WAYS], away[MUS_WAYS];
        uint8_t len[NPATS], tan[NPATS], pos[NPATS];
        uint8_t pace, cbar;
        uint8_t gen[NPATS], chapter;
        uint8_t section, left;
        uint8_t zed, g, dog;
        uint8_t led, mine, made;
        uint8_t caught, held, song, bed, out, cheer;
    }; };
    uint8_t at[NPATS];                   /* the heads: the step each plays next */
    uint8_t shown;                       /* the tune's step that sounds now, for the screen */
    uint8_t fresh, again;                /* the bar we are in has been begun already: nothing moves on; it is one that was heard before: nothing changes in it */
    wait_t wait[MUS_WAITS];
    uint8_t drop[MUS_STEPS], keep[MUS_STEPS];    /* dropped yarn's key, and how many times round it has left */
    uint32_t hit_t[MUS_STEPS];           /* when each of the tune's steps last sounded */
    bounce_t bounce[MUS_BOUNCES];
    thrown_t heard[MUS_HEARD], before[MUS_HEARD];        /* what you threw since you last paused; and the phrase before that */
    uint8_t nheard, nbefore;
    puts_t puts;
    aired_t aired;
    uint32_t his, rang;                  /* whose yarn hangs there, a bit each: 1 Pancake's answer, for as long as it hangs. rang: which step's sounded last .. */
    uint32_t rang_t;                     /* .. and when */
    uint32_t just;                       /* thrown, and not been round yet, a bit each: for the screen. How long one hangs is keep's business */
    uint32_t reply, reply_step, learn_t; /* the steps where his last answer hangs, a bit each; when it starts; when a tune of yours became his */
    uint32_t treat_t, fix_t, bat_t, chord_t, lit_t, slam_t, zed_t, g_t, g_for;   /* when: yarn; Zed put a step back; a step changed; a chord; the last note; .. */
    int8_t g_semi;
    uint8_t fix, bat, lit;               /* which step; which key */
    uint8_t chaos[NCHAOS], toy, stir, surge, charge;     /* stir: ZOOMIES as it is now, with the song and Mr. Pickles on top */
    uint32_t toy_step, charge_step;
    uint8_t toy_from, inround, strike, pad;      /* the tune's step when a key went down; bars of this time round; the chord is wanted now; it sounds */
    uint8_t zoom, mood, root, swing, playing, feel, chord, next, cheer_next;
    uint8_t flat;                        /* for comparing only (tools/listen): no part has a place or an accent of its own. Never set by the instrument */
    int8_t octave;
    mevent_t ev[MUS_EVENTS];             /* what happened since the caller last emptied it */
    uint16_t ev_len[MUS_EVENTS];         /* how many ticks a note is meant to last */
    uint8_t nev;
#if TRIAL_PERFORM
    perform_t perf;
#endif
#if TRIAL_GROOVE
    groove_t groove;
#endif
} music_t;

typedef struct { int32_t deg; uint32_t acc, on; } step_t;        /* for the screen */

void music_init(music_t *m, uint32_t seed);
void music_seed(music_t *m, uint32_t seed);      /* another premise, in the world it has now (feel). Who is in bed, and the song, stay */
void music_take(const music_t *m, phrase_t *to);
void music_put(music_t *m, const phrase_t *from);        /* time goes on: it carries on from the start of its bar, in step with ours */
int music_good(const phrase_t *h);               /* everything in it is something this can play */
void music_catch(music_t *m, uint32_t on);       /* the patterns hold still, and are home from now on; or go free */
void music_song(music_t *m, uint32_t on);
void music_tangle(music_t *m, uint32_t pat, uint32_t v);         /* pat NPATS: everybody's */
void music_leash(music_t *m, uint32_t pat, uint32_t n);
uint32_t music_most(uint32_t pat);               /* the longest it can be */
void music_drop(music_t *m, uint32_t key, uint32_t vel);         /* a white key: sounds now, bounces, hangs in the air a while. Into what is caught it goes for good */
uint32_t music_aloft(const music_t *m, uint32_t his);    /* yarn that still goes round, and will fade: yours, or his answer */
static inline int music_you(const music_t *m, uint32_t s)         /* step s: yours, thrown just now, and not been round yet */
{
    return m->keep[s] && (m->just >> s & 1u) && !(m->his >> s & 1u) && m->now - m->treat_t < 144u;
}
void music_clear_air(music_t *m);                /* all of that, gone, as if never thrown: he forgets he heard it, too */
void music_air_back(music_t *m);                 /* .. and back, where nothing else hangs by now */
uint32_t music_rings(const music_t *m, uint32_t n);      /* the last n of puts, as they can be seen and heard: two into one step are one */
uint32_t music_handful(const music_t *m);        /* how many notes the last handful was that went into a caught tune */
void music_take_out(music_t *m);                 /* that handful out again: what was there before is back */
void music_put_back(music_t *m);                 /* all that was taken out, in again */
void music_visit(music_t *m, uint32_t key, uint32_t vel);        /* a note from outside: the same, but what is caught is safe from it */
uint32_t music_key(const music_t *m, uint32_t note);     /* the white key nearest to a MIDI note, in the mood */
void music_tick(music_t *m);
void music_top(music_t *m);                      /* everybody on their first step, now */
void music_chord(music_t *m);                    /* Mr. Pickles is back in the middle of a bar: his chord, at once */
void music_toy(music_t *m, uint32_t toys);       /* the ones held now */
void music_charge(music_t *m);
void music_call(music_t *m, uint32_t who);       /* to bed, or up again */
int music_awake(const music_t *m, uint32_t who);
uint32_t music_does(const phrase_t *h, uint32_t who);    /* which pattern is theirs. The other way round it is the same */
uint32_t music_cheer(const music_t *m, uint32_t who);    /* 0 (as they always play) .. 3 */
step_t music_look(const music_t *m, uint32_t pat, uint32_t s);   /* a step as it goes now: the note over this chord, and whether ZOOMIES lets it sound */
step_t music_beside(const music_t *m, uint32_t pat, uint32_t s);         /* what that one does while the tune is on step s, this time round */
uint32_t music_strays(const phrase_t *h);        /* how many steps are not as they are at home */
uint32_t music_note(const music_t *m, int32_t degree);   /* a MIDI note, always in the mood */
extern const uint8_t MUS_MOOD[NMOODS][5];        /* semitones */
int music_in_mood(const music_t *m, uint32_t note);
int music_in_scale(uint32_t mood, int32_t semi);         /* the seven notes the bass and the chords have: the mood's five among them */
uint32_t music_bass(const music_t *m);           /* the chord's root, a MIDI note */
int32_t music_worlds_wrong(void);        /* the first row of worlds.h that makes no sense, or -1 */
#if TRIAL_PERFORM
void music_room(music_t *m, uint32_t depth);     /* 1..4: make room, now, that deep. 0: come back, on the next bar line that is a beat away or more. Asked again before that: it stays */
void music_end(music_t *m, uint32_t on);         /* 1: end on the next bar line that is a beat away or more. 0, before it has: never mind */
void music_halt(music_t *m);                     /* it is being stopped by hand: nothing of the room or the ending is left, and nothing that was still to sound */
int music_plays(const music_t *m, uint32_t who); /* awake, and not waiting for the room */
int32_t music_perform_wrong(void);               /* the first row of perform.h's table that makes no sense, or -1 */
#endif
#if TRIAL_GROOVE
void music_groove(music_t *m, uint32_t way);     /* GRV_LOW or GRV_TUNE: listen for a rhythm, and that one answers it. 0: leave, and nothing of it is left */
#endif

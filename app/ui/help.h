/* SPDX-License-Identifier: GPL-3.0-only */
/* Ask a cat: hold GLO and touch anything, and whoever knows says what it is, while nothing changes (asking() in app.c).
 * The words are all here, for the screen and the screen reader alike. A card is at most four lines, each as wide as the
 * bubble (the simulator checks), and a note: how that thing is right now, looked up once, when you ask.
 * First what the control does to the music, then how to work it. The pet's own remark comes last, if there is room. */
#pragma once
#include "room.h"

typedef struct { uint8_t who; const char *name, *line[4]; } ask_t;
typedef struct help_s { const ask_t *a; const char *name, *note; } help_t;     /* a card, as it is shown */

/* hello; knobs 1 to 4 on every page (P_*, then the band's four); the other knobs; the white keys, by where you were; the
 * buttons (B_*); the black keys, left to right */
enum { ASK_HELLO, ASK_KNOB, ASK_SELECT = ASK_KNOB + NPAGES * 4, ASK_ALGO, ASK_PRESETS, ASK_YARN, ASK_TAP, ASK_EMPTY, ASK_FULL,
       ASK_BTN, ASK_BLACK = ASK_BTN + NB, ASK_RULE = ASK_BLACK + 11, ASK_PAW = ASK_RULE + 3, ASK_ODD = ASK_PAW + 4, ASK_TIMED, ASK_ROOM = ASK_TIMED + 2 + 2 * !!TRIAL_PUNCH, ASK_GROOVE = ASK_ROOM + 2 * !!TRIAL_PERFORM, NASK = ASK_GROOVE + !!TRIAL_GROOVE };
static const ask_t ASK[NASK] = {
    [ASK_HELLO] = {PANCAKE, "ASK A CAT", {"Hi! Press or turn anything", "and we'll explain it.", "Nothing will change, and", "the music carries on."}},
#define KNOB(p) [ASK_KNOB + (p)]
    KNOB(P_BRIGHT) = {PANCAKE, 0, {"The filter. Left: dark and", "soft. Right: sparkle! Turn", "it slowly while we loop.", "Sunbeam acquired."}},
    KNOB(P_FUZZY) = {ZED, 0, {"Left: smooth. Right: rough", "(folding, drive and noise).", "The middle adds nothing.", "I live in the middle."}},
    KNOB(P_BOUNCY) = {PICKLES, 0, {"Right: short, snappy notes!", "Left: long, smooth ones.", "Middle: as they were.", "Boing! Boing! Nap."}},
    KNOB(P_DREAMY) = {G, 0, {"Right: far away. Echoes, a", "big room, slow starts.", "Left: dry, and close.", "Close is good. Stay."}},
    KNOB(P_SHAPE) = {ZED, 0, {"What each note is made of", "(oscillator). Left: round", "and plain. Right: buzzy.", "Round is tidier."}},
    KNOB(P_WIDE) = {PANCAKE, 0, {"Copies of each note, a bit", "out of tune (detune). Left:", "just me. Right: a crowd!", "All of them love you."}},
    KNOB(P_METAL) = {ZED, 0, {"Right: glassy, like a bell", "(FM), or like a string of", "wire. Left: none of that.", "Tap it once. Noted."}},
    KNOB(P_CHONK) = {G, 0, {"Weight: the same note, an", "octave down, underneath.", "Right: more of it.", "It's not fat. It's bass."}},
    KNOB(P_GROWL) = {G, 0, {"Folds the wave over itself.", "Left: purr. Right: snarl.", "Slow turns sound best.", "I'm not mad. That's me."}},
    KNOB(P_GRIT) = {ZED, 0, {"Overdrive on the tune.", "Left: clean. Right: dirty,", "like an amp turned up.", "Wipe your paws after."}},
    KNOB(P_AIR) = {PANCAKE, 0, {"Breath and hiss (noise)", "mixed into each note.", "Left: none. Right: windy!", "I chase the wind."}},
    KNOB(P_SQUELCH) = {PICKLES, 0, {"Makes the filter whistle", "(resonance). Right: wet!", "Then turn BRIGHT, back in", "the room. WOW wow wow!"}},
    KNOB(P_SOFT) = {G, 0, {"How a note starts (attack).", "Left: at once. Right: it", "creeps in, for up to half", "a second. Like me at 5 AM."}},
    KNOB(P_LENGTH) = {ZED, 0, {"How fast the loud part of", "a note fades (decay).", "Left: a tick. Right: a", "second or so. Be precise."}},
    KNOB(P_TAIL) = {G, 0, {"The quiet end of each note.", "Left: it stops. Right: it", "hangs on for seconds.", "I was comfortable."}},
    KNOB(P_SNAP) = {PICKLES, 0, {"A bright bite at the start", "of each note, on the filter", "(envelope). Right: more!", "I only bite toys."}},
    KNOB(P_SPEED) = {PANCAKE, 0, {"How fast the sound wiggles", "by itself (LFO). Left: a", "slow sway. Right: a shiver.", "Needs some AMOUNT too."}},
    KNOB(P_AMOUNT) = {ZED, 0, {"How far it wiggles. Left:", "not at all. Right: lots.", "WHERE picks what moves.", "Still is also an option."}},
    KNOB(P_WHERE) = {ZED, 0, {"What wiggles. Four stops,", "left to right: brightness,", "pitch, growl, wave shape.", "Turn AMOUNT up to hear it."}},
    KNOB(P_SWIRL) = {PANCAKE, 0, {"A watery double (chorus).", "Left: steady. Right: we're", "swimming! Good on slow,", "long notes."}},
    KNOB(P_ECHO) = {PANCAKE, 0, {"Echoes (delay). Left: none.", "Right: louder, and more of", "them. GAP sets the timing.", "Hello! Hello! Hello!"}},
    KNOB(P_GAP) = {ZED, 0, {"Time between echoes. Six", "stops, all in beats: 1/4,", "1/3, 1/2, 3/4, 1, 1 1/2.", "Always in time. Good."}},
    KNOB(P_ROOMY) = {G, 0, {"The room around us (reverb).", "Left: a cupboard.", "Right: a cathedral.", "I fit in both."}},
    KNOB(P_PUMP) = {PICKLES, 0, {"Everything ducks on each", "beat, then swells back.", "Right: deeper. It makes", "it dance! I'm dancing!"}},
    KNOB(P_PANCAKE) = {PANCAKE, 0, {"How loud I am: the tune,", "and your yarn. All the way", "left: silent. To rest me,", "use black key 2 instead."}},
    KNOB(P_ZED) = {ZED, 0, {"How loud I am: the high", "sparkles. All the way left:", "silent. I still tidy the", "tune. Someone has to."}},
    KNOB(P_G) = {G, 0, {"How loud I am: the bass.", "All the way left: silent.", "Got a bass player? Turn", "me down. I'll cope."}},
    KNOB(P_PICKLES) = {PICKLES, 0, {"How loud I am: the warm", "chords! All the way left:", "silent. My big drop stays", "loud. You're welcome!"}},
    KNOB(P_TANGLE) = {ZED, 0, {"How much our patterns", "change. Far left: never.", "Hold a black key of ours,", "and it's for that one only."}},
    KNOB(P_LEAP) = {PANCAKE, 0, {"The chance that a note", "jumps an octave, up or", "down. Right: more jumps!", "I nearly caught one."}},
    KNOB(P_TRIP) = {PICKLES, 0, {"The chance that a note", "stutters, or goes missing.", "Right: more. Oops! Oops!", "I meant that."}},
    KNOB(P_LEASH) = {ZED, 0, {"Steps before the tune is", "back at its start: 1 to 32.", "Hold a black key of ours:", "that one's. Then they drift."}},
    KNOB(NPARAM) = {G, 0, {"Speed, in beats a minute.", "Or tap a white key in time", "on this page. PRESETS then", "leaves your speed alone."}},
    KNOB(NPARAM + 1) = {ZED, 0, {"The home note. Playing with", "others? Ask them their key,", "and match it. Everything", "moves together."}},
    KNOB(NPARAM + 2) = {PANCAKE, 0, {"Which notes we use (the", "scale): moody, midnight,", "spooky, sunny or cozy.", "Hearts are on SEL, not here."}},
    KNOB(NPARAM + 3) = {PICKLES, 0, {"Left: straight, like a", "march. Right: every other", "note comes late (swing).", "I run like that!"}},
#undef KNOB
    [ASK_SELECT] = {G, "SELECT: PAGES", {"Turns the page. The screen", "names the new jobs of", "KNOBS 1 to 4. No sound", "changes. Now pet me."}},
    [ASK_ALGO] = {ZED, "ALGORITHM: ZOOMIES", {"How busy we are. Right:", "more notes, and more leaps", "and trips. Left: only what", "holds it up. Lovely."}},
    [ASK_PRESETS] = {PANCAKE, "PRESETS: PLACES", {"Eight places, each with its", "own sound, speed and mood.", "Your own songs are in the", "boxes: press SAVE."}},
    [ASK_YARN] = {PANCAKE, "WHITE KEYS: YARN", {"A ring is one of yours: it", "fades in a while. Throw a", "few, stop: I throw them back.", "Twice the same: our tune!"}},
    [ASK_TAP] = {ZED, "WHITE KEYS: TAP TEMPO", {"Tap any of them in time:", "that's our speed. Hold one", "a second: speed, key, mood", "and swing go back to normal."}},
    [ASK_EMPTY] = {G, "AN EMPTY BOX", {"Press this key here, and", "the song goes in: tune,", "sound and speed.", "If it fits, it sits."}},
    [ASK_ODD] = {G, "A BOX WE CAN'T READ", {"Something is in it that this", "Zoomies can't open. Tap:", "nothing happens. Hold: your", "song goes in, OVER it."}},
    [ASK_FULL] = {G, "A FULL BOX", {"Tap: this song comes out.", "Hold a second: yours goes", "in, OVER this one. HOME,", "held next, undoes either."}},
#define BTN(b) [ASK_BTN + (b)]
    BTN(B_FX) = {PANCAKE, "FX: SPACE, PAWS ON", {"Echoes, the room, and PUMP.", "Again: PAWS ON. Once more:", "that, in time. Hold: whose", "notes from outside we play."}},
    BTN(B_SEL) = {G, "SEL: CREW, HOUSEHOLD", {"Once: how loud each of us", "is. Again: how we feel. A", "third time: house rules.", "Hold: moods in, or out."}},
    BTN(B_ENV) = {G, "ENV: TOUCH", {"Knobs for how each note", "starts and ends (envelope):", "soft or sharp, short or", "long. Be gentle."}},
    BTN(B_LFO) = {PANCAKE, "LFO: WIGGLE", {"Knobs that make the sound", "move by itself: how fast,", "how far, and what moves.", "Wiggle wiggle pounce!"}},
    BTN(B_EDIT) = {ZED, "EDIT: TONE, CLAWS", {"Once: TONE, what the sound", "is made of. Again: CLAWS,", "how rough it is. I sharpen", "mine daily."}},
    BTN(B_GLO) = {G, "GLO: BAND, ASK", {"Tap: speed, key and mood,", "to fit in with a band.", "Hold it, touch something:", "we explain. Hi."}},
    BTN(B_HOME) = {ZED, "HOME: ROOM, UNDO", {"Tap: our room. There, tap:", "MISCHIEF. Hold: your notes", "out, or undo: it says which.", "Let go early: nothing."}},
    BTN(B_SAVE) = {G, "SAVE: BOXES", {"Shows 16 boxes, one for", "each white key. Nothing is", "packed until you press one.", "An empty one is safest."}},
    BTN(B_ARP) = {ZED, "ARP: SURPRISE", {"Tap: a new tune. Hold: a", "new sound, same tune.", "Miss the old one? I do.", "Hold HOME: it's back."}},
    BTN(B_SEQ) = {ZED, "SEQ: CATCH", {"Holds our patterns still,", "just so. Again: free. Too", "late? Hold: 4 bars back,", "then further. I remember."}},
    BTN(B_PLAY) = {G, "PLAY: UP, OR NAP", {"Starts and stops us. Hold:", "whether we play as soon as", "you switch on. Napping is", "also a career."}},
    BTN(B_REC) = {PICKLES, "REC: THE BIG DROP", {"That's me! It builds for a", "bar, a tiny quiet, then", "LAPS! And everybody is on", "step one again, together."}},
    BTN(B_OCTDN) = {G, "OCT -: LOWER", {"The tune and sparkles, an", "octave down. Two at most.", "My bass stays where it is.", "So do I."}},
    BTN(B_OCTUP) = {ZED, "OCT +: HIGHER", {"The tune and sparkles, an", "octave up. Two at most.", "The best view is from the", "top shelf."}},
#undef BTN
#define BLACK(n) [ASK_BLACK + (n) - 1]
    BLACK(1) = {G, "BLACK 1: G, BASS", {"Sends me to bed, or gets", "me up. No me, no bass.", "I'm not mad.", "This is my face."}},
    BLACK(2) = {PANCAKE, "BLACK 2: PANCAKE", {"Tucks me in, or gets me up.", "I'm the tune! While I nap,", "your yarn still plays.", "I love both."}},
    BLACK(3) = {ZED, "BLACK 3: ZED", {"Sends me to bed, or gets me", "up. No sparkles then, and", "nobody to tidy the tune.", "See how that goes."}},
    BLACK(4) = {PICKLES, "BLACK 4: MR. PICKLES", {"I play the chords in my", "sleep! Press: I'm up, and", "the chords stop. Again:", "one lap, then back to bed."}},
    BLACK(5) = {ZED, "BLACK 5: SONG, LOOP", {"Song: quiet parts and big", "ones come and go. Loop:", "everyone plays, always.", "Works on a caught tune too."}},
    BLACK(6) = {PANCAKE, "BLACK 6: STUTTER", {"Hold: the tune gets stuck", "on two steps. Let go: back", "in place, in time.", "Again again again!"}},
    BLACK(7) = {ZED, "BLACK 7: BACKWARDS", {"Hold: the tune runs in", "reverse. Let go: forwards,", "in time. I walk backwards", "too. With dignity."}},
    BLACK(8) = {PANCAKE, "BLACK 8: ZOOMIES!", {"Hold: the tune runs twice", "as fast. Let go: normal.", "Just speed: the ALGORITHM", "knob is for chaos."}},
    BLACK(9) = {PANCAKE, "BLACK 9: UP", {"Hold: the tune climbs an", "octave. Let go: back down.", "I can see the top", "of the fridge!"}},
    BLACK(10) = {G, "BLACK 10: DIVE", {"Hold: everything goes", "under water, dark and", "echoey. Let go: up for air.", "It's not a bath. I checked."}},
    BLACK(11) = {PANCAKE, "BLACK 11: PAWS ON", {"Hold it: the white keys bend", "the sound and throw nothing.", "Let go: yarn again. To stay:", "FX twice, and HOME to leave."}},
#undef BLACK
    [ASK_PAW] = {PANCAKE, "WHITE 1 TO 4: WOBBLE", {"Hold: the sound sways, in", "and out of the dark. Further", "right: further. Let go: back", "to the knobs. Wheee!"}},
    [ASK_PAW + 1] = {ZED, "WHITE 5 TO 8: SHINE", {"Hold: it opens up, bright.", "Further right: brighter.", "Let go: back to where the", "knobs are. As it should be."}},
    [ASK_PAW + 2] = {G, "WHITE 9 TO 12: BLOOM", {"Hold: echoes, and a bigger", "room. Further right: more.", "Let go: it drifts home,", "slowly. No hurry."}},
    [ASK_PAW + 3] = {PICKLES, "WHITE 13 TO 16: PUMP", {"Hold: everything ducks on", "each beat, and springs back!", "Further right: deeper. Let", "go: steady again. Phew."}},
#if TRIAL_PERFORM                         /* (an experiment's: docs/little-performance/README.md) */
    [ASK_ROOM] = {ZED, "WHITE 1 TO 4: ROOM", {"Tap: some of us wait, so", "the tune has room. Further", "right: more of us. Same key", "again: back, on the bar line."}},
    [ASK_ROOM + 1] = {PICKLES, "13 TO 16: FINISH", {"Tap: we play to the bar", "line, land on home, and", "stop. Tap again: never", "mind. PLAY stops at once."}},
#endif
#if TRIAL_GROOVE                          /* (PAWS ON's fourth face: docs/borrow-my-groove/CONTRACT.md) */
    [ASK_GROOVE] = {PANCAKE, "ANY WHITE KEY: A TAP", {"Tap a rhythm, 3 or more,", "and rest at the bar's end.", "The tune plays it back, for", "8 bars. HOME or FX: leave."}},
#endif
    [ASK_TIMED] = {PANCAKE, "WHITE 1 TO 4: PULSE", {"Hold: it opens on the beat", "and shuts between. Further", "right: further. Let go: back", "to the knobs. Boing!"}},
    [ASK_TIMED + 1] = {ZED, "WHITE 5 TO 8: SWELL", {"Hold: it opens until the next", "bar, and stays open. Further", "right: brighter. Let go: back", "to the knobs. On time."}},
#if TRIAL_PUNCH
    [ASK_TIMED + 2] = {G, "WHITE 9 TO 12: CHOP", {"Hold: the tune is cut to", "bits, in time. Further right:", "smaller bits. I keep my low", "notes. Let go: whole again."}},
    [ASK_TIMED + 3] = {PICKLES, "WHITE 13 TO 16: SNAG", {"Hold: the last beat is caught", "and goes round and round.", "Further right: a shorter bit.", "Let go: it gets away!"}},
#endif
    [ASK_RULE] = {PANCAKE, "KNOB 1: NOTES IN", {"Who else may throw yarn: a", "keyboard in the MIDI JACK,", "BOTH that and USB, or NONE.", "Holding FX does the same."}},
    [ASK_RULE + 1] = {G, "KNOB 2: MOODS", {"Whether how we feel nudges", "the music a little, or is", "just for show. Holding SEL", "does the same. I feel fine."}},
    [ASK_RULE + 2] = {PICKLES, "KNOB 3: POWER ON", {"Whether we play as soon as", "you switch on, or wait for", "PLAY. Holding PLAY does the", "same. I'm always ready!"}},
};

/* Where the tune is G's a few of these are otherwise: the last that fits is the one shown */
enum { OF_ALL, OF_G };
static const struct { uint8_t about, whose; ask_t card; } ASK_ELSE[] = {
    {ASK_YARN, OF_G, {PANCAKE, "WHITE KEYS: YARN", {"A ring is one of yours: it", "fades in a while. Throw a", "few, stop: I throw them back.", "Twice the same: G's tune."}}},
    {ASK_KNOB + P_PANCAKE, OF_G, {PANCAKE, 0, {"How loud I am: your yarn,", "and what I say back to G.", "The tune's his, down here.", "I'm being very good."}}},
    {ASK_KNOB + P_G, OF_G, {G, 0, {"How loud I am. Here the", "tune is mine, so all the", "way left there isn't much", "of one. Think about it."}}},
    {ASK_BLACK, OF_G, {G, "BLACK 1: G, THE TUNE", {"Sends me to bed, or gets", "me up. The tune is mine", "here. Without me there", "isn't one. Just saying."}}},
    {ASK_BLACK + 1, OF_G, {PANCAKE, "BLACK 2: PANCAKE", {"Tucks me in, or gets me up.", "G has the tune here, and I", "answer him! While I nap,", "your yarn still plays."}}},
};
#define NELSE (sizeof ASK_ELSE / sizeof ASK_ELSE[0])
static const ask_t *ask_card(uint32_t about, uint32_t whose)    /* whose: OF_ALL, or OF_G */
{
    const ask_t *a = &ASK[about];
    uint32_t i;
    for (i = 0; i < NELSE; i++)
        if (ASK_ELSE[i].about == about && ASK_ELSE[i].whose <= whose)
            a = &ASK_ELSE[i].card;
    return a;
}

/* how it is right now */
enum { NOTE_NONE, NOTE_IN_BED, NOTE_RESTING, NOTE_DOG_UP, NOTE_DOG_ASLEEP, NOTE_AWAKE, NOTE_CLOCK, NOTE_CLOCK_TAP, NOTE_CAUGHT, NOTE_WANDERS,
       NOTE_CAUGHT_STAYS, NOTE_CAUGHT_STILL, NOTE_CAUGHT_ALONG, NOTE_CAUGHT_GOES, NOTE_TOO_CALM, NOTE_STILL, NOTE_NO_ECHO, NOTE_NO_UNDO, NOTE_UNSAVED,
       NOTE_NEWER, NOTE_NAPPING, NOTE_STARTS_ASLEEP, NOTE_STARTS_UP, NOTE_SONG, NOTE_LOOP, NOTE_MOODS_IN, NOTE_MOODS_OUT, NOTE_W0, NOTE_W1, NOTE_W2, NOTE_W3,
       NOTE_G0, NOTE_G1, NOTE_G2, NOTE_G3, NOTE_G4, NOTE_G5, NOTE_LOCKED, NOTE_MINE, NOTE_NOBODY, NOTE_HIS, NOTE_NOTES_JACK, NOTE_NOTES_ALL, NOTE_NOTES_NONE, NOTE_FREE_STILL, NNOTES };
static const char *const NOTE[NNOTES] = {
    [NOTE_IN_BED] = "Now: in bed, so silent.", [NOTE_RESTING] = "Now: resting, in this part.", [NOTE_DOG_UP] = "Now: awake, so no chords.",
    [NOTE_DOG_ASLEEP] = "Now: asleep, playing chords.", [NOTE_AWAKE] = "Now: up, and playing.",
    [NOTE_CLOCK] = "Now: a clock sets the speed.", [NOTE_CLOCK_TAP] = "Now: a clock leads, not taps.",
    [NOTE_CAUGHT] = "Now: caught. SEQ lets go.", [NOTE_WANDERS] = "Now: free to wander.",
    [NOTE_CAUGHT_STAYS] = "Now: caught, so it stays.", [NOTE_CAUGHT_STILL] = "Now: caught, so they can't.",
    [NOTE_CAUGHT_ALONG] = "Your caught tune comes too.", [NOTE_CAUGHT_GOES] = "A tap lets your catch go.", [NOTE_TOO_CALM] = "Now: ZOOMIES is too calm.",
    [NOTE_STILL] = "Now: AMOUNT is at nothing.", [NOTE_NO_ECHO] = "Now: ECHO is all the way down.",
    [NOTE_NO_UNDO] = "Now: nothing to undo yet.", [NOTE_UNSAVED] = "Not saved yet! Leave it on.",
    [NOTE_NEWER] = "Locked: update Zoomies first.", [NOTE_NAPPING] = "Now: napping. PLAY wakes us.",
    [NOTE_STARTS_ASLEEP] = "Now: starts asleep.", [NOTE_STARTS_UP] = "Now: starts playing.", [NOTE_SONG] = "Now: a song.", [NOTE_LOOP] = "Now: a loop.",
    [NOTE_MOODS_IN] = "Now: moods in the music.", [NOTE_MOODS_OUT] = "Now: moods just for show.",
    [NOTE_W0] = "Now: brightness.", [NOTE_W1] = "Now: pitch.", [NOTE_W2] = "Now: growl.", [NOTE_W3] = "Now: wave shape.",
    [NOTE_G0] = "Now: 1/4 of a beat.", [NOTE_G1] = "Now: 1/3 of a beat.", [NOTE_G2] = "Now: 1/2 a beat.", [NOTE_G3] = "Now: 3/4 of a beat.",
    [NOTE_G4] = "Now: every beat.", [NOTE_G5] = "Now: 1 1/2 beats.",
    [NOTE_LOCKED] = "Now: the tune can't change.", [NOTE_MINE] = "Now: the tune is yours.", [NOTE_NOBODY] = "Now: resting, so no answer.", [NOTE_HIS] = "Here: Pancake, not G's tune.",
    [NOTE_NOTES_JACK] = "Notes in: only the jack.", [NOTE_NOTES_ALL] = "Notes in: jack and USB.", [NOTE_NOTES_NONE] = "Notes in: none.", [NOTE_FREE_STILL] = "Now: free, but TANGLE is 0.",
};

static const char *const SPEAKER[NPETS] = {[G] = "G", [PANCAKE] = "PANCAKE", [ZED] = "ZED", [PICKLES] = "PICKLES"};

#define HELP_END 137                     /* the bubble; its tail, and whoever is talking, are under it */
#define HELP_LINE 23
#define HELP_WIDE 206
static void help_draw(const help_t *h, const view_t *w)
{
    const vibe_t *v = w->v;
    uint16_t paper = mix(v->ground, v->soft, 3), edge = mix(v->ground, v->soft, 9), words = mix(v->soft, C_WHITE, 12);
    uint32_t i, n = 0;
    int32_t top, tall;
    while (n < 4u && h->a->line[n])
        n++;
    tall = 14 + (int32_t)(n + (h->note != 0)) * HELP_LINE;
    top = HELP_END - tall;                               /* the bubble sits just over whoever is talking */
    cv_rect(8, top + 3, 224, tall - 6, edge);
    cv_rect(11, top, 218, tall, edge);
    cv_rect(10, top + 4, 220, tall - 8, paper);
    cv_rect(12, top + 2, 216, tall - 4, paper);
    for (i = 0; i < 8u; i++) {                           /* its tail */
        cv_rect(112 + (int32_t)i, HELP_END - 2 + (int32_t)i, 18 - 2 * (int32_t)i, 1, edge);
        if (i < 6u)
            cv_rect(114 + (int32_t)i, HELP_END - 2 + (int32_t)i, 14 - 2 * (int32_t)i, 1, paper);
    }
    for (i = 0; i < n; i++)
        centred(120, AT(top + 13 + (int32_t)i * HELP_LINE, UI_BODY), &UI_BODY, h->a->line[i], words);
    if (h->note)
        centred(120, AT(top + 13 + (int32_t)n * HELP_LINE, UI_BODY), &UI_BODY, h->note, v->yarn);
    sit(h->a->who, 100, FLOOR_Y, 0, v->soft);
    cv_text(INSET, AT(HELP_CHIPS_Y + 2, UI_LABEL), &UI_LABEL, SPEAKER[h->a->who], ink_of(v));
}

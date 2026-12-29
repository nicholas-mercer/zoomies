/* SPDX-License-Identifier: GPL-3.0-only */
/* Ask a cat: GLO twice, then touch anything and whoever knows says what it is. The words are all here.
 * Five lines at most, each about 28 letters (the simulator checks that they fit). Say what it does for the player, in
 * words a child knows, and never what it is called inside. */
#pragma once
#include "room.h"

typedef struct help_s { uint8_t who; const char *name, *line[5]; } help_t;
/* in the order of the controls: hello, the knobs, the white keys, then the buttons (B_*) and the black keys */
enum { ASK_HELLO, ASK_KNOBS, ASK_SELECT, ASK_ALGO, ASK_PRESETS, ASK_WHITE, ASK_BTN, ASK_BLACK = ASK_BTN + NB, NASK = ASK_BLACK + 11 };
static const help_t ASK[NASK] = {
    {PANCAKE, "ASK A CAT", {"Hi hi hi! Touch anything:", "a knob, a button, a key.", "We'll tell you what it does.", "Press again to do it."}},
    {PANCAKE, "KNOBS 1 TO 4", {"These shape the sound.", "Their names are at the top", "of the screen, in the", "same order."}},
    {G, "SELECT", {"Turns the page.", "Every page is four new", "things for knobs 1 to 4.", "There. Now pet me."}},
    {ZED, "ALGORITHM: ZOOMIES", {"How wild the boys get.", "Left: calm. Good.", "Right: chaos, notes all", "over the place. I can't", "watch. You'll love it."}},
    {PANCAKE, "PRESETS: PLACES", {"Let's go somewhere else!", "Eight places, each with", "its own sound, speed", "and mood. I love them all."}},
    {PANCAKE, "WHITE KEYS", {"YARN! Throw me some!", "It bounces into the tune,", "and I keep bringing it", "back. There are no", "wrong notes."}},
    {PANCAKE, "FX: SPACE", {"Where we're playing.", "Echoes, a huge room, and", "PUMP, which makes it all", "breathe with the beat."}},
    {G, "SEL: THE CREW", {"How loud each of us is.", "Got a bass player?", "Turn me down. I'll nap.", "And turn that dog down."}},
    {G, "ENV: TOUCH", {"How each note begins", "and ends: soft or sharp,", "short or long."}},
    {PANCAKE, "LFO: WIGGLE", {"Makes the sound move by", "itself: slow and seasick,", "or a fast shiver."}},
    {PANCAKE, "EDIT: TONE, CLAWS", {"TONE: what the sound is", "made of. CLAWS: how rough", "it gets. EDIT flips", "between the two."}},
    {G, "GLO: BAND, HELP", {"Once: speed and key, to", "fit in with your band.", "Twice: ask a cat. Hi.", "Hold: put the speed and", "key back how they were."}},
    {PANCAKE, "HOME", {"Back to our room. From", "there: MISCHIEF, more chaos.", "Hold: undo.", "Keep holding: start", "all over, nice and clean."}},
    {G, "SAVE: BOXES", {"Puts this song in a box.", "If it fits, it sits.", "Press it, then pick a", "white key."}},
    {ZED, "ARP: SURPRISE", {"Tap: a brand new tune.", "Hold: a brand new sound.", "Why? The old one was", "fine. Hold HOME and", "we'll say no more."}},
    {ZED, "SEQ: CATCH", {"Finally. This loop stays", "exactly as it is, and", "nobody touches it.", "Later, SEQ lets it go.", "If you must."}},
    {G, "PLAY", {"Nap time, or wake up.", "I get the pillow.", "Hold: should we be awake", "when you switch on?"}},
    {PICKLES, "REC: MR. PICKLES", {"That's me! I wake up,", "it builds, it all goes", "quiet, and then...", "LAPS! LAPS! LAPS!"}},
    {G, "OCT -", {"Lower notes.", "Big, dark, rumbly.", "Like me."}},
    {ZED, "OCT +", {"Higher notes.", "Small, bright, twinkly."}},
    {G, "BLACK 1: MR. G", {"I play the bass. I'm not", "mad, this is my face.", "This key sends me to", "your pillow, or gets", "me up."}},
    {PANCAKE, "BLACK 2: PANCAKE", {"That's me, on the tune!", "This key tucks me in for", "a nap, or gets me up.", "I love both."}},
    {ZED, "BLACK 3: ZEPHYR", {"I play the sparkles, and", "put back what the boys", "knock over. This key", "sends me to bed. Then", "see what happens."}},
    {PICKLES, "BLACK 4: MR. PICKLES", {"I'm the chords. I play", "them in my sleep!", "This key wakes me up.", "Again: one lap, and", "I'm out."}},
    {PANCAKE, "BLACK 5: SONG", {"On: we play a whole song,", "quiet parts and all.", "Off: everybody plays,", "all the time."}},
    {PANCAKE, "BLACK 6: STUTTER", {"Hold it and we get stuck", "on two notes. Let go and", "we're back on the beat."}},
    {PANCAKE, "BLACK 7: BACKWARDS", {"Hold it and the tune", "turns around. I still", "chase it."}},
    {PANCAKE, "BLACK 8: ZOOMIES!", {"Hold it and we run", "twice as fast. This is", "the best button."}},
    {PANCAKE, "BLACK 9: UP", {"Hold it and we climb", "the curtains: everything", "goes higher."}},
    {G, "BLACK 10: DIVE", {"Hold it and it all goes", "under water. Let go to", "come up for air."}},
    {PICKLES, "BLACK 11: MR. PICKLES", {"Me again! Same as REC:", "laps of the whole room!", "Pancake comes too.", "G growls. Zed leaves."}},
};

static void help_draw(const help_t *h, const view_t *w)
{
    const vibe_t *v = w->v;
    uint16_t paper = mix(v->ground, v->soft, 3), edge = mix(v->ground, v->soft, 9), ink = mix(v->soft, C_WHITE, 11);
    uint32_t i, n = 0;
    int32_t top = 10, tall, x = 100;
    while (n < 5u && h->line[n])
        n++;
    tall = 14 + (int32_t)n * 23;
    top = 146 - tall;                                    /* the bubble sits just over whoever is talking */
    cv_rect(8, top + 3, 224, tall - 6, edge);
    cv_rect(11, top, 218, tall, edge);
    cv_rect(10, top + 4, 220, tall - 8, paper);
    cv_rect(12, top + 2, 216, tall - 4, paper);
    for (i = 0; i < 8u; i++) {                           /* its tail */
        cv_rect(112 + (int32_t)i, 144 + (int32_t)i, 18 - 2 * (int32_t)i, 1, edge);
        if (i < 6u)
            cv_rect(114 + (int32_t)i, 144 + (int32_t)i, 14 - 2 * (int32_t)i, 1, paper);
    }
    for (i = 0; i < n; i++)
        centred(120, top + 8 + (int32_t)i * 23, &FONT_S, h->line[i], ink);
    sit(h->who, x, FLOOR_Y, 0, v->soft);
}

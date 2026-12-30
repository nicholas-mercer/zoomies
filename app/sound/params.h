/* SPDX-License-Identifier: GPL-3.0-only */
/* What each sound knob is, for whoever makes the next voice: what it measures, whom it touches, and when. sound.c takes its ranges from here, and tests/contract_test.c
 * turns every one of them and hears whether this is true. A knob keeps its label and its promise (help.h) whatever the voice; how a voice keeps it is the voice's
 * business. A voice that can't keep one leaves it out of `who`, and says so, rather than have it do something else.
 *
 * All of them are 0..1 at the door (snd_set), glide for about 35 ms, and are looked at once in SND_SUB frames. So a knob, or the LFO, can move a thing up to a few dozen
 * times a second without a step. Nothing here is modulation at the rate of sound: a voice that wants that does it inside itself, from its own oscillators.
 * The first four are macros: they push the others about (controls() in sound.c), and are not to be read by a voice. BRIGHT alone is also the filter, for everybody. */
#pragma once
#include "sound.h"

enum { FOR_PANCAKE = 1, FOR_ZED = 2, FOR_G = 4, FOR_PICKLES = 8, FOR_BAND = 15 };
enum { AN_AMOUNT,                        /* 0 none .. 1 all of it; how it is heard is the voice's own curve */
       A_TIME, A_RATE,                   /* seconds, or times a second: lo at 0, and `oct` doublings further at 1 */
       A_CHOICE };                       /* `oct` of them, side by side */
typedef struct { uint8_t what, who; float lo, oct; } param_t;

static const param_t SND_PARAM[NPARAM] = {
    [P_BRIGHT] = {AN_AMOUNT, FOR_BAND, 0, 0}, [P_FUZZY] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED | FOR_G, 0, 0},
    [P_BOUNCY] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED | FOR_G, 0, 0}, [P_DREAMY] = {AN_AMOUNT, FOR_BAND, 0, 0},
    [P_SHAPE] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED, 0, 0}, [P_WIDE] = {AN_AMOUNT, FOR_PANCAKE | FOR_G, 0, 0},
    [P_METAL] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED, 0, 0}, [P_CHONK] = {AN_AMOUNT, FOR_PANCAKE, 0, 0},
    [P_GROWL] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED, 0, 0}, [P_GRIT] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED | FOR_G, 0, 0},
    [P_AIR] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED, 0, 0}, [P_SQUELCH] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED | FOR_G, 0, 0},
    [P_SOFT] = {A_TIME, FOR_PANCAKE | FOR_ZED, 0.0025f, 7.6f},           /* a note is there. (Zed's go 4 doublings at most: she is short) */
    [P_LENGTH] = {A_TIME, FOR_PANCAKE | FOR_ZED | FOR_G, 0.045f, 4.8f},  /* the loud part has died away to a third */
    [P_TAIL] = {A_TIME, FOR_PANCAKE | FOR_ZED | FOR_G, 0.15f, 4.3f},     /* and the quiet part */
    [P_SNAP] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED | FOR_G, 0, 0},
    [P_SPEED] = {A_RATE, FOR_PANCAKE | FOR_ZED, 0.05f, 7.3f}, [P_AMOUNT] = {AN_AMOUNT, FOR_PANCAKE | FOR_ZED, 0, 0},
    [P_WHERE] = {A_CHOICE, FOR_PANCAKE | FOR_ZED, 0, 4}, [P_SWIRL] = {AN_AMOUNT, FOR_BAND, 0, 0},
    [P_ECHO] = {AN_AMOUNT, FOR_BAND, 0, 0}, [P_GAP] = {A_CHOICE, FOR_BAND, 0, 6},
    [P_ROOMY] = {AN_AMOUNT, FOR_BAND, 0, 0}, [P_PUMP] = {AN_AMOUNT, FOR_BAND, 0, 0},
    [P_PANCAKE] = {AN_AMOUNT, FOR_PANCAKE, 0, 0}, [P_ZED] = {AN_AMOUNT, FOR_ZED, 0, 0}, [P_G] = {AN_AMOUNT, FOR_G, 0, 0}, [P_PICKLES] = {AN_AMOUNT, FOR_PICKLES, 0, 0},
};

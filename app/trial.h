/* SPDX-License-Identifier: GPL-3.0-only */
/* Four places' sounds, two gestures, and the room and the ending, which all began as experiments: docs/character-and-performance/README.md, and for RUST CLAWS docs/trust-and-share/MONO.md. Both numbers
 * are what the ordinary build has, on the owner's word: 7 and 1 since 1.10.0-beta1, 15 since he listened to RUST CLAWS' chords, which is 1.10.1-beta1. With both at 0 not a line of either is in it, and its sound is 1.9.0-beta1's to the last bit (tests/trial_test.py):
 * that is what a change is held against. tools/trial/build.py makes a build with other numbers, and it says so when a computer asks.
 *
 *   TRIAL_WORLDS  bits: 1 BIG ROOM, 2 3 AM, 4 UNDER THE SOFA have the sound of app/trial/worlds.h in place of the one they had
 *                 8: RUST CLAWS' chords keep something where left and right are added: docs/trust-and-share/MONO.md. Without it, RUST CLAWS is 1.10.0-beta1's
 *   TRIAL_PUNCH   1: PAWS ON, in time (FX), has CHOP and SNAG where BLOOM and PUMP are: app/sound/punch.h
 *   TRIAL_PERFORM 1: the room and the ending, app/music/perform.h, docs/little-performance/README.md. 1 in the ordinary build since 1.12.0-beta1, on the owner's word that it
 *                 works on his FM-1. At 0 not a line of it is there, and it is 1.11.0-beta1 to the sample (tests/perform_test.py)
 *   TRIAL_GROOVE  1: borrow my groove, app/music/groove.h, docs/borrow-my-groove/README.md: PAWS ON has a fourth face, YOUR GROOVE, where the white keys are a rhythm and
 *                 whoever has the tune answers it. 1 in the ordinary build since 1.13.0-beta1, on the owner's word that the experiment sounded right to him in the browser and on his FM-1.
 *                 At 0 not a line of it is there, and it is 1.12.0-beta1 but for a note-off that is no longer late (tests/groove_test.py). Needs TRIAL_PERFORM 1
 *                 2: the experiment's audition as well (tools/groove/audition.py): the low pattern can answer too, asked for with controller 22 at 1. Never an ordinary build's */
#pragma once
#ifndef TRIAL_WORLDS
#define TRIAL_WORLDS 15
#endif
#ifndef TRIAL_PUNCH
#define TRIAL_PUNCH 1
#endif
#ifndef TRIAL_PERFORM
#define TRIAL_PERFORM 1
#endif
#ifndef TRIAL_GROOVE
#define TRIAL_GROOVE 1
#endif

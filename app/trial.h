/* SPDX-License-Identifier: GPL-3.0-only */
/* Three places' sounds and two gestures that began as experiments: docs/character-and-performance/README.md. Both numbers are what the ordinary build and every release
 * has since 1.10.0-beta1, on the owner's word. With both at 0 not a line of either is in it, and its sound is 1.9.0-beta1's to the last bit (tests/trial_test.py):
 * that is what a change is held against. tools/trial/build.py makes a build with other numbers, and it says so when a computer asks.
 *
 *   TRIAL_WORLDS  bits: 1 BIG ROOM, 2 3 AM, 4 UNDER THE SOFA have the sound of app/trial/worlds.h in place of the one they had
 *                 8: an experiment, never on here. RUST CLAWS' chords keep something on one loudspeaker: docs/trust-and-share/MONO.md
 *   TRIAL_PUNCH   1: PAWS ON, in time (FX), has CHOP and SNAG where BLOOM and PUMP are: app/sound/punch.h */
#pragma once
#ifndef TRIAL_WORLDS
#define TRIAL_WORLDS 7
#endif
#ifndef TRIAL_PUNCH
#define TRIAL_PUNCH 1
#endif

/* SPDX-License-Identifier: GPL-3.0-only */
/* The sounds three places have since 1.10.0-beta1, in place of the ones in app/vibes.h (TRIAL_WORLDS, app/trial.h; at 0 they have those again). Each is the place's own row of
 * app/vibes.h with a few numbers changed: those are named beside it, and tools/trial/worlds.py prints them from the two rows themselves, so the list can't drift from the code.
 * Tempo, key, mood, swing, zoom and all 32 knobs are the place's own, so a kept creation's numbers mean what they meant, and no tune is different: worlds.h isn't touched.
 * What each is after, what was measured and what nobody has heard: docs/character-and-performance/WORLDS.md. Whoever wrote these can't hear them. */
#pragma once
#define TRIAL_BIG_ROOM 1
#define TRIAL_3AM 2
#define TRIAL_SOFA 4
#define TRIAL_RUST_MONO 8                /* chosen by the owner after listening, and in the ordinary build since: docs/trust-and-share/MONO.md. No release has it yet */

static const profile_t CANDIDATE[] = {
    /* BIG ROOM: the chords are the glow. They open further when struck and close again, sit wider, and the line ends where its note ends, so the pump and the echoes have
     * something to breathe in.  chord: cut 1000 > 1350, cross 0.4 > 0.25, under/over 0.9965/1.0035 > 0.9955/1.0045, touch 0.5 > 0.9.  lead: cut 0.4 > 0.6 */
    {.bpm10 = 1240, .mood = MOOD_MOODY, .key = 5, .zoom = 44,
        .snd = {3000.0f, 0.88f, 0.6f, .lead = {0.6f, 0.6f, 2.0f}, .spark = {1.0f, 0.2f, 0.0f, 1.0f, -0.3f},
            .chord = {1350.0f, 1.2f, 0.25f, 0.9955f, 1.0045f, 0.00015f, 0.0003f, 0.7f, 0.9f}, .bass = {0.8f, 0.9f, 0.6f, 0.4f, 0.006f}, .dark = 0.5f,
            .voice = {.body = 0.75f, .twin = 0.005f, .drive = 1.2f, .talk = 0.5f, .room = 0.15f}, .zed = {MADE_STRING, 0.12f, 0.15f, 0.0f, 0.32f} FEEL(1.0f, 0.17f, 0.3f, 0.0f, 0.46f, 0.08f, 2.4f)},
        .p = {50, 50, 50, 50,   64, 70, 0, 26,   0, 28, 6, 22,   8, 46, 44, 46,   16, 18, 0, 22,   34, 56, 54, 66,   92, 84, 78, 52,   0, 14, 6, 0}},
    /* 3 AM: the one who is making something comes forward, and the chords under her are short. Her key is hollow: its second sine is a twelfth above, not an octave.
     * pancake: loud 0.47 > 0.6.  lead: bell 1 > 3.  chord: out 0.0007 > 0.0014, cut 760 > 700 */
    {.bpm10 = 940, .mood = MOOD_MIDNIGHT, .key = 3, .zoom = 44, .swing = 24,
        .snd = {2000.0f, 1.49f, 0.1f, .lead = {0.15f, 0.6f, 3.0f}, .spark = {3.0f, 0.35f, -0.2f, 1.1f, -0.4f},
            .chord = {700.0f, 1.4f, 0.55f, 0.9978f, 1.0022f, 0.0012f, 0.0014f, 0.15f, 0.7f}, .bass = {1.1f, 0.6f, 0.5f, 0.5f, 0.003f}, .dark = 0.4f,
            .voice = {.body = 0.6f, .twin = 0.002f, .drive = 0.5f, .scoop = 0.35f, .room = 0.08f}, .pancake = {MADE_THROAT, 0.15f, 0.9f, 0.0f, 0.6f} FEEL(1.0f, 0.13f, 0.6f, 0.0f, 0.34f, 0.05f, 1.8f)},
        .p = {50, 50, 50, 50,   58, 22, 8, 20,   0, 30, 10, 10,   5, 34, 24, 56,   34, 12, 0, 14,   18, 55, 34, 14,   84, 68, 84, 56,   0, 24, 8, 0}},
    /* UNDER THE SOFA: G's notes begin: a third of his body is a string he plucks, and his mouth snaps open at the start. What answers him is smaller than he is.
     * voice: string 0 > 0.35.  bass: pluck 1.0 > 1.5.  pancake: loud 1.21 > 0.9 */
    {.bpm10 = 920, .mood = MOOD_SPOOKY, .key = 9, .zoom = 40, .swing = 30,
        .snd = {1800.0f, 0.74f, 1.0f, .lead = {0.35f, 0.2f, 3.0f}, .spark = {7.0f, 0.3f, -0.2f, 1.4f, 0.8f},
            .chord = {480.0f, 0.7f, 0.15f, 0.9955f, 1.0045f, 0.00008f, 0.0002f, 0.9f, 0.5f}, .bass = {1.4f, 1.5f, 0.75f, 0.35f, 0.0007f}, .dark = 0.3f,
            .voice = {.body = 0.85f, .twin = 0.008f, .drive = 2.5f, .talk = 1.6f, .scoop = 2.5f, .room = 0.4f, .string = 0.35f}, .pancake = {MADE_STRING, 0.2f, 0.55f, 0.0f, 0.9f}, .zed = {MADE_THROAT, 0.2f, 0.5f, 0.0f, 0.76f} FEEL(1.0f, 0.19f, 1.0f, -0.4f, 0.54f, 0.16f, 1.8f)},
        .p = {50, 50, 50, 50,   10, 26, 24, 0,   4, 36, 12, 34,   16, 54, 58, 22,   12, 26, 34, 34,   30, 70, 54, 0,   84, 68, 82, 58,   0, 22, 6, 0}},
#if TRIAL_WORLDS & TRIAL_RUST_MONO       /* (not a byte of it in a build that doesn't ask) */
    /* RUST CLAWS: its chords are two saws in opposite phase, left against right, so one loudspeaker that adds the two has none of them. Half of each saw's twin
     * instead of all of it: still hollow and wide, and the chords are 10 dB down where left and right are added, not gone. They also reach the echo and the room, which hear
     * only what the two sides share, for the first time.  chord: cross -1.0 > -0.5 */
    {.bpm10 = 1040, .mood = MOOD_SPOOKY, .key = 0, .zoom = 54, .swing = 12,
        .snd = {1250.0f, 1.0f, 1.0f, .lead = {0.0f, 0.75f, 5.0f}, .spark = {7.0f, 0.75f, 0.2f, 1.2f, -1.2f},
            .chord = {1300.0f, 0.5f, -0.5f, 0.99f, 1.01f, 0.004f, 0.0012f, 0.2f, 0.4f}, .bass = {0.5f, 1.6f, 0.45f, 0.55f, 0.02f}, .dark = 0.8f,
            .voice = {.body = 0.8f, .twin = 0.012f, .drive = 2.2f, .talk = 0.3f, .room = 0.1f, .loud = 0.72f}, .pancake = {MADE_WAVE, 0.0f, 0.0f, 0.0f, 1.18f}, .zed = {MADE_STRING, 0.8f, 0.05f, 0.0f, 0.86f} FEEL(1.0f, 0.25f, 0.0f, 0.8f, 0.24f, 0.0f, 2.0f)},
        .p = {50, 50, 50, 50,   84, 22, 34, 34,   46, 56, 16, 44,   0, 24, 18, 52,   46, 30, 67, 0,   18, 20, 30, 24,   66, 60, 88, 50,   0, 26, 40, 0}},
#endif
};
static inline const profile_t *candidate(uint32_t vibe)  /* 0: this place has none, or it isn't asked for */
{
    return (TRIAL_WORLDS & TRIAL_BIG_ROOM) != 0 && vibe == VIBE_BIG_ROOM ? &CANDIDATE[0] : (TRIAL_WORLDS & TRIAL_3AM) != 0 && vibe == VIBE_3AM ? &CANDIDATE[1]
           : (TRIAL_WORLDS & TRIAL_SOFA) != 0 && vibe == VIBE_SOFA ? &CANDIDATE[2]
#if TRIAL_WORLDS & TRIAL_RUST_MONO
           : vibe == VIBE_RUST_CLAWS ? &CANDIDATE[3]
#endif
           : 0;
}

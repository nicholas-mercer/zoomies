# Leads, checked

What was suggested or read about, and what turned out to be so. Read at these commits, on 30 December 2026: [eurorack](https://github.com/pichenettes/eurorack) `f4cfa76`, nt_marbles `6036333`, static-euclidean-rhythm `c41ff60`, [LEAF](https://github.com/spiricom/LEAF) `b15faff`, fm1-dock `16804e7`, fm1-emu `80943d6`, aroum/fm1-custom-fw `0aa68fc`, the fm1-dev wiki `f10f8fd`.
**No code, table or preset from any of them is in Zoomies.**

| Claim | What we found | So |
| --- | --- | --- |
| "Marbles' déjà vu is a shift register" | No. A loop of up to 16 stored random numbers. Below the middle the knob is the chance of a new number at the loop's end; above it, of jumping to another step; near the middle it's locked (`marbles/random/random_sequence.h`, 40 and 160 to 227) | **Wrong.** The idea, one knob from fresh to locked, TANGLE already has in its own way |
| "Flip one bit and one note changes" | Only if a note is one bit. A 16-bit ring read through an 8-bit window: 8 of the next 16 notes. With feedback in it, some 14, and it never heals | **Not for us.** To change one note, change one note. That is what a step does |
| "Tables for Euclid are always cheaper" | The tables we saw cover 8, 16, 24 and 32 steps only, and nobody measured a cycle. The one-line sum gives the same rhythms, but for where they begin, for all 560 pairs up to 32 | **Not shown.** We use the sum. (The tables are LGPL) |
| "LEAF is a ready library" | Mostly MIT, some parts borrowed, several files without a licence at the top. It wants memory from a pool; its plucked string alone some 350 KB (worked out, not run) | **Read, don't copy** |
| "Raw random seeds are bound to sound bad" | A seed isn't music either way. What it may choose from decides | **Too strong.** Ours pick from tables that are all in the scale; whether they're good is for ears |
| "Good tunes have N % steps, N % density" | Depends on the kind of music. RAINY WINDOW has 3 tune notes a bar and LASER POINTER 9, both on purpose | **No universal number.** We compare with ourselves |
| "The project makes a bank of seeds when it builds" | It doesn't. `build.sh` and `tools/` make fonts, faces and pages. A seed is a number you get when you tap ARP | **Not so** |
| "A sound fits in under 256 bytes, so it fits one message" | Two different things. A creation is 238 bytes, its file 250. Over USB each byte of eight bits takes 8/7 of a byte, and there's a frame, an offset, a CRC-32 of the whole, and three steps: begin, data (up to 512 bytes), commit | **Count the trip, not the file.** Ours goes in one data message, and three questions and answers |
| "Six voices are six kinds of synthesis" | Six copies of one voice. Another kind is other code, other memory, and its own time | **No** |
| "Clamp the output and wild feedback is safe" | A clamp stops the number, not the squeal, the offset or the folding back. We've a rescue for sums gone wrong, a limiter, *and* measures for each | **No** |

## Memory

"The chip has X" isn't "an app may have X". Three layers, kept apart:

| | |
| --- | --- |
| **The chip, as others report it** | AC791N, two cores, 578 KB of RAM on it. Some of its family have 2 or 8 MB of SDRAM beside it. **Nobody has shown any on an FM-1: count on none** |
| **What our platform gives an app** (`base/README.md` at `7bc43d48`) | 581 KB of flash; 96 KB of RAM; a pool of 336 KB for big buffers |
| **What Zoomies uses,** from the FM-1 build | [HANDOFF.md](HANDOFF.md#size): 212 KB of flash, 46 of 96 KB, 206 of 336 KB |

Room isn't time. How long a block takes on the FM-1 with this engine: not measured.

A creation can grow by nothing without a new layout in flash: sixteen of 238 bytes are 3,832 of the 3,840 one object holds. A sound of its own for each box would be a decision about flash, not a field more.

## Licences

Eurorack's Marbles, nt_marbles and fm1-emu: MIT. fm1-dock: GPL-3.0, mixed. The wiki: CC BY-SA. aroum/fm1-custom-fw: none given, so not to be copied from.

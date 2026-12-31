# SPDX-License-Identifier: GPL-3.0-only
"""The demo on a MIDI port of this computer's, for trying device mode without an FM-1 (macOS and Linux; not Windows):

    tools/workbench.sh --python -m workbench.pretend [NAME] [TAPE [LOG]]

TAPE: what it plays, over and over, a line each: ms, and the bytes in hex (tests/midi_tape.c makes one from the instrument's own code). Without it, a note a second.
LOG: where it writes when it sent what. It is not an FM-1, and every number is made up. Ctrl-C takes the port away, as a cable out does."""
import sys
import time

import mido

from .links import INST, Pretend

WHO = b"FM-1_0".ljust(27, b"\0")           # (a handshake's answer: a name, _ and digits)
HERE = b"\xF0" + INST.pack7(bytes([0, 0x59, 0x11, 27, 0, 0]) + WHO + bytes([~sum(WHO) & 0xFF])) + b"\xF7"


def main(name="Pretend FM-1", tape=None, log=None):
    tune = [(float(x.split()[0]) / 1000, bytes.fromhex("".join(x.split()[1:]))) for x in open(tape)] if tape else []
    said = open(log, "w") if log else None
    device, out = Pretend(), mido.open_output(name, virtual=True)
    device.who = ("FM-1_0", *device.who[1:])

    def came(msg):
        if msg.type != "sysex":
            return
        pkt = bytes([0xF0, *msg.data, 0xF7])
        for p in [HERE] if pkt in (INST.HS_QUERY, INST.HS_FULL) else device.answer(pkt):
            out.send(mido.Message("sysex", data=p[1:-1]))
    inp = mido.open_input(name, virtual=True, callback=came)
    print(f"{name}: there", flush=True)
    try:
        while tune:
            t0 = time.monotonic()
            for t, b in tune:
                time.sleep(max(t0 + t - time.monotonic(), 0))
                now = time.monotonic()
                out.send(mido.Message.from_bytes(b))
                if said:
                    said.write(f"{now} {b.hex()}\n")
                    said.flush()
        while True:                      # (a note now and then, for the Inspector's listening)
            time.sleep(1)
            out.send(mido.Message("note_on", note=60, velocity=64))
            out.send(mido.Message("note_off", note=60))
    except KeyboardInterrupt:
        pass
    finally:
        inp.close()
        out.close()


if __name__ == "__main__":
    main(*sys.argv[1:4])

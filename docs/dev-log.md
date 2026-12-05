# Dev log

## From MPR121 to CAP1206

The first capacitive version used an MPR121. The current build is a CAP1206 on a custom
board with an ESP32-C3 SuperMini.

## CS4 and CS5 not responding

When I first brought up the CAP1206, CS4 and CS5 did nothing. Reading the registers showed
an analog calibration failure: `0x02 = 0x20` (ACAL_FAIL) with `0x26 = 0x18` pointing at
CS4 and CS5. After recalibrating, the fault cleared, `0x21` read `0x3F` (all six inputs
enabled) and every pad responded.

Watching the cursor wasn't enough to debug this, which is why the separate
[diagnostics sketch](../firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) exists.
Its `a` command recalibrates just CS4/CS5 and `A` does all six.

## Final setup

Wiring settled on SDA GPIO3, SCL GPIO2 and ALERT# GPIO4, with the pad mapping
CS1 left click, CS2 left, CS3 down, CS4 up, CS5 right, CS6 right click.

The [main sketch](../firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino) is the Dec 2 version,
committed as-is from the board.

## First in-mouth test (Dec 2026)

The pads and PCB were sandwiched between two layers of aligner plastic shaped like a
retainer. With it in my mouth and paired to a laptop as a BLE mouse, I could move the
cursor around.

That shows the idea works. It isn't an accuracy study, and it says nothing about whether
the enclosure, materials or power setup are OK for repeated use. I didn't record any
numbers for speed or accuracy.

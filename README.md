# CapPad

[![ESP32-C3 firmware build](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml/badge.svg)](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml)

CapPad is a tongue-operated BLE mouse using six copper electrodes, a CAP1206 capacitive touch controller and an ESP32-C3 SuperMini. The electrode assembly fits between two layers of aligner plastic. Cursor control was demonstrated on a laptop in December 2026.

![Assembled CapPad prototype](media/prototype-retainer.jpg)

## Connections

The CAP1206 uses I2C address `0x28`.

| CAP1206 | ESP32-C3 |
| --- | --- |
| SDA | GPIO3 |
| SCL | GPIO2 |
| ALERT# | GPIO4 |
| VDD | Regulated 3.3 V |
| GND | GND |

ALERT# is open drain. Use suitable pull-ups and keep GPIO2 from being held low during reset.

| Electrode | Action |
| --- | --- |
| CS1 | Left click |
| CS2 | Left |
| CS3 | Down |
| CS4 | Up |
| CS5 | Right |
| CS6 | Right click |

## Firmware and setup

The [BLE mouse sketch](firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino) is the original December 2, 2026 firmware used on the working prototype. The [diagnostic sketch](firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) reads signed sensor deltas, calibration registers, noise flags and ALERT events.

1. Install Arduino IDE, the Espressif ESP32 board package, HijelHID_BLEMouse and NimBLE-Arduino.
2. Select ESP32C3 Dev Module. Enable USB CDC On Boot for serial debugging.
3. Connect the sensor on a dry, insulated bench and upload the BLE mouse sketch.
4. Pair the device named CapPad C3 Mouse. Leave the electrodes untouched during calibration.
5. Release all pads briefly to arm cursor movement and clicks automatically.

Normal operation requires no serial commands or host-side Python program. USB-serial commands `i`, `c`, `k` and `m` are available for debugging.

The firmware uses 40 quiet samples for baseline calibration, adaptive noise thresholds and dominant-pad selection. Direction inputs require two matching samples, while clicks require four and a separate release before re-arming. The sensor is polled approximately every 50 ms, with ALERT edges recorded by an interrupt handler.

## Project files

- [Signal path](docs/architecture.md)
- [Firmware logic](docs/firmware-and-algorithm.md)
- [Bring-up notes](docs/bench-notes.md)
- [Functional demonstration](docs/functional-demonstration.md)
- [Hardware notes](hardware/README.md)
- [Gerber and drill archive](hardware/fabrication/FAB_GERBERS_FINAL.zip) and [inventory](hardware/fabrication/README.md)

The fabrication archive is the reported export used for the assembled board. It contains manufacturing outputs, not editable KiCad sources. Its correspondence to the physical board and manufacturer requirements has not been independently verified.

## Limitations

This is an experimental proof of concept, not a certified medical device. The cursor-control demonstration does not establish intraoral safety. Accuracy, latency, battery runtime and long-term reliability have not been measured in published tests. The enclosure, seams, wire exits, materials and electrical insulation require appropriate review before repeated or prolonged powered intraoral use. Never connect an unregulated lithium cell directly to the 3.3 V rail.

Third-party BLE libraries are external dependencies. No open-source reuse license has been selected.

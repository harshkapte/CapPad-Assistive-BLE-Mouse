# CapPad

[![ESP32-C3 firmware build](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml/badge.svg)](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml)

A tongue-operated Bluetooth mouse. Six copper pads sit inside a retainer-shaped
carrier, a CAP1206 capacitive sensor reads them, and an ESP32-C3 SuperMini sends
the result to a laptop as a regular BLE HID mouse. No drivers or companion app
needed on the laptop side.

<img src="media/prototype-retainer.jpg" alt="CapPad prototype in its retainer-shaped carrier" width="220">

The prototype successfully controlled a laptop cursor during an oral-cavity demonstration. It is a proof of concept, not a medical device. See [Safety](#safety).

## Hardware

- ESP32-C3 SuperMini
- CAP1206 6-channel capacitive touch sensor (I2C address `0x28`) on a small custom PCB
- 6 copper electrode pads, sandwiched between two layers of aligner plastic
- Regulated 3.3 V supply

| CAP1206 | ESP32-C3 |
| --- | --- |
| SDA | GPIO3 |
| SCL | GPIO2 |
| ALERT# | GPIO4 |
| VDD | 3.3 V (regulated) |
| GND | GND |

GPIO2 is a strapping pin on the C3, so don't let anything hold SCL low while the
board boots. ALERT# is open-drain and needs a pull-up, same as the I2C lines.

Pad mapping:

| Pad | Action |
| --- | --- |
| CS1 | Left click |
| CS2 | Left |
| CS3 | Down |
| CS4 | Up |
| CS5 | Right |
| CS6 | Right click |

PCB Gerbers and notes are in [`hardware/`](hardware/).

## Flashing

1. Install the Espressif ESP32 board package in Arduino IDE.
2. Install `NimBLE-Arduino` and `HijelHID_BLEMouse` from the library manager.
   CI builds against ESP32 core 3.3.7, NimBLE-Arduino 2.3.8 and HijelHID_BLEMouse 0.1.0,
   which are the versions targeted by the build workflow.
3. Board: **ESP32C3 Dev Module**. Turn on **USB CDC On Boot** if you want serial output.
4. Open `firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino` and upload.

## Using it

1. Power it up and pair **CapPad C3 Mouse** from the laptop's Bluetooth settings.
2. Don't touch the pads for a couple of seconds while it calibrates.
3. Once all pads have been released for a moment, movement and clicks turn on by themselves.

That's it. Nothing needs to be running on the laptop and there are no serial
commands involved in normal use.

If the board is plugged in over USB, the sketch also accepts a few single-letter
commands on the serial monitor (115200 baud) that I used while debugging:

| Key | Does |
| --- | --- |
| `i` | Print sensor registers and interrupt status |
| `c` | Recalibrate |
| `k` | Toggle clicks on/off |
| `m` | Send a test cursor movement |

## How it works

Every 50 ms the ESP32 reads the six signed delta values from the CAP1206. It keeps
a baseline and a noise estimate for each pad, and a pad only counts as pressed if
it clearly beats every other pad. Movement needs 2 matching readings in a row,
clicks need 4, and a click pad has to be let go before it can click again.
Cursor speed goes up the harder you press.

The full breakdown is in [docs/firmware.md](docs/firmware.md).

## Repo layout

```
firmware/
  CapPad_C3_BLE_Mouse/    main sketch, the one running on the prototype
  CapPad_C3_Diagnostics/  serial-only sketch for checking the sensor, no BLE
hardware/                 wiring notes and PCB Gerbers
docs/
  firmware.md             how the detection logic works
  dev-log.md              bring-up problems and the first in-mouth test
media/                    photos
tests/                    quick source checks run by CI
```

GitHub Actions runs the tests in `tests/` and compiles both sketches on every
push that touches the firmware. Passing CI only means the code builds.

## Safety

Use the prototype on an insulated, dry bench for evaluation.

- The aligner-plastic enclosure hasn't been tested for water ingress, material
  safety or electrical isolation. I haven't measured accuracy, latency or battery life either.
- Do not use it in the mouth again without appropriate review of the enclosure, seams, wire exits, materials, power system and electrical insulation.
- Never run the 3.3 V rail straight from an unregulated lithium cell.

## License

No license has been picked yet, so all rights are reserved for now. The BLE libraries
are separate dependencies and aren't included in this repo.

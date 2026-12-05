# CapPad

[![ESP32-C3 firmware build](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml/badge.svg)](https://github.com/harshkapte/CapPad-Assistive-BLE-Mouse/actions/workflows/arduino-compile.yml)

CapPad is a six-electrode tongue-operated Bluetooth mouse built using an ESP32-C3 SuperMini and a CAP1206 capacitive touch controller. The electrodes sit in a retainer-shaped assembly, and the ESP32-C3 sends normal Bluetooth LE HID mouse events to a laptop.

![Assembled CapPad prototype](media/prototype-retainer.jpg)

**Build status:** The assembled prototype has successfully controlled a laptop cursor during an oral-cavity functional demonstration. This is an experimental proof of concept, **not** a medically certified or clinically validated device.

## Hardware

- **CAP1206:** six capacitive sensing inputs, I2C address `0x28`
- **ESP32-C3 SuperMini:** reads sensor values and generates BLE mouse events
- **Custom PCB:** supplied [two-layer fabrication archive](hardware/fabrication/FAB_GERBERS_FINAL.zip)
- **Electrodes:** six copper pads wired into a retainer-shaped assembly between two aligner-plastic layers

| CAP1206 signal | ESP32-C3 |
| --- | --- |
| SDA | GPIO3 |
| SCL | GPIO2 |
| ALERT# (active LOW) | GPIO4 |
| VDD | Regulated 3.3 V |
| GND | GND |

GPIO2 is an ESP32-C3 boot-strapping pin, so SCL must not be held low at reset. ALERT# is open drain; use suitable pull-ups.

### Electrode mapping

| Sensor | Mouse action |
| --- | --- |
| CS1 | Left click |
| CS2 | Move left |
| CS3 | Move down |
| CS4 | Move up |
| CS5 | Move right |
| CS6 | Right click |

## Firmware

The [main BLE mouse sketch](firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino) contains the **original December 2, 2026 firmware**, restored without changes from the sketch used for the working prototype. The filename is arranged to match Arduino IDE's sketch-folder convention.

The [sensor diagnostic sketch](firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) is separate and is used for observing signed channel deltas, calibration registers, noise flags and GPIO4 ALERT events.

### Build

1. Install Arduino IDE and the Espressif ESP32 board package.
2. Install `HijelHID_BLEMouse` and `NimBLE-Arduino` (the CI workflow checks a fixed dependency set).
3. Select **ESP32C3 Dev Module** and enable **USB CDC On Boot** for debugging.
4. Connect the sensor as shown above and use a **regulated 3.3 V** supply.
5. Open the main `.ino` sketch and upload it to the ESP32-C3.

### Normal operation — no serial commands

1. Power on the prototype and pair **CapPad C3 Mouse** with the laptop using Bluetooth.
2. Keep the electrodes untouched while the firmware completes calibration.
3. Briefly release all electrodes. Once the idle/release interval is satisfied, cursor movement and clicks are enabled **automatically**.
4. Use the six sensing pads to send direction and click inputs.

**No Serial Monitor, host Python program or serial enable command is required for mouse operation.** The BLE link is a HID mouse interface, not a serial console. The sketch does have optional USB-serial diagnostic commands (`i`, `c`, `k`, `m`) for bench debugging, but these are not needed for the demonstrated Bluetooth functionality.

## How touch becomes a mouse event

The CAP1206 provides signed per-electrode delta readings over I2C. The firmware learns an idle baseline for each channel over 40 quiet frames, calculates noise-dependent thresholds, rejects weak or ambiguous touches, and confirms a selection across consecutive samples. Movement requires two matching samples; a click requires four and an independent release before re-arming. GPIO4 records hardware ALERT edges while the program also polls the sensor for continuous cursor control.

More detail: [firmware notes](docs/firmware-and-algorithm.md) and [signal path](docs/architecture.md).

## PCB and project files

- [Main BLE mouse firmware](firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino)
- [CAP1206 diagnostics](firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino)
- [Hardware wiring notes](hardware/README.md)
- [PCB Gerber and drill ZIP](hardware/fabrication/FAB_GERBERS_FINAL.zip)
- [Fabrication archive inventory](hardware/fabrication/README.md)
- [Bring-up notes](docs/bench-notes.md)
- [Functional demonstration record](docs/functional-demonstration.md)
- [Automated Arduino build](.github/workflows/arduino-compile.yml)

The manufacturing ZIP is the export the builder identified as used for the assembled PCB. It contains Gerber/drill outputs, **not** editable KiCad schematic and PCB project files. The archive has not been independently cross-checked against the physical board or manufacturer requirements.

## Scope and safety

CapPad demonstrates functional tongue-driven BLE cursor control, but no measured accuracy, latency, power-runtime, or long-term reliability results are published. The oral-cavity demonstration establishes feasibility, not safety. The aligner-plastic enclosure, its seams and wire exits, materials, power system and electrical insulation have not been independently qualified for intraoral use. Do not assume repeated or prolonged powered intraoral use is safe without appropriate review. Never connect an unregulated lithium cell directly to the ESP32-C3 3.3 V rail.

The third-party BLE libraries are dependencies and are not bundled here. No open-source reuse license has been selected.

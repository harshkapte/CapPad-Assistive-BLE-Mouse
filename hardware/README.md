# Hardware

The prototype uses a CAP1206 six-channel capacitive touch sensor, an ESP32-C3 SuperMini, six copper sensing electrodes, and a retainer-shaped electrode carrier.

| CAP1206 | ESP32-C3 |
| --- | --- |
| SDA | GPIO3 |
| SCL | GPIO2 |
| ALERT# (active LOW) | GPIO4 |
| VDD | Regulated 3.3 V |
| GND | GND |

The CAP1206 seven-bit I2C address is `0x28`. CS1–CS6 are wired to the six electrodes. ALERT# is open drain and needs a pull-up. The I2C lines also need suitable pull-ups; GPIO2 must not be held low during ESP32-C3 boot.

## Fabrication package

The [Gerber/drill ZIP](fabrication/FAB_GERBERS_FINAL.zip) contains the reported fabrication export used for the physical CAP1206 board. The archive includes a two-copper-layer stack-up, solder masks, silkscreen, board outline and drill data; see [archive inventory](fabrication/README.md).

These are **manufacturing output files**, not an editable KiCad design. The source schematic/PCB has not been included because the specific project revision matching the assembled board has not been independently confirmed. The ZIP should be checked with the intended PCB manufacturer before any repeat order.

The retainer assembly has not been qualified for repeated intraoral use by materials, ingress-resistance or electrical safety testing.

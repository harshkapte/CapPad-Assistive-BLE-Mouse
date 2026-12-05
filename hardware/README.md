# Hardware

Parts: CAP1206 sensor on a small custom PCB, ESP32-C3 SuperMini, six copper pads, and a
retainer-shaped carrier made from two layers of aligner plastic.

## Wiring

| CAP1206 | ESP32-C3 |
| --- | --- |
| SDA | GPIO3 |
| SCL | GPIO2 |
| ALERT# | GPIO4 |
| VDD | 3.3 V (regulated) |
| GND | GND |
| CS1–CS6 | the six pads |

- CAP1206 I2C address is `0x28` (7-bit).
- SDA, SCL and ALERT# (open-drain) all need pull-ups.
- GPIO2 is a boot strapping pin, so SCL can't be held low at reset.

## PCB

[`fabrication/FAB_GERBERS_FINAL.zip`](fabrication/FAB_GERBERS_FINAL.zip) is the reported Gerber +
drill export used for the board in the prototype. Exported from KiCad 10.0.8 on 2026-11-11.

- 2-layer FR4, 1.6 mm
- About 22.4 × 17.6 mm (from the job file, not measured)

Inside the zip (`FAB_GERBERS_FINAL/`):

| File | Layer |
| --- | --- |
| `CapPad-TopLayer.gtl` | Top copper |
| `CapPad-BottomLayer.gbl` | Bottom copper |
| `CapPad-TopSolderMaskLayer.gts` | Top mask |
| `CapPad-BottomSolderMaskLayer.gbs` | Bottom mask |
| `CapPad-TopSilkLayer.gto` | Top silk |
| `CapPad-BottomSilkLayer.gbo` | Bottom silk |
| `CapPad-TopPasteMaskLayer.gtp` | Top paste |
| `CapPad-BoardOutLine.gm1` | Outline |
| `CapPad.drl` | Drill (Excellon) |
| `CapPad-job.gbrjob` | Job file / stack-up |

SHA-256: `bed9c1ec9e1c7773030571efdbc190c13da8e5b19ab74878903c41be1203be14`

The KiCad project, schematic and BOM aren't in the repo yet. I haven't confirmed which
revision of the KiCad files matches the board that was made. If you want to order this
board, confirm the design revision, ERC/DRC, stack-up, hole sizes and manufacturer requirements first. The archive has not been independently matched to the physical board.

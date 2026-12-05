# Development notes

## Sensor bring-up

The first capacitive-sensing version used an MPR121. The later design uses a CAP1206 and an ESP32-C3 SuperMini.

CS4 and CS5 initially failed to respond. The register readings during debugging were:

| Register | Value | Observation |
| --- | --- | --- |
| 0x02 | 0x20 | General analog calibration failure |
| 0x26 | 0x18 | CS4 and CS5 calibration flags |
| 0x21 | 0x3F | All six inputs enabled after recovery |

Recalibration cleared the faults and all six electrodes responded. The [diagnostic sketch](../firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) is kept separately for checking signed channel deltas and sensor registers.

## Final assembly

SDA is GPIO3, SCL is GPIO2 and ALERT# is GPIO4. The final pad mapping and build instructions are in the [main README](../README.md).

The December 2 BLE mouse firmware automatically arms after pairing, calibration and a brief idle interval. Serial commands are only for debugging.

The retainer-shaped assembly was made with two aligner-plastic layers. Successful cursor control was reported during an oral-cavity functional test. See the [demonstration record](functional-demonstration.md) for its scope and limitations.

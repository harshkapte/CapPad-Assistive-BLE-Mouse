# Development notes

## Sensor bring-up

An earlier capacitive-sensing version used MPR121 hardware. The current six-channel design uses a CAP1206 and ESP32-C3 SuperMini.

During CAP1206 testing, CS4 and CS5 initially failed to respond. Register checks showed general analog calibration failure (`0x02 = 0x20`) and CS4/CS5 flags (`0x26 = 0x18`). Recalibration and later diagnostic checks showed the faults cleared, all six sensing inputs enabled (`0x21 = 0x3F`) and the electrodes responding.

A separate [diagnostic sketch](../firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) is included because reading the signed deltas and CAP1206 status registers was more useful for bring-up than watching the cursor alone.

## Final wiring and firmware

The ESP32-C3 SuperMini communicates with the sensor over SDA GPIO3 and SCL GPIO2; ALERT# is wired to GPIO4. The final action mapping is CS1 left-click, CS2 left, CS3 down, CS4 up, CS5 right, CS6 right-click.

The [main BLE sketch](../firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino) is the exact December 2 version loaded on the working prototype. Its normal operation does not use serial commands. After pairing, calibration and a brief idle period, it automatically sends BLE HID movement and click events.

## Assembled prototype

The electrode assembly was sandwiched between two aligner-plastic layers in a retainer-shaped form. The builder reported successfully controlling a laptop cursor with this assembly during an oral-cavity functional test. The result demonstrates feasibility but does not establish measured accuracy, service life or intraoral safety.

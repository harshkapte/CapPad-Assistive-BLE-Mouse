# Firmware and gesture logic

This describes the [December 2 BLE mouse sketch](../firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino) used in the working prototype.

## Startup

The ESP32-C3 configures I2C on GPIO3/GPIO2, uses GPIO4 for CAP1206 ALERT#, starts the BLE HID mouse, and collects 40 clean sensor samples for calibration. When the laptop is paired and the electrodes have been released long enough, the sketch **automatically arms mouse movement**. There is no serial enable/stop command.

The Bluetooth connection carries HID mouse events; USB serial is optional for diagnostics and is not needed for normal use.

## Thresholds and selection

Each channel maintains a baseline and noise estimate. The trigger threshold is:

```text
threshold[i] = min(90, max(MIN_TOUCH[i], ceil(3 * noiseLevel[i] + 6)))
MIN_TOUCH = {24, 30, 12, 12, 12, 24}  // CS1 ... CS6
```

1. Read the six signed CAP1206 delta values, touch status, and noise flags over I2C.
2. For the BLE control sketch, calculate `max(0, raw[i] - baseline[i])`. The standalone diagnostic sketch still shows both positive and negative signed deltas.
3. Reject a frame when CAP1206 reports noise.
4. Compare the strongest pad against the second strongest: it must exceed its own threshold, exceed the runner-up by 8 counts, and be at least 20% stronger.
5. Require two matching frames for cursor movement, or four for clicks.
6. Require each click pad to be released for several samples before it can click again.

The firmware updates baselines slowly during quiet periods. Cursor speed is bounded by the sketch and increases with signal strength above threshold.

## ALERT and polling

GPIO4 records falling edges from CAP1206 ALERT#, but I2C transfers happen in the main loop rather than the interrupt handler. The program also polls roughly every 50 ms because its software movement thresholds differ from the sensor's hardware interrupt thresholds.

## Optional USB-serial diagnostics

When the board is connected over USB, the original sketch accepts `i` (interrupt/register status), `c` (restart calibration), `k` (toggle clicks), and `m` (a test cursor movement). These are development aids, not Bluetooth controls, and are unnecessary for the assembled mouse to function.

The [diagnostic-only sketch](../firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino) can be flashed separately to inspect raw measurements without issuing BLE mouse events.

## Limits

The current mouse logic chooses a dominant single pad instead of resolving simultaneous gestures. Actual performance depends on electrode placement, environmental conditions and calibration. The supplied source documents the demonstrated implementation; it should not be mistaken for clinical or long-term performance validation.

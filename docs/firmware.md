# Firmware

Notes on how [CapPad_C3_BLE_Mouse.ino](../firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino)
turns pad touches into mouse events. This is the Dec 2 version that runs on the prototype.

## Signal path

```
CS1..CS6 pads
     |
  CAP1206 ---- ALERT# ----------------+
     |                                |
  I2C 0x28 (SDA GPIO3, SCL GPIO2)   GPIO4
     |                                |
  ESP32-C3 SuperMini <----------------+
     |
  filtering + pad selection
     |
  BLE HID mouse --> laptop
```

Registers the sketch uses:

| Register | What |
| --- | --- |
| `0x00` | Main control (INT flag gets cleared here) |
| `0x03` | Touch status |
| `0x0A` | Noise flags |
| `0x10`–`0x15` | Signed delta counts for CS1–CS6 |

## Startup

On boot it sets up I2C, attaches the ALERT# interrupt on GPIO4 and starts the BLE
mouse. Once a laptop is paired it collects 40 quiet frames to learn a baseline and
noise level for each pad. After that, as soon as every pad has been idle for 6 frames
(about 300 ms), movement is armed. There's no enable command.

## Picking a pad

Each pad's threshold adapts to how noisy it is:

```
threshold[i] = clamp(ceil(3 * noise[i] + 6), MIN_TOUCH[i], 90)
MIN_TOUCH    = {24, 30, 12, 12, 12, 24}   // CS1..CS6
```

The minimums are per action and were carried over from the previous pad layout.

Each frame:

1. Read the six deltas, touch status and noise flags.
2. Throw the frame away if the CAP1206 flags noise.
3. Work out `signal[i] = max(0, raw[i] - baseline[i])`.
4. Take the strongest pad. It has to be over its own threshold, at least 8 counts above
   the runner-up, and at least 20% stronger than it. Otherwise the frame is treated as
   ambiguous and nothing happens.
5. Movement fires after 2 matching frames in a row. Clicks need 4, and the click pad
   must have been released for a few frames since its last click.

While nothing is touched, the baselines and noise estimates keep updating slowly so they
follow gradual drift.

Cursor step is `5 + (peak - threshold) / 6`, clamped to 5–22, so pressing harder moves faster.

## Why it still polls

ALERT# only bumps a counter in the ISR. All I2C happens in `loop()`, which also clears
the INT bit. I kept the 50 ms polling because the software thresholds differ from the
CAP1206's own interrupt thresholds, and an interrupt alone doesn't tell you how hard
the pad is pressed, which is what sets the cursor speed.

## Serial commands

Only useful with USB connected, at 115200 baud: `i` dumps registers, `c` recalibrates,
`k` toggles clicks, `m` sends a test move. None of this is needed over Bluetooth.

## Diagnostics sketch

[CapPad_C3_Diagnostics.ino](../firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino)
doesn't use BLE at all. It prints signed deltas (positive and negative), calibration
registers, noise flags and ALERT edges, and has a serial plotter mode. Send `h` for the
command list. This is what I used to get the sensor working before writing the mouse logic.

## Known limits

- Only one pad is acted on at a time, so no diagonals or click-and-drag.
- Thresholds are tuned for this electrode layout. A different build will probably need its
  `MIN_TOUCH` values adjusted (the diagnostics sketch helps with that).

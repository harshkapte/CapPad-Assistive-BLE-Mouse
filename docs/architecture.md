# Signal path

```text
CS1 ... CS6 copper pads
         |
       CAP1206 -------- ALERT# (active-low) ---- GPIO4
         |                                        |
       I2C (0x28)                                 |
         |                                        |
   SDA3 / SCL2 ------------------------- ESP32-C3 SuperMini
                                                |
                                     pad selection + filtering
                                                |
                                            BLE HID
                                                |
                                              laptop
```

The CAP1206 measures changes in electrode capacitance. Its signed delta registers are `0x10` through `0x15`; the sketch also reads touch status (`0x03`) and noise flags (`0x0A`).

## Why ALERT doesn't replace polling

ALERT# goes low for qualifying sensor interrupts. GPIO4 records falling edges, but the interrupt handler doesn't access I2C. The main loop reads the sensor and then clears the interrupt flag in main control register `0x00`.

I kept periodic reads (nominally every 50 ms) because the software threshold that decides mouse actions is different from the CAP1206's hardware touch/interrupt thresholds. A hardware interrupt on its own doesn't give enough information to choose movement speed.

## Power and startup

SDA is GPIO3, SCL is GPIO2, ALERT# is GPIO4 and the logic supply is 3.3 V. GPIO2 is an ESP32-C3 boot-strapping pin, so SCL must not be forced low at reset. ALERT# uses an open-drain output and requires a suitable pull-up.

The mechanical assembly is still at prototype stage. All electronics should remain on an insulated dry bench for evaluation until any intended intraoral use has received a proper materials and electrical safety review.

# Feather battery check

For the Adafruit ESP32-S3 Feather with the MAX17048 at 0x36, 2500 mAh cell (328) and inline switch (3064). No new libraries are needed.

1. Run make test-battery and make test. Leave simulation enabled and use Upload and Monitor over USB first. The position is simulated but battery reads are always real. Ignore readings without a battery. A gauge response alone cannot verify that a cell is attached.
2. Unplug USB and turn the inline switch off. Inspect the pouch and wires. Do not use a damaged or swollen cell. Keep it clear of sharp headers and solder joints. Plug the switch into the Feather's two-pin battery JST and the battery into the switch, matching red to positive and black to negative. Stop if the polarity is uncertain. Never force the plugs.
3. On battery alone, switch on. Look for the home screen, tap HOLE MAP, and return. Switch off and confirm the display goes dark. If the switch position is unclear, verify it with USB disconnected. A depleted battery may need charging first.
4. With the battery switched on, connect USB-C to the Feather for charging. Monitor the pack while charging on a nonflammable surface. Stop if it becomes hot, swells or shows damage. The yellow CHG light indicates charging with a battery connected. USB can power the board with the switch off, but the disconnected battery cannot charge.
5. With the display and touch verified, unplug USB again. Check the battery reading and confirm the screen remains powered. For field use connect the GPS with power off, set SIMULATION_MODE to false and re-upload. No outdoor logging is included.

## What the display means

The home screen refreshes every five seconds. The serial monitor reports millivolts and estimated state of charge. Green indicates normal, yellow at or below 20% or 3.50 V and red at or below 10% or 3.30 V. These are provisional UI warnings only. Charge before continuing if red. BAT -- indicates an invalid reading or a bus error. The monitor retries automatically. The firmware does not control charging, detect USB, guarantee the battery is connected, or estimate runtime.

## References

- [Feather power and battery management](https://learn.adafruit.com/adafruit-esp32-s3-feather/power-management)
- [Adafruit LiPo care](https://learn.adafruit.com/adabox001/lithium-polymer-battery)
- [MAX17048 data sheet, register table](https://www.analog.com/media/en/technical-documentation/data-sheets/max17048-max17049.pdf#page=10)

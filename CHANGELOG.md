# Pin-Point release history

## v1.0.0 · Offline course maps and live GPS

Pin-Point now runs as a standalone golf rangefinder for all 18 holes at Jones Creek in Evans, Georgia. Live GPS is the default.

### On the device

- Select a hole and see front, center and back yardages alongside its map.
- Tap a layup point, pan the map or switch between automatic and manual 1×, 2× and 4× zoom.
- Cycle through mapped bunkers and estimate entry and carry distances for the nearest hazard on the aim line.
- Measure a shot, monitor the battery and record GPS sessions to flash for USB export.

### Development and verification

- Generate offline geometry from OpenStreetMap and check green targets against their assigned holes.
- Replay recorded GPS fixes through the production C++ filter and compare settling time and stationary scatter.
- Build the ESP32-S3 firmware with PlatformIO. Run the desktop checks with `make check-course test`.

### Known limits

Only Jones Creek is included. The green outlines for Holes 8 and 11 are provisional. Mapped hazard coverage may be incomplete. Absolute yardage accuracy and full-round battery life still need field validation.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0.

## v0.1.0 · Prototype

First functional GPS shot-tracking prototype.

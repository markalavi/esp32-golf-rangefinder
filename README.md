# Pin-Point · Handheld GPS golf rangefinder

**v1.0.0** · ESP32-S3 · Embedded C++ · Python · [Release notes](CHANGELOG.md)

Pin-Point calculates golf yardages and draws interactive maps for all 18 holes at Jones Creek in Evans, Georgia. The course lives in flash, so the device works without a phone or network connection.

| Home | Hole overview |
| --- | --- |
| ![Pin-Point home screen with course selection and GPS logging](docs/images/start.png) | ![Hole 1 showing the map beside front, center and back yardages](docs/images/home.png) |
| **Water crossing** | **Bunker approach** |
| ![Hole 11 showing water entry at 344 yards and carry at 452 yards](docs/images/water.png) | ![Zoomed bunker view with a selected target and carry distance](docs/images/map.png) |

*Firmware renders with simulated positions. Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0.*

## Using the rangefinder

Choose **Select course → Jones Creek** to start on Hole 1. Use **Prev**, **Next**, or **Holes** to change holes. The blue dot shows the filtered GPS position when it falls inside the map. Front, center and back distances are straight-line yardages to stored green targets. The flag marks the center of the green, regardless of the day's pin placement.

Tap the overview to open the detailed map. On Hole 11 above, the green is 477 yards away, but the direct line crosses water from 344 to 452 yards. Tap a layup point to see the distance to that point and the remaining distance to the green. **Front** and **Carry** in this view describe the nearest hazard crossed on the first leg.

Use **Track shot** to mark your starting position. Walk to the ball and stop tracking to measure the displacement. The measurement stays available while you inspect the map.

## How it works

| Engineering problem | Implementation |
| --- | --- |
| Fit detailed maps in memory | [Python tools](tools/build_details.py) compile selected OpenStreetMap features into C++ tables. The [renderer](src/MapDisplay.cpp) draws four 480 × 47 pixel strips and keeps projected vertices for one hole in RAM. |
| Keep yardages stable during zoom and pan | The [projection](src/HoleMap.cpp) turns a tap into a geographic target. [Haversine distance](src/Distance.cpp) uses the coordinates, independent of camera zoom. |
| Calculate hazard carry | The [intersection routine](src/Hazard.cpp) traces the aim line through closed bunker and water polygons. It ignores tangential contact and handles concave boundaries. |
| Balance GPS jitter and lag | An [adaptive filter](src/GpsFilter.cpp) changes smoothing with movement. The [replay tool](tools/optimize_gps.py) runs recorded fixes through the same C++ filter used on the device. |

## Build and test

The firmware uses PlatformIO with the Arduino framework. The desktop tests use Make, Clang++ with C++17 support and Python 3.9 or newer. The generated course headers are included in the repository.

From the project root, run the desktop checks without connecting a board.

```sh
make check-course test
```

Build the firmware with `pio run` or **PlatformIO → Build** in VS Code. Connect the Feather by USB and use **Upload and Monitor** at 115200 baud.

**Live GPS is enabled by default.** With a valid outdoor fix, the top bar shows a satellite count. Without a fix, the map remains available and live yardages show dashes.

For an indoor walkthrough, set `SIMULATION_MODE` to `true` in [src/main.cpp](src/main.cpp) and upload. Hole 1 should show **400 / 417 / 434 yards**. Follow the [map checks](docs/MAP.md), then restore `false` and upload again before field use.

## Validation and limits

- **Map tests** cover all 18 detailed maps, 40 bunker targets and four water crossings on simulated tee-to-center lines. The [course tests](test/test_map/test_course_maps.cpp) also check camera framing, target persistence and loss of GPS fix.
- **Build footprint** for the live v1.0.0 build was 71,216 bytes of static RAM (21.7%) and 621,628 bytes of application flash (43.1%). PlatformIO reports these figures at build time. Peak runtime memory has yet to be measured.
- **GPS performance** depends on reception. In a synthetic high-noise test the current filter reduced stationary RMS error only slightly, from 1.224 m to 1.219 m. See the [filter experiments](docs/GPS_FILTER.md) for the tradeoff with responsiveness.
- **Course accuracy** still needs field validation. Holes 8 and 11 use provisional green outlines. Open stream lines have no mapped width, so they appear on screen without a carry estimate. Full-round battery life remains unverified.

## Hardware

| Component | Interface and role |
| --- | --- |
| Adafruit Feather ESP32-S3, 4 MB flash and 2 MB PSRAM | Runs the firmware and stores course data and field logs |
| Adafruit Mini GPS PA1010D | Receives satellite fixes over I²C via STEMMA QT |
| Adafruit 3.5-inch TFT FeatherWing V2 | 480 × 320 HX8357 display over SPI and TSC2007 resistive touch over I²C |
| 3.7 V, 2500 mAh LiPo with inline switch | Portable power with [MAX17048 battery monitoring](docs/BATTERY.md) |

## Development guides

- [Collect and validate course data](data/README.md) · [Rebuild and test the maps](docs/MAP.md)
- [Record and export GPS sessions](docs/LOGGING.md) · [Analyze a CSV](docs/ANALYSIS.md)
- [Diagnose sampling delays](docs/TIMING.md) · [Replay a field recording](docs/FIELD_REPLAY.md)

Keep personal GPS recordings and reports in the ignored `gps_logs/` directory.

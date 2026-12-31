# ESP32 golf rangefinder

A battery-powered golf rangefinder built around an ESP32-S3 and a 480 × 320 touchscreen. The device calculates yardages and draws the hole from stored geometry, so it works on the course without a phone or network connection.

| Green yardages | Bunker approach |
| --- | --- |
| ![Rendered rangefinder showing front, center and back distances](docs/images/home.png) | ![Simulated approach showing the near edge and carry distance](docs/images/map.png) |

*Firmware screen renders with example data. Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).*

## On the course

- Read straight-line distances to the front, center and back of the green.
- Tap a layup point on any of the 18 detailed maps to see both legs of the shot. Pan or zoom to inspect a bunker and estimate the distance to carry it.
- Mark the ball position and walk to the landing spot to measure a shot.
- Record GPS fixes and battery readings to flash, then export CSV over USB for offline analysis.

**Coverage** · The Jones Creek table includes 18 sets of estimated green targets. Select Jones Creek to open Hole 1. Use Prev, Next or Holes to change the overview and yardages together. Tap any overview for the interactive map. Holes 8 and 11 use provisional outlines. See the [validation notes](data/README.md).

## Build and test

From the repository root, run the desktop checks with Make, Clang++ with C++17 support and Python 3.9 or newer.

```sh
make check-course test
```

This checks the generated map and runs the C++ and Python suites without a board. For the device build, open the project in VS Code with PlatformIO and select **Build**, or run `pio run`.

This branch starts in simulation mode. To try the UI indoors, set `SIMULATION_MODE` to `true` in [main.cpp](src/main.cpp), then use **Upload and Monitor** at 115200 baud. Follow the [map walkthrough](docs/MAP.md). Restore `false` and upload again before field use.

## Hardware

| Component | Role |
| --- | --- |
| Adafruit Feather ESP32-S3, 4 MB flash and 2 MB PSRAM | Firmware and local storage |
| Adafruit PA1010D over STEMMA QT | GPS fixes over I²C |
| 3.5-inch TFT FeatherWing V2 | HX8357 display over SPI and TSC2007 touch over I²C |
| 2500 mAh LiPo and inline switch | Portable power with [battery monitoring](docs/BATTERY.md) |

## Engineering notes

[main.cpp](src/main.cpp) coordinates input, GPS, logging and rendering. [Distance](src/Distance.cpp), [shot tracking](src/ShotTracker.cpp) and [green yardages](src/GolfCourse.cpp) run on both the ESP32 and the desktop test runner.

- **Course geometry** · [Add green targets](data/README.md) or [rebuild the offline maps](docs/MAP.md). The device draws polygons from the generated C++ header.
- **Position filtering** · [Simulate movement](docs/GPS_FILTER.md) and [replay field recordings](docs/FIELD_REPLAY.md) to compare stationary scatter and settling time. Low scatter alone cannot establish absolute accuracy.
- **Field diagnostics** · [Record and export](docs/LOGGING.md), [analyze sessions](docs/ANALYSIS.md) and [check sampling intervals](docs/TIMING.md). Keep personal location logs under the ignored `gps_logs/` directory.

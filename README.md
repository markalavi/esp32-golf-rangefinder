# ESP32 GPS Golf Rangefinder

A handheld GPS-based golf rangefinder built using an
ESP32-S3 and embedded C++.

## Project Status

Active development.

## Hardware

- Adafruit ESP32-S3 Feather
- Adafruit PA1010D GPS Receiver
- Adafruit 3.5-inch 480x320 TFT Touchscreen
- 2500mAh LiPo Battery

## Development Environment

- C++
- PlatformIO
- Visual Studio Code
- Arduino Framework

## Implemented Features

- Non-blocking task scheduling using millis()
- I2C device communication
- GPS receiver integration
- NMEA message parsing
- Haversine distance calculations
- Native C++ unit testing

## Planned Features

- Front, center and back green yardages
- Shot distance tracking
- Interactive touchscreen course maps
- Hazard distance calculations
- GPS accuracy analysis and filtering
- Battery monitoring
- Custom enclosure

## Project Structure

- src/ - Firmware and application logic
- include/ - Header files
- test/ - Automated unit tests
- platformio.ini - PlatformIO configuration
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GPS.h>

#include "Distance.h"
#include "ShotTracker.h"

// ========================================
// Configuration
// ========================================

constexpr bool SIMULATION_MODE = true;

constexpr unsigned long LED_INTERVAL = 2000;
constexpr unsigned long DISPLAY_INTERVAL = 1000;
constexpr unsigned long GPS_TIMEOUT = 3500;

constexpr Coordinate SIM_START = {
    33.550000,
    -82.100000
};

constexpr double SIM_STEP = 0.0001;

// ========================================
// GPS and Shot Tracker Objects
// ========================================

Adafruit_GPS GPS(&Wire);

ShotTracker tracker;

Coordinate currentPosition = SIM_START;

// ========================================
// Timing Variables
// ========================================

unsigned long previousLEDTime = 0;
unsigned long previousDisplayTime = 0;
unsigned long lastGPSUpdate = 0;

// ========================================
// System State
// ========================================

bool ledState = false;
bool receivedGPSData = false;
bool validFix = false;

// ========================================
// Determine GPS Availability
// ========================================

bool hasValidGPS() {

    if (SIMULATION_MODE) {
        return true;
    }

    return receivedGPSData &&
           validFix &&
           (millis() - lastGPSUpdate < GPS_TIMEOUT);
}

// ========================================
// Read and Parse GPS Data
// ========================================

void readGPS() {

    if (SIMULATION_MODE) {
        return;
    }

    GPS.read();

    if (GPS.newNMEAreceived()) {

        char* sentence = GPS.lastNMEA();

        // Identify the position message before parsing
        bool isGGA = strncmp(sentence, "$GNGGA,", 7) == 0 ||
                     strncmp(sentence, "$GPGGA,", 7) == 0;

        if (GPS.parse(sentence) && isGGA) {

            receivedGPSData = true;
            lastGPSUpdate = millis();

            validFix = GPS.fix && GPS.fixquality > 0;

            if (validFix) {

                currentPosition.latitude =
                    GPS.latitudeDegrees;

                currentPosition.longitude =
                    GPS.longitudeDegrees;
            }
        }
    }
}

// ========================================
// Handle User Input
// ========================================

void handleInput() {

    if (Serial.available() == 0) {
        return;
    }

    char command = Serial.read();

    switch (command) {

        // Mark starting position
        case 'm':
        case 'M':

            if (hasValidGPS()) {

                markShot(tracker, currentPosition);

                Serial.println("Shot marked.");

            } else {

                Serial.println("Cannot mark: GPS unavailable.");
            }

            break;

        // Stop tracking
        case 's':
        case 'S':

            if (tracker.state != ShotState::TRACKING) {

                Serial.println("No active shot.");

            } else if (!hasValidGPS()) {

                Serial.println("Cannot stop: GPS unavailable.");

            } else {

                updateShot(tracker, currentPosition);
                stopShot(tracker);

                Serial.println("Shot measurement saved.");
            }

            break;

        // Clear measurement
        case 'c':
        case 'C':

            clearShot(tracker);

            Serial.println("Shot cleared.");

            break;

        // Simulate movement north
        case 'n':
        case 'N':

            if (SIMULATION_MODE) {

                currentPosition.latitude += SIM_STEP;

                Serial.println("Simulated movement north.");
            }

            break;

        // Reset simulated position
        case 'r':
        case 'R':

            if (SIMULATION_MODE) {

                currentPosition = SIM_START;

                Serial.println("Simulation position reset.");
            }

            break;

        // Ignore other characters
        default:
            break;
    }
}

// ========================================
// Update LED
// ========================================

void updateLED(unsigned long currentTime) {

    if (currentTime - previousLEDTime >= LED_INTERVAL) {

        previousLEDTime = currentTime;

        ledState = !ledState;

        digitalWrite(LED_BUILTIN, ledState);
    }
}

// ========================================
// Display Rangefinder Dashboard
// ========================================

void displayRangefinder() {

    Serial.println();
    Serial.println("================================");
    Serial.println("        GOLF RANGEFINDER");
    Serial.println("================================");

    // Display GPS information
    if (SIMULATION_MODE) {

        Serial.println("Mode: SIMULATION");

    } else {

        Serial.println("Mode: LIVE GPS");

        if (hasValidGPS()) {

            Serial.println("GPS Fix: VALID");

            Serial.print("Satellites: ");
            Serial.println(GPS.satellites);

            Serial.print("HDOP: ");
            Serial.println(GPS.HDOP, 2);

            Serial.print("Altitude: ");
            Serial.print(GPS.altitude, 1);
            Serial.println(" m");

        } else {

            Serial.println("GPS Fix: UNAVAILABLE");
        }
    }

    // Display current coordinates
    if (hasValidGPS()) {

        Serial.print("Latitude: ");
        Serial.println(currentPosition.latitude, 6);

        Serial.print("Longitude: ");
        Serial.println(currentPosition.longitude, 6);
    }

    Serial.println("--------------------------------");

    // Display tracking state
    switch (tracker.state) {

        case ShotState::IDLE:

            Serial.println("Shot Tracking: IDLE");
            Serial.println("Distance: --");

            break;

        case ShotState::TRACKING:

            Serial.println("Shot Tracking: ACTIVE");

            if (hasValidGPS()) {

                Serial.print("Distance: ");
                Serial.print(tracker.distanceYards, 1);
                Serial.println(" yards");

            } else {

                Serial.println("Distance: GPS unavailable");
            }

            break;

        case ShotState::STOPPED:

            Serial.println("Shot Tracking: STOPPED");

            Serial.print("Final Distance: ");
            Serial.print(tracker.distanceYards, 1);
            Serial.println(" yards");

            break;
    }

    Serial.println("--------------------------------");
    Serial.println("[M] Mark  [S] Stop  [C] Clear");

    if (SIMULATION_MODE) {

        Serial.println("[N] Move North  [R] Reset GPS");
    }

    Serial.println("================================");
}

// ========================================
// Initial Setup
// ========================================

void setup() {

    Serial.begin(115200);

    pinMode(LED_BUILTIN, OUTPUT);

    // Initialize physical GPS only in live mode
    if (!SIMULATION_MODE) {

        Wire.begin();

        GPS.begin(0x10);

        GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);
        GPS.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);
    }

    Serial.println("Golf Rangefinder Initialized");
}

// ========================================
// Main Program Loop
// ========================================

void loop() {

    unsigned long currentTime = millis();

    // Task 1: Read GPS data
    readGPS();

    // Task 2: Process user commands
    handleInput();

    // Task 3: Update LED
    updateLED(currentTime);

    // Task 4: Update measurement and display
    if (currentTime - previousDisplayTime >= DISPLAY_INTERVAL) {

        previousDisplayTime = currentTime;

        if (hasValidGPS()) {

            updateShot(tracker, currentPosition);
        }

        displayRangefinder();
    }
}
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GPS.h>
#include <Adafruit_TSC2007.h>
#include <cmath>
#include <cstring>

#include "ShotTracker.h"
#include "TouchInput.h"
#include "Display.h"

// ========================================
// Operating Mode
// ========================================

// true  = Simulated GPS
// false = Physical GPS receiver

constexpr bool SIMULATION_MODE = false;

// ========================================
// Hardware Configuration
// ========================================

constexpr uint8_t GPS_ADDRESS = 0x10;
constexpr uint8_t TOUCH_ADDRESS = 0x48;

// ========================================
// Timing Configuration
// ========================================

constexpr unsigned long TOUCH_INTERVAL = 20;
constexpr unsigned long RELEASE_TIME = 80;
constexpr unsigned long GPS_TIMEOUT = 3500;
constexpr unsigned long STATUS_INTERVAL = 1000;

// ========================================
// Simulation Configuration
// ========================================

constexpr Coordinate SIM_START = {
    33.550000,
    -82.100000
};

constexpr double SIM_STEP = 0.0001;

// ========================================
// Hardware Objects
// ========================================

Adafruit_GPS GPS(&Wire);
Adafruit_TSC2007 touch;

// ========================================
// Application Objects
// ========================================

ShotTracker tracker;

Coordinate currentPosition = {0.0, 0.0};

// ========================================
// GPS State
// ========================================

bool receivedGPSData = false;
bool validFix = false;

unsigned long lastGPSUpdate = 0;
unsigned long previousStatusTime = 0;

// ========================================
// Touchscreen State
// ========================================

bool touchReady = false;
bool touchActive = false;

unsigned long previousTouchTime = 0;
unsigned long lastContactTime = 0;

// ========================================
// Display State
// ========================================

long previousDistanceTenths = -1;

ShotState previousState = ShotState::IDLE;

bool firstRender = true;
bool previousGPSValid = false;
bool distanceHidden = false;

// ========================================
// Check GPS Validity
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
// Initialize GPS
// ========================================

void initializeGPS() {

    if (SIMULATION_MODE) {

        currentPosition = SIM_START;

        Serial.println("Simulation mode enabled.");

        return;
    }

    GPS.begin(GPS_ADDRESS);

    // Request position and navigation messages
    GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);

    // Request one update per second
    GPS.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);

    Serial.println("GPS initialization requested.");
}

// ========================================
// Read GPS Data
// ========================================

void readGPS() {

    if (SIMULATION_MODE) {
        return;
    }

    GPS.read();

    if (!GPS.newNMEAreceived()) {
        return;
    }

    char* sentence = GPS.lastNMEA();

    // Identify GGA position messages
    bool isGGA =
        strncmp(sentence, "$GNGGA,", 7) == 0 ||
        strncmp(sentence, "$GPGGA,", 7) == 0;

    // Parse incoming message
    if (!GPS.parse(sentence)) {
        return;
    }

    // Only refresh position from GGA messages
    if (isGGA) {

        receivedGPSData = true;

        lastGPSUpdate = millis();

        validFix = GPS.fixquality > 0;

        if (validFix) {

            currentPosition.latitude =
                GPS.latitudeDegrees;

            currentPosition.longitude =
                GPS.longitudeDegrees;

            // Update distance with fresh position
            updateShot(tracker, currentPosition);
        }
    }
}

// ========================================
// Check Button Press
// ========================================

bool buttonPressed(
    TouchPoint point,
    const Button& button
) {

    return isButtonPressed(
        point,
        button.x,
        button.y,
        button.width,
        button.height
    );
}

// ========================================
// Handle Touchscreen Commands
// ========================================

void handleButtonPress(TouchPoint point) {

    // MARK
    if (buttonPressed(point, MARK_BUTTON)) {

        if (hasValidGPS()) {

            markShot(tracker, currentPosition);

            Serial.println("Shot marked.");
        }
        else {

            Serial.println("Cannot mark: GPS unavailable.");
        }
    }

    // STOP
    else if (buttonPressed(point, STOP_BUTTON)) {

        if (tracker.state == ShotState::TRACKING &&
            hasValidGPS()) {

            updateShot(tracker, currentPosition);

            stopShot(tracker);

            Serial.println("Shot stopped.");
        }
        else {

            Serial.println("No active shot or GPS unavailable.");
        }
    }

    // CLEAR
    else if (buttonPressed(point, CLEAR_BUTTON)) {

        clearShot(tracker);

        Serial.println("Shot cleared.");
    }

    // SIMULATED MOVEMENT
    else if (SIMULATION_MODE &&
             buttonPressed(point, MOVE_BUTTON)) {

        currentPosition.latitude += SIM_STEP;

        updateShot(tracker, currentPosition);

        Serial.println("Simulated movement.");
    }

    // RESET SIMULATED GPS
    else if (SIMULATION_MODE &&
             buttonPressed(point, RESET_BUTTON)) {

        currentPosition = SIM_START;

        updateShot(tracker, currentPosition);

        Serial.println("Simulated GPS reset.");
    }
}

// ========================================
// Process Touchscreen Input
// ========================================

void processTouch() {

    if (!touchReady) {
        return;
    }

    unsigned long currentTime = millis();

    if (currentTime - previousTouchTime < TOUCH_INTERVAL) {
        return;
    }

    previousTouchTime = currentTime;

    uint16_t rawX;
    uint16_t rawY;
    uint16_t z1;
    uint16_t z2;

    bool pressed =
        touch.read_touch(&rawX, &rawY, &z1, &z2)
        && z1 > 0;

    if (pressed) {

        lastContactTime = currentTime;

        if (!touchActive) {

            touchActive = true;

            TouchPoint point =
                calibrateTouch(rawX, rawY);

            handleButtonPress(point);
        }
    }
    else {

        if (currentTime - lastContactTime >= RELEASE_TIME) {

            touchActive = false;
        }
    }
}

// ========================================
// Refresh Display
// ========================================

void refreshDisplay() {

    unsigned long currentTime = millis();

    bool gpsValid = hasValidGPS();

    // Hide stale distance during active tracking
    bool hideDistance =
        tracker.state == ShotState::TRACKING &&
        !gpsValid;

    if (hideDistance) {

        if (!distanceHidden || firstRender) {

            displayNoDistance();

            distanceHidden = true;
        }
    }
    else {

        long currentDistanceTenths =
            std::lround(tracker.distanceYards * 10.0);

        if (firstRender ||
            distanceHidden ||
            currentDistanceTenths != previousDistanceTenths) {

            updateDistance(tracker.distanceYards);

            previousDistanceTenths = currentDistanceTenths;

            distanceHidden = false;
        }
    }

    // Update tracking status
    if (firstRender || tracker.state != previousState) {

        updateTrackingStatus(tracker.state);

        previousState = tracker.state;
    }

    // Update GPS information
    if (!SIMULATION_MODE &&
        (firstRender ||
         gpsValid != previousGPSValid ||
         currentTime - previousStatusTime >= STATUS_INTERVAL)) {

        previousStatusTime = currentTime;

        updateGPSStatus(
            gpsValid,
            GPS.satellites,
            GPS.HDOP
        );

        previousGPSValid = gpsValid;
    }

    firstRender = false;
}

// ========================================
// Serial Diagnostics
// ========================================

void printGPSDiagnostics() {

    static unsigned long previousPrintTime = 0;

    unsigned long currentTime = millis();

    if (SIMULATION_MODE ||
        currentTime - previousPrintTime < 1000) {

        return;
    }

    previousPrintTime = currentTime;

    if (hasValidGPS()) {

        Serial.print("Latitude: ");
        Serial.print(currentPosition.latitude, 6);

        Serial.print(" | Longitude: ");
        Serial.print(currentPosition.longitude, 6);

        Serial.print(" | Satellites: ");
        Serial.print(GPS.satellites);

        Serial.print(" | HDOP: ");
        Serial.print(GPS.HDOP, 2);

        Serial.print(" | Distance: ");
        Serial.print(tracker.distanceYards, 1);

        Serial.println(" yd");
    }
    else if (!receivedGPSData) {

        Serial.println("Waiting for GPS messages...");
    }
    else if (currentTime - lastGPSUpdate >= GPS_TIMEOUT) {

        Serial.println("GPS data timeout.");
    }
    else {

        Serial.println("Searching for satellites...");
    }
}

// ========================================
// Initial Setup
// ========================================
void setup() {

    Serial.begin(115200);

    delay(1000);

    // Initialize shared I2C bus
    Wire.begin();

    // Initialize LCD
    initializeDisplay();

    // Initialize GPS first
    initializeGPS();

    // Set standard I2C clock speed
    Wire.setClock(100000);

    delay(500);

    // Scan I2C bus
    Serial.println("Scanning I2C bus...");

    for (byte address = 1; address < 127; address++) {

        Wire.beginTransmission(address);

        byte error = Wire.endTransmission();

        if (error == 0) {

            Serial.print("Device found at 0x");
            Serial.println(address, HEX);
        }
    }

    Serial.println("Scan complete.");

    // Initialize touchscreen last
    touchReady = touch.begin(TOUCH_ADDRESS, &Wire);

    if (touchReady) {

        Serial.println("Touchscreen initialized successfully.");

    }
    else {

        Serial.println("ERROR: Touchscreen initialization failed.");
    }

    // Draw interface
    drawShotTrackerScreen(SIMULATION_MODE);

    refreshDisplay();

    Serial.println("Golf Rangefinder initialized.");
}

// ========================================
// Main Program Loop
// ========================================

void loop() {

    readGPS();

    processTouch();

    refreshDisplay();

    printGPSDiagnostics();
}
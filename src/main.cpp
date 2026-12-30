#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_TSC2007.h>
#include <cmath>

#include "ShotTracker.h"
#include "TouchInput.h"
#include "Display.h"

// ========================================
// Touchscreen Configuration
// ========================================

constexpr uint8_t TOUCH_ADDRESS = 0x48;

constexpr unsigned long TOUCH_INTERVAL = 20;
constexpr unsigned long RELEASE_TIME = 80;

// ========================================
// Simulation Configuration
// ========================================

constexpr Coordinate SIM_START = {
    33.550000,
    -82.100000
};

constexpr double SIM_STEP = 0.0001;

// ========================================
// Hardware and Application Objects
// ========================================

Adafruit_TSC2007 touch;

ShotTracker tracker;

Coordinate currentPosition = SIM_START;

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

// ========================================
// Check Whether a Button Was Pressed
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

        markShot(tracker, currentPosition);

        Serial.println("Shot marked.");
    }

    // STOP
    else if (buttonPressed(point, STOP_BUTTON)) {

        if (tracker.state == ShotState::TRACKING) {

            updateShot(tracker, currentPosition);
            stopShot(tracker);

            Serial.println("Shot stopped.");
        }
    }

    // CLEAR
    else if (buttonPressed(point, CLEAR_BUTTON)) {

        clearShot(tracker);

        Serial.println("Shot cleared.");
    }

    // MOVE
    else if (buttonPressed(point, MOVE_BUTTON)) {

        currentPosition.latitude += SIM_STEP;

        Serial.println("Simulated movement north.");
    }

    // RESET GPS
    else if (buttonPressed(point, RESET_BUTTON)) {

        currentPosition = SIM_START;

        Serial.println("Simulated GPS reset.");
    }
}

// ========================================
// Read Touchscreen and Debounce Input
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

        // Require a short release before another press
        if (currentTime - lastContactTime >= RELEASE_TIME) {

            touchActive = false;
        }
    }
}

// ========================================
// Update Display Only When Necessary
// ========================================

void refreshDisplay() {

    long currentDistanceTenths =
        std::lround(tracker.distanceYards * 10.0);

    // Redraw only if displayed distance changed
    if (firstRender ||
        currentDistanceTenths != previousDistanceTenths) {

        updateDistance(tracker.distanceYards);

        previousDistanceTenths = currentDistanceTenths;
    }

    // Redraw status only if state changed
    if (firstRender || tracker.state != previousState) {

        updateTrackingStatus(tracker.state);

        previousState = tracker.state;
    }

    firstRender = false;
}

// ========================================
// Initial Setup
// ========================================

void setup() {

    Serial.begin(115200);

    Wire.begin();

    // Initialize LCD
    initializeDisplay();

    // Initialize touchscreen
    touchReady = touch.begin(TOUCH_ADDRESS, &Wire);

    if (!touchReady) {

        Serial.println("Touchscreen initialization failed.");
        return;
    }

    // Draw static interface
    drawShotTrackerScreen();

    // Draw initial distance and status
    refreshDisplay();

    Serial.println("Shot tracker initialized.");
}

// ========================================
// Main Program Loop
// ========================================

void loop() {

    if (!touchReady) {
        return;
    }

    // Task 1: Process touchscreen input
    processTouch();

    // Task 2: Update shot measurement
    updateShot(tracker, currentPosition);

    // Task 3: Refresh changed display elements
    refreshDisplay();
}
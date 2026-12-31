#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_HX8357.h>

#include "ShotTracker.h"
#include "Battery.h"
#include "Navigation.h"
void updateNavigationBadge(Navigation::State status);
void updateHomeBattery(const Battery::Reading& reading);
#include "GolfCourse.h"

// ========================================
// Screen States
// ========================================

enum class Screen {
    RANGEFINDER,
    SHOT_TRACKER,
    HOLE_MAP
};

// ========================================
// Button Structure
// ========================================

struct Button {

    int x;
    int y;
    int width;
    int height;

    const char* label;

    uint16_t color;
};

// ========================================
// Shot Tracker Buttons
// ========================================

extern const Button MARK_BUTTON;
extern const Button STOP_BUTTON;
extern const Button CLEAR_BUTTON;
extern const Button MOVE_BUTTON;
extern const Button RESET_BUTTON;

// ========================================
// Navigation Buttons
// ========================================

#include "FieldLog.h"
extern const Button LOG_BUTTON;
void drawLogButton(FieldLog::State state, unsigned rows);
extern const Button MAP_BUTTON;
extern const Button TRACK_SHOT_BUTTON;
extern const Button BACK_BUTTON;

// ========================================
// General Display Functions
// ========================================

void initializeDisplay();

void drawButton(const Button& button);

// ========================================
// Rangefinder Screen
// ========================================

void drawRangefinderScreen(
    const char* courseName,
    const GolfHole& hole
);

void updateGreenDistances(
    const GreenDistances& distances
);

void displayNoGreenDistances();

void updateHomeGPS(
    bool simulationMode,
    bool validFix,
    int satellites,
    float hdop
);

// ========================================
// Shot Tracker Screen
// ========================================

void drawShotTrackerScreen(bool simulationMode);

void updateDistance(double distanceYards);

void updateTrackingStatus(ShotState state);

void updateGPSStatus(
    bool validFix,
    int satellites,
    float hdop
);

void displayNoDistance();

#endif
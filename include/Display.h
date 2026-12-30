#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_HX8357.h>

#include "ShotTracker.h"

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
// Button Declarations
// ========================================

extern const Button MARK_BUTTON;
extern const Button STOP_BUTTON;
extern const Button CLEAR_BUTTON;
extern const Button MOVE_BUTTON;
extern const Button RESET_BUTTON;

// ========================================
// Display Functions
// ========================================

void initializeDisplay();

void drawButton(const Button& button);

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
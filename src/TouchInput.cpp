#include <Arduino.h>
#include "TouchInput.h"

// ========================================
// Calibration Constants
// ========================================

constexpr int RAW_LEFT = 355;
constexpr int RAW_RIGHT = 3611;
constexpr int RAW_TOP = 3503;
constexpr int RAW_BOTTOM = 572;

// ========================================
// Display Dimensions
// ========================================

constexpr int SCREEN_WIDTH = 480;
constexpr int SCREEN_HEIGHT = 320;

// ========================================
// Convert Raw Coordinates to Pixels
// ========================================

TouchPoint calibrateTouch(int rawX, int rawY) {

    TouchPoint point;

    // Swap axes and apply calibration
    point.x = map(rawY, RAW_LEFT, RAW_RIGHT, 10, 469);
    point.y = map(rawX, RAW_TOP, RAW_BOTTOM, 10, 309);

    // Keep coordinates within screen boundaries
    point.x = constrain(point.x, 0, SCREEN_WIDTH - 1);
    point.y = constrain(point.y, 0, SCREEN_HEIGHT - 1);

    return point;
}

// ========================================
// Button Hit Detection
// ========================================

bool isButtonPressed(
    TouchPoint point,
    int buttonX,
    int buttonY,
    int width,
    int height
) {

    return point.x >= buttonX &&
           point.x < buttonX + width &&
           point.y >= buttonY &&
           point.y < buttonY + height;
}
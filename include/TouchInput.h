#ifndef TOUCH_INPUT_H
#define TOUCH_INPUT_H

// Structure for calibrated pixel coordinates
struct TouchPoint {
    int x;
    int y;
};

// Function declarations
TouchPoint calibrateTouch(int rawX, int rawY);

bool isButtonPressed(
    TouchPoint point,
    int buttonX,
    int buttonY,
    int width,
    int height
);

#endif
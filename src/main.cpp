#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_HX8357.h>
#include <Adafruit_TSC2007.h>

#include "TouchInput.h"

// ========================================
// Hardware Configuration
// ========================================

constexpr int TFT_CS = 9;
constexpr int TFT_DC = 10;
constexpr int TFT_RST = -1;
constexpr int SD_CS = 5;

constexpr uint8_t TOUCH_ADDRESS = 0x48;

// ========================================
// Hardware Objects
// ========================================

Adafruit_HX8357 tft(TFT_CS, TFT_DC, TFT_RST);
Adafruit_TSC2007 touch;

// ========================================
// Timing Variables
// ========================================

constexpr unsigned long TOUCH_INTERVAL = 20;
unsigned long previousTouchTime = 0;

bool touchReady = false;

// ========================================
// Clear Button Configuration
// ========================================

constexpr int BUTTON_X = 180;
constexpr int BUTTON_Y = 265;
constexpr int BUTTON_WIDTH = 120;
constexpr int BUTTON_HEIGHT = 45;

// ========================================
// Draw Calibration Screen
// ========================================

void drawCalibrationScreen() {

    tft.fillScreen(HX8357_BLACK);

    // Screen border
    tft.drawRect(0, 0, 480, 320, HX8357_WHITE);

    // Title
    tft.setTextColor(HX8357_WHITE);
    tft.setTextSize(2);
    tft.setCursor(108, 35);
    tft.print("TOUCH CALIBRATION TEST");

    // Draw calibration targets
    tft.drawCircle(10, 10, 7, HX8357_YELLOW);
    tft.drawCircle(469, 10, 7, HX8357_YELLOW);
    tft.drawCircle(10, 309, 7, HX8357_YELLOW);
    tft.drawCircle(469, 309, 7, HX8357_YELLOW);
    tft.drawCircle(240, 160, 7, HX8357_YELLOW);

    // Draw clear button
    tft.fillRoundRect(
        BUTTON_X,
        BUTTON_Y,
        BUTTON_WIDTH,
        BUTTON_HEIGHT,
        8,
        HX8357_RED
    );

    tft.setTextColor(HX8357_WHITE);
    tft.setTextSize(2);
    tft.setCursor(210, 280);
    tft.print("CLEAR");
}

// ========================================
// Process Touchscreen Input
// ========================================

void readTouch() {

    uint16_t rawX;
    uint16_t rawY;
    uint16_t z1;
    uint16_t z2;

    if (touch.read_touch(&rawX, &rawY, &z1, &z2)
        && z1 > 0) {

        // Convert raw readings to pixels
        TouchPoint point = calibrateTouch(rawX, rawY);

        // Print calibrated coordinates
        Serial.print("Pixel X: ");
        Serial.print(point.x);

        Serial.print(" | Pixel Y: ");
        Serial.println(point.y);

        // Check if clear button was pressed
        if (isButtonPressed(
                point,
                BUTTON_X,
                BUTTON_Y,
                BUTTON_WIDTH,
                BUTTON_HEIGHT
            )) {

            drawCalibrationScreen();
            Serial.println("Screen cleared.");

        }
        else {

            // Draw green dot at touch location
            tft.fillCircle(
                point.x,
                point.y,
                3,
                HX8357_GREEN
            );
        }
    }
}

// ========================================
// Setup
// ========================================

void setup() {

    Serial.begin(115200);

    Wire.begin();

    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    // Initialize display
    tft.begin(HX8357D);
    tft.setRotation(1);

    // Initialize touchscreen
    touchReady = touch.begin(TOUCH_ADDRESS, &Wire);

    if (!touchReady) {

        Serial.println("Touchscreen initialization failed.");

        tft.fillScreen(HX8357_BLACK);
        tft.setTextColor(HX8357_RED);
        tft.setTextSize(2);
        tft.setCursor(120, 150);
        tft.print("TOUCHSCREEN ERROR");

        return;
    }

    drawCalibrationScreen();

    Serial.println("Calibration test ready.");
}

// ========================================
// Main Loop
// ========================================

void loop() {

    unsigned long currentTime = millis();

    if (touchReady &&
        currentTime - previousTouchTime >= TOUCH_INTERVAL) {

        previousTouchTime = currentTime;

        readTouch();
    }
}
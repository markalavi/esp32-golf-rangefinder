#include "Display.h"
#include <SPI.h>
#include <cstdio>

// ========================================
// Hardware Configuration
// ========================================

constexpr int TFT_CS = 9;
constexpr int TFT_DC = 10;
constexpr int TFT_RST = -1;
constexpr int SD_CS = 5;

// ========================================
// Display Object
// ========================================

Adafruit_HX8357 tft(TFT_CS, TFT_DC, TFT_RST);

// ========================================
// Custom RGB565 Colors
// ========================================

constexpr uint16_t COLOR_BACKGROUND = 0x0841;
constexpr uint16_t COLOR_WHITE      = 0xFFFF;
constexpr uint16_t COLOR_GREEN      = 0x07E0;
constexpr uint16_t COLOR_DARKGREEN  = 0x03E0;
constexpr uint16_t COLOR_RED        = 0xC104;
constexpr uint16_t COLOR_GRAY       = 0x4208;
constexpr uint16_t COLOR_LIGHTGRAY  = 0xBDF7;
constexpr uint16_t COLOR_BLUE       = 0x19EA;
constexpr uint16_t COLOR_YELLOW     = 0xFFE0;

// ========================================
// Button Definitions
// ========================================

const Button MARK_BUTTON = {
    10, 190, 146, 55,
    "MARK", COLOR_DARKGREEN
};

const Button STOP_BUTTON = {
    167, 190, 146, 55,
    "STOP", COLOR_RED
};

const Button CLEAR_BUTTON = {
    324, 190, 146, 55,
    "CLEAR", COLOR_GRAY
};

const Button MOVE_BUTTON = {
    10, 255, 225, 55,
    "+ MOVE", COLOR_BLUE
};

const Button RESET_BUTTON = {
    245, 255, 225, 55,
    "RESET GPS", COLOR_BLUE
};

// ========================================
// Navigation Buttons
// ========================================

const Button LOG_BUTTON = {
    246, 258, 218, 54, "START LOG", COLOR_GRAY
};

const Button BACK_BUTTON = {
    5, 2, 95, 34,
    "< BACK", COLOR_GRAY
};

// ========================================
// Centered Text Helper
// ========================================

static void drawCenteredText(
    const char* text,
    int centerX,
    int centerY,
    uint8_t textSize,
    uint16_t color
) {

    int16_t x1, y1;
    uint16_t width, height;

    tft.setTextSize(textSize);
    tft.setTextColor(color);

    tft.getTextBounds(
        text, 0, 0,
        &x1, &y1,
        &width, &height
    );

    int cursorX = centerX - width / 2 - x1;
    int cursorY = centerY - height / 2 - y1;

    tft.setCursor(cursorX, cursorY);
    tft.print(text);
}

// ========================================
// Initialize Display
// ========================================

void initializeDisplay() {

    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    tft.begin(HX8357D);
    tft.setRotation(1);
    tft.setTextWrap(false);

    tft.fillScreen(COLOR_BACKGROUND);
}

// ========================================
// Draw Reusable Button
// ========================================

void drawButton(const Button& button) {

    tft.fillRoundRect(
        button.x,
        button.y,
        button.width,
        button.height,
        8,
        button.color
    );

    drawCenteredText(
        button.label,
        button.x + button.width / 2,
        button.y + button.height / 2,
        2,
        COLOR_WHITE
    );
}

// ========================================
// Draw Main Shot Tracker Screen
// ========================================

// ========================================
// Draw Main Shot Tracker Screen
// ========================================

void drawShotTrackerScreen(bool simulationMode) {

    tft.fillScreen(COLOR_BACKGROUND);

    // Navigation button
    drawButton(BACK_BUTTON);

    // Header
    tft.setTextColor(COLOR_WHITE);
    tft.setTextSize(2);
    tft.setCursor(115, 12);
    tft.print("SHOT TRACKER");

    // Operating mode
    if (simulationMode) {

        tft.fillCircle(334, 19, 4, COLOR_YELLOW);

        tft.setTextColor(COLOR_YELLOW);
        tft.setCursor(346, 12);
        tft.print("SIMULATION");

    }
    else {

        tft.setTextColor(COLOR_WHITE);
        tft.setCursor(369, 12);
        tft.print("LIVE GPS");
    }

    // Header separator
    tft.drawFastHLine(
        10, 38, 460, COLOR_GRAY
    );

    // Distance units
    drawCenteredText(
        "YARDS",
        240,
        132,
        2,
        COLOR_LIGHTGRAY
    );

    // Primary controls
    drawButton(MARK_BUTTON);
    drawButton(STOP_BUTTON);
    drawButton(CLEAR_BUTTON);

    // Simulation controls
    if (simulationMode) {

        drawButton(MOVE_BUTTON);
        drawButton(RESET_BUTTON);
    }
}
// ========================================
// Update Distance
// ========================================

void updateDistance(double distanceYards) {

    // Erase only the previous distance
    tft.fillRect(
        0, 45, 480, 76,
        COLOR_BACKGROUND
    );

    char distanceText[20];

    snprintf(
        distanceText,
        sizeof(distanceText),
        "%.1f",
        distanceYards
    );

    drawCenteredText(
        distanceText,
        240,
        83,
        9,
        COLOR_WHITE
    );
}

// ========================================
// Update Tracking Status
// ========================================

void updateTrackingStatus(ShotState state) {

    // Erase only the previous status
    tft.fillRect(
        0, 148, 480, 32,
        COLOR_BACKGROUND
    );

    switch (state) {

        case ShotState::IDLE:

            drawCenteredText(
                "READY TO TRACK",
                240, 164, 2,
                COLOR_LIGHTGRAY
            );

            break;

        case ShotState::TRACKING:

            drawCenteredText(
                "TRACKING ACTIVE",
                240, 164, 2,
                COLOR_GREEN
            );

            break;

        case ShotState::STOPPED:

            drawCenteredText(
                "SHOT COMPLETE",
                240, 164, 2,
                COLOR_YELLOW
            );

            break;
    }
}
// ========================================
// Display GPS Status
// ========================================

void updateGPSStatus(
    bool validFix,
    int satellites,
    float hdop
) {

    // Clear GPS information area
    tft.fillRect(
        0, 255, 480, 65,
        COLOR_BACKGROUND
    );

    // Separator
    tft.drawFastHLine(
        10, 258, 460, COLOR_GRAY
    );

    if (validFix) {

        tft.fillCircle(22, 286, 5, COLOR_GREEN);

        tft.setTextSize(2);
        tft.setTextColor(COLOR_GREEN);
        tft.setCursor(35, 279);
        tft.print("GPS FIX");

        tft.setTextColor(COLOR_WHITE);

        tft.setCursor(160, 279);
        tft.print("SATS: ");
        tft.print(satellites);

        tft.setCursor(310, 279);
        tft.print("HDOP: ");
        tft.print(hdop, 2);
    }
    else {

        drawCenteredText(
            "WAITING FOR GPS FIX",
            240,
            286,
            2,
            COLOR_YELLOW
        );
    }
}

// ========================================
// Display Unavailable Distance
// ========================================

void displayNoDistance() {

    tft.fillRect(
        0, 45, 480, 76,
        COLOR_BACKGROUND
    );

    drawCenteredText(
        "---",
        240,
        83,
        9,
        COLOR_LIGHTGRAY
    );
}
// ========================================
// Home recording control
// ========================================

void drawLogButton(FieldLog::State state, unsigned rows) {
    Button button = LOG_BUTTON;
    char label[24];
    using S = FieldLog::State;
    switch (state) {
        case S::Recording:
            snprintf(label,sizeof label,"STOP %u",rows);
            button.label = label;
            button.color = COLOR_RED;
            break;
        case S::Saved:
            snprintf(label,sizeof label,"SAVED %u",rows);
            button.label = label;
            button.color = COLOR_DARKGREEN;
            break;
        case S::Full: button.label = "FLASH FULL"; button.color = COLOR_RED; break;
        case S::Error: button.label = "LOG ERROR"; button.color = COLOR_RED; break;
        default: break;
    }
    drawButton(button);
}

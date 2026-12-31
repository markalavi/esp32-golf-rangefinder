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
    160, 252, 152, 56, "START LOG", COLOR_GRAY
};

const Button MAP_BUTTON = {
    10, 252, 142, 56,
    "HOLE MAP", COLOR_BLUE
};

const Button TRACK_SHOT_BUTTON = {
    320, 252, 150, 56,
    "TRACK SHOT", COLOR_DARKGREEN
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
// Draw Rangefinder Home Screen
// ========================================

void drawRangefinderScreen(
    const char* courseName,
    const GolfHole& hole
) {

    tft.fillScreen(COLOR_BACKGROUND);

    // Course name
    tft.setTextColor(COLOR_WHITE);
    tft.setTextSize(2);
    tft.setCursor(12, 12);
    tft.print(courseName);

    // Header separator
    tft.drawFastHLine(
        10, 40, 460, COLOR_GRAY
    );

    // Hole number
    tft.setTextColor(COLOR_GREEN);
    tft.setTextSize(3);
    tft.setCursor(15, 52);

    tft.print("HOLE ");

    if (hole.holeNumber < 10) {
        tft.print("0");
    }

    tft.print(hole.holeNumber);

    // Par
    tft.setTextColor(COLOR_WHITE);
    tft.setCursor(374, 52);
    tft.print("PAR ");
    tft.print(hole.par);

    // Yardage labels
    drawCenteredText(
        "FRONT", 77, 100, 2, COLOR_LIGHTGRAY
    );

    drawCenteredText(
        "CENTER", 240, 100, 2, COLOR_GREEN
    );

    drawCenteredText(
        "BACK", 403, 100, 2, COLOR_LIGHTGRAY
    );

    // Units
    drawCenteredText(
        "YARDS", 240, 192, 2, COLOR_LIGHTGRAY
    );

    // Lower separator
    tft.drawFastHLine(
        10, 210, 460, COLOR_GRAY
    );

    // Navigation button
    drawButton(MAP_BUTTON);
    drawButton(TRACK_SHOT_BUTTON);
}

// ========================================
// Update Green Yardages
// ========================================

void updateGreenDistances(
    const GreenDistances& distances
) {

    // Clear previous yardages
    tft.fillRect(
        0, 113, 480, 66,
        COLOR_BACKGROUND
    );

    char frontText[16];
    char centerText[16];
    char backText[16];

    snprintf(
        frontText,
        sizeof(frontText),
        "%.0f",
        distances.front
    );

    snprintf(
        centerText,
        sizeof(centerText),
        "%.0f",
        distances.center
    );

    snprintf(
        backText,
        sizeof(backText),
        "%.0f",
        distances.back
    );

    // Adapt text size for larger distances
    uint8_t frontSize =
        strlen(frontText) <= 3 ? 5 : 3;

    uint8_t centerSize =
        strlen(centerText) <= 3 ? 7 : 4;

    uint8_t backSize =
        strlen(backText) <= 3 ? 5 : 3;

    // Front yardage
    drawCenteredText(
        frontText,
        77, 145,
        frontSize,
        COLOR_WHITE
    );

    // Center yardage
    drawCenteredText(
        centerText,
        240, 145,
        centerSize,
        COLOR_GREEN
    );

    // Back yardage
    drawCenteredText(
        backText,
        403, 145,
        backSize,
        COLOR_WHITE
    );
}

// ========================================
// Display Unavailable Green Yardages
// ========================================

void displayNoGreenDistances() {

    tft.fillRect(
        0, 113, 480, 66,
        COLOR_BACKGROUND
    );

    drawCenteredText(
        "---", 77, 145, 5, COLOR_LIGHTGRAY
    );

    drawCenteredText(
        "---", 240, 145, 7, COLOR_LIGHTGRAY
    );

    drawCenteredText(
        "---", 403, 145, 5, COLOR_LIGHTGRAY
    );
}

// ========================================
// Update Home Screen GPS Information
// ========================================

void updateHomeGPS(
    bool simulationMode,
    bool validFix,
    int satellites,
    float hdop
) {

    // Clear status areas
    tft.fillRect(
        305, 0, 175, 38,
        COLOR_BACKGROUND
    );

    tft.fillRect(
        0, 215, 480, 30,
        COLOR_BACKGROUND
    );

    tft.setTextSize(2);

    if (simulationMode) {

        tft.setTextColor(COLOR_YELLOW);
        tft.setCursor(346, 12);
        tft.print("SIMULATION");

        drawCenteredText(
            "SIMULATED POSITION",
            240, 230, 2,
            COLOR_YELLOW
        );
    }
    else if (validFix) {

        // Green GPS indicator
        tft.fillCircle(
            363, 19, 5, COLOR_GREEN
        );

        tft.setTextColor(COLOR_GREEN);
        tft.setCursor(378, 12);
        tft.print("GPS FIX");

        // Satellite count
        tft.setTextColor(COLOR_LIGHTGRAY);
        tft.setCursor(15, 222);
        tft.print("SATS: ");
        tft.print(satellites);

        // HDOP
        tft.setCursor(310, 222);
        tft.print("HDOP: ");
        tft.print(hdop, 2);
    }
    else {

        tft.setTextColor(COLOR_YELLOW);
        tft.setCursor(342, 12);
        tft.print("SEARCHING");

        drawCenteredText(
            "WAITING FOR GPS FIX",
            240, 230, 2,
            COLOR_YELLOW
        );
    }
}
void updateHomeBattery(const Battery::Reading& reading) {
    using Battery::Level;
    const uint16_t color = reading.level == Level::Critical ? COLOR_RED :
                           reading.level == Level::Low ? COLOR_YELLOW :
                           reading.level == Level::Normal ? COLOR_GREEN : COLOR_LIGHTGRAY;
    tft.fillRect(163, 47, 193, 33, COLOR_BACKGROUND);
    tft.drawRect(169, 54, 34, 19, color);
    tft.fillRect(203, 59, 3, 9, color);
    tft.setTextSize(2);
    tft.setTextColor(color);
    tft.setCursor(215, 56);
    if (reading.level == Level::Unknown) {
        tft.print("BAT --");
        return;
    }
    const unsigned width = (reading.percent * 28 + 50) / 100;
    if (width) tft.fillRect(172, 57, width, 13, color);
    const unsigned cv = (reading.millivolts + 5) / 10;
    char label[20];
    snprintf(label, sizeof label, "%3u%% %u.%02uV", reading.percent, cv/100, cv%100);
    tft.print(label);
}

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

// The GPS fix indicator starts at x=305. This label is independent of fix status.
void updateNavigationBadge(Navigation::State status) {
    using S = Navigation::State;
    const char* label = "STATIC ?";
    uint16_t color = COLOR_YELLOW;
    if (status==S::Disabled) {
        label = "STATIC OFF";
        color = COLOR_GREEN;
    } else if (status==S::Enabled) {
        label = "STATIC ON";
    } else if (status==S::Checking) {
        label = "CHECKING";
        color = COLOR_LIGHTGRAY;
    }
    tft.fillRect(165, 4, 138, 32, COLOR_BACKGROUND);
    drawCenteredText(label,234,20,2,color);
}

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GPS.h>
#include <Adafruit_TSC2007.h>
#include <cmath>
#include <cstring>

#include "ShotTracker.h"
#include "GpsFilter.h"
#include "TouchInput.h"
#include "Display.h"
#include "MapDisplay.h"
#include "GolfCourse.h"
#include "courses/JonesCreek.h"

// ========================================
// Operating Mode
// ========================================

constexpr bool SIMULATION_MODE = true;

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
constexpr unsigned long STATUS_INTERVAL = 1000;

// ========================================
// Golf Course Configuration
// ========================================

constexpr GolfHole currentHole = JonesCreek::HOLE_8;

constexpr Coordinate SIM_START = currentHole.whiteTee;

constexpr double SIM_STEP_YARDS = 12.16;

// ========================================
// Hardware Objects
// ========================================

Adafruit_GPS GPS(&Wire);
Adafruit_TSC2007 touch;

// ========================================
// Application Objects
// ========================================

ShotTracker tracker;
FieldLog::Recorder logger;
Battery::Monitor battery;
bool batteryDirty = true;

void pollBattery() {
    if (!battery.poll(Wire, millis())) return;
    batteryDirty = true;
    const auto& r = battery.reading;
    if (r.level == Battery::Level::Unknown) {
        Serial.println("Battery gauge unavailable");
    } else {
        Serial.printf("Battery gauge: %u%% | %u mV\n", r.percent, r.millivolts);
    }
}

Coordinate currentPosition = {0.0, 0.0};

GreenDistances greenDistances = {
    0.0, 0.0, 0.0
};

Screen currentScreen = Screen::RANGEFINDER;

// ========================================
// GPS State
// ========================================

GpsFilter gpsFilter;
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

bool firstRender = true;
bool previousGPSValid = false;
bool distanceHidden = false;

long previousDistanceTenths = -1;

long previousFront = -1;
long previousCenter = -1;
long previousBack = -1;

ShotState previousState = ShotState::IDLE;

// ========================================
// Check GPS Validity
// ========================================

bool hasValidGPS() {

    if (SIMULATION_MODE) {
        return true;
    }

    return gpsFilter.valid(millis());
}

// ========================================
// Update All Distance Calculations
// ========================================

void updateCalculations() {

    if (!hasValidGPS()) {
        return;
    }

    // Calculate green yardages
    greenDistances = calculateGreenDistances(
        currentPosition,
        currentHole
    );

    // Update active shot measurement
    updateShot(tracker, currentPosition);
}

// ========================================
// Initialize GPS
// ========================================

void initializeGPS() {

    if (SIMULATION_MODE) {

        currentPosition = SIM_START;

        updateCalculations();

        Serial.println("Simulation mode enabled.");

        return;
    }

    GPS.begin(GPS_ADDRESS);

    GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);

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

    bool isGGA =
        strncmp(sentence, "$GNGGA,", 7) == 0 ||
        strncmp(sentence, "$GPGGA,", 7) == 0;

    // Empty GGA fields can otherwise retain values from the previous fix.
    bool complete = isGGA;
    const char* field = sentence;
    for (int i = 1; complete && i <= 8; ++i) {
        field = strchr(field, ',');
        if (!field) {
            complete = false;
            break;
        }
        ++field;
        complete = *field && *field != ',' && *field != '*';
    }

    if (!GPS.parse(sentence) || !isGGA) return;

    const uint32_t utcMs = ((GPS.hour * 60u + GPS.minute) * 60u +
                             GPS.seconds) * 1000u + GPS.milliseconds;
    const GpsSample sample{
        {GPS.latitude_fixed / 1e7, GPS.longitude_fixed / 1e7},
        complete && GPS.fixquality > 0, GPS.satellites, GPS.HDOP, utcMs
    };
    const uint32_t now = millis();
    const auto result = gpsFilter.push(sample, now);
    const bool accepted = result == GpsFilter::Result::Accepted;
    if (accepted) {
        currentPosition = gpsFilter.position();
        updateCalculations();
    }
    logger.append(now, {"gps",FieldLog::resultName(result),&sample,
                         accepted ? &currentPosition : nullptr,battery.reading});
}

void serviceLog() {
    const uint32_t now = millis();
    if (SIMULATION_MODE && logger.due(now,1000)) {
        logger.append(now, {"sim","simulated",nullptr,&currentPosition,battery.reading});
    } else if (!SIMULATION_MODE && logger.due(now,2500)) {
        logger.append(now, {"gps","no_data",nullptr,nullptr,battery.reading});
    }
    FieldLog::serviceUsb(logger);
}

// ========================================
// Change Application Screen
// ========================================

void changeScreen(Screen newScreen) {

    currentScreen = newScreen;

    firstRender = true;

    distanceHidden = false;

    switch (currentScreen) {

        case Screen::HOLE_MAP:
            HoleMap::open(SIMULATION_MODE);
            break;

        case Screen::RANGEFINDER:

            drawRangefinderScreen(
                JonesCreek::COURSE_NAME,
                currentHole
            );

            break;

        case Screen::SHOT_TRACKER:

            drawShotTrackerScreen(
                SIMULATION_MODE
            );

            break;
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
// Handle Home Screen Input
// ========================================

void handleRangefinderInput(TouchPoint point) {

    if (buttonPressed(point, LOG_BUTTON)) {
        if (logger.active()) logger.stop();
        else logger.start(millis());
    } else if (buttonPressed(point, MAP_BUTTON)) {
        changeScreen(Screen::HOLE_MAP);
    } else if (buttonPressed(point, TRACK_SHOT_BUTTON)) {

        changeScreen(Screen::SHOT_TRACKER);

        Serial.println("Opening shot tracker.");
    }
}

// ========================================
// Handle Shot Tracker Input
// ========================================

void handleShotTrackerInput(TouchPoint point) {

    // BACK
    if (buttonPressed(point, BACK_BUTTON)) {

        changeScreen(Screen::RANGEFINDER);

        Serial.println("Returning to rangefinder.");
    }

    // MARK
    else if (buttonPressed(point, MARK_BUTTON)) {

        if (hasValidGPS()) {

            markShot(tracker, currentPosition);

            Serial.println("Shot marked.");
        }
        else {

            Serial.println("GPS unavailable.");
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
    }

    // CLEAR
    else if (buttonPressed(point, CLEAR_BUTTON)) {

        clearShot(tracker);

        Serial.println("Shot cleared.");
    }

    // SIMULATED MOVEMENT
    else if (SIMULATION_MODE &&
             buttonPressed(point, MOVE_BUTTON)) {

        currentPosition = HoleMap::advance(
            currentPosition, currentHole.green.center, SIM_STEP_YARDS);

        updateCalculations();

        Serial.println("Simulated movement toward center.");
    }

    // RESET SIMULATED GPS
    else if (SIMULATION_MODE &&
             buttonPressed(point, RESET_BUTTON)) {

        currentPosition = SIM_START;

        updateCalculations();

        Serial.println("Simulated GPS reset.");
    }
}

// ========================================
// Route Input Based on Current Screen
// ========================================

void handleButtonPress(TouchPoint point) {

    switch (currentScreen) {

        case Screen::RANGEFINDER:

            handleRangefinderInput(point);
            break;

        case Screen::HOLE_MAP:
            if (point.y < HoleMap::top && point.x < 83)
                changeScreen(Screen::RANGEFINDER);
            else
                HoleMap::press(point.x, point.y);

            break;

        case Screen::SHOT_TRACKER:

            handleShotTrackerInput(point);

            break;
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

    if (currentTime - previousTouchTime <
        TOUCH_INTERVAL) {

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
        } else if (currentScreen == Screen::HOLE_MAP) {
            TouchPoint point = calibrateTouch(rawX, rawY);
            HoleMap::move(point.x, point.y);
        }
    }
    else {

        if (touchActive && currentTime - lastContactTime >=
            (currentScreen == Screen::HOLE_MAP ? 120UL : RELEASE_TIME)) {
            if (currentScreen == Screen::HOLE_MAP) HoleMap::release();

            touchActive = false;
        }
    }
}

// ========================================
// Refresh Rangefinder Screen
// ========================================

void refreshRangefinder() {
    static FieldLog::State shown = FieldLog::State::Idle;
    static unsigned count = 0;
    static uint32_t savedAt = 0;
    if (logger.state == FieldLog::State::Saved && shown != logger.state)
        savedAt = millis();
    if (logger.state == FieldLog::State::Saved && millis() - savedAt >= 3000)
        logger.state = FieldLog::State::Idle;
    if (firstRender || shown != logger.state || count != logger.rows) {
        shown = logger.state;
        count = logger.rows;
        drawLogButton(shown,count);
    }

    if (firstRender || batteryDirty) {
        updateHomeBattery(battery.reading);
        batteryDirty = false;
    }

    bool gpsValid = hasValidGPS();

    unsigned long currentTime = millis();

    if (gpsValid) {

        long front = std::lround(greenDistances.front);
        long center = std::lround(greenDistances.center);
        long back = std::lround(greenDistances.back);

        if (firstRender ||
            distanceHidden ||
            front != previousFront ||
            center != previousCenter ||
            back != previousBack) {

            updateGreenDistances(greenDistances);

            previousFront = front;
            previousCenter = center;
            previousBack = back;

            distanceHidden = false;
        }
    }
    else {

        if (firstRender || !distanceHidden) {

            displayNoGreenDistances();

            distanceHidden = true;
        }
    }

    // Update GPS information
    if (firstRender ||
        gpsValid != previousGPSValid ||
        (!SIMULATION_MODE &&
         currentTime - previousStatusTime >=
         STATUS_INTERVAL)) {

        previousStatusTime = currentTime;

        updateHomeGPS(
            SIMULATION_MODE,
            gpsValid,
            GPS.satellites,
            GPS.HDOP
        );

        previousGPSValid = gpsValid;
    }
}

// ========================================
// Refresh Shot Tracker Screen
// ========================================

void refreshShotTracker() {

    unsigned long currentTime = millis();

    bool gpsValid = hasValidGPS();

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
            currentDistanceTenths !=
            previousDistanceTenths) {

            updateDistance(tracker.distanceYards);

            previousDistanceTenths =
                currentDistanceTenths;

            distanceHidden = false;
        }
    }

    // Update tracking state
    if (firstRender ||
        tracker.state != previousState) {

        updateTrackingStatus(tracker.state);

        previousState = tracker.state;
    }

    // Update GPS information
    if (!SIMULATION_MODE &&
        (firstRender ||
         gpsValid != previousGPSValid ||
         currentTime - previousStatusTime >=
         STATUS_INTERVAL)) {

        previousStatusTime = currentTime;

        updateGPSStatus(
            gpsValid,
            GPS.satellites,
            GPS.HDOP
        );

        previousGPSValid = gpsValid;
    }
}

// ========================================
// Refresh Current Screen
// ========================================

void refreshDisplay() {

    switch (currentScreen) {

        case Screen::RANGEFINDER:

            refreshRangefinder();
            break;

        case Screen::HOLE_MAP:
            HoleMap::render(currentHole, currentPosition, hasValidGPS());

            break;

        case Screen::SHOT_TRACKER:

            refreshShotTracker();

            break;
    }

    firstRender = false;
}

// ========================================
// Serial Diagnostics
// ========================================

void printGPSDiagnostics() {

    static unsigned long previousPrintTime = 0;

    unsigned long currentTime = millis();

    if (currentTime - previousPrintTime < 1000) {
        return;
    }

    previousPrintTime = currentTime;

    if (hasValidGPS()) {

        Serial.print("Front: ");
        Serial.print(greenDistances.front, 1);

        Serial.print(" | Center: ");
        Serial.print(greenDistances.center, 1);

        Serial.print(" | Back: ");
        Serial.print(greenDistances.back, 1);

        Serial.print(" | Shot: ");
        Serial.print(tracker.distanceYards, 1);

        Serial.println(" yd");
    }
    else {

        Serial.println("Waiting for GPS fix...");
    }
}

// ========================================
// Initialize Touchscreen
// ========================================

bool initializeTouchscreen() {

    constexpr int MAX_ATTEMPTS = 5;

    for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {

        Serial.print("Touchscreen attempt: ");
        Serial.println(attempt);

        // Check whether controller acknowledges its address
        Wire.beginTransmission(TOUCH_ADDRESS);
        byte error = Wire.endTransmission();

        if (error == 0) {

            Serial.println("TSC2007 detected at 0x48");

            if (touch.begin(TOUCH_ADDRESS, &Wire)) {

                Serial.println("Touchscreen initialized successfully.");

                return true;
            }
        }
        else {

            Serial.print("Touchscreen I2C error: ");
            Serial.println(error);
        }

        delay(200);
    }

    Serial.println("ERROR: Touchscreen initialization failed.");

    return false;
}

// ========================================
// I2C Bus Diagnostics
// ========================================

void scanI2C() {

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

    // Initialize GPS
    initializeGPS();

    // Configure I2C clock speed
    Wire.setClock(100000);

    delay(500);

    // Run hardware diagnostics
    scanI2C();

    // Initialize touchscreen with retries
    touchReady = initializeTouchscreen();

    pollBattery();

    // Open rangefinder home screen
    changeScreen(Screen::RANGEFINDER);

    refreshDisplay();

    Serial.println("Golf Rangefinder initialized.");
}

// ========================================
// Main Program Loop
// ========================================

void loop() {

    readGPS();

    processTouch();
    pollBattery();
    serviceLog();

    refreshDisplay();

    printGPSDiagnostics();
}
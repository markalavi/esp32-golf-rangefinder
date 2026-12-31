#include "LoopTiming.h"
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

// Periodic debug text is best effort. Keep USB command responses separate.
void debugLine(const char* line) {
    LoopTiming::diagnostic(Serial, logger.active(), line, strlen(line));
}

void pollBattery() {
    if (!battery.poll(Wire, millis())) return;
    batteryDirty = true;
    const auto& r = battery.reading;
    if (logger.active()) return;
    if (r.level == Battery::Level::Unknown) {
        debugLine("Battery gauge unavailable\n");
    } else {
        char text[64];
        snprintf(text,sizeof text,"Battery gauge: %u%% | %u mV\n",r.percent,r.millivolts);
        debugLine(text);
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

        debugLine("Simulation mode enabled.\n");

        return;
    }

    GPS.begin(GPS_ADDRESS);

    GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);

    GPS.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);

    debugLine("GPS initialization requested.\n");
}

// ========================================
// Read GPS Data
// ========================================

// Auto-query on USB connection. Only explicit commands can change the threshold.
// PMTK447 reads the navigation speed threshold. It does not change it.
namespace NavProbe {
bool connected = false, sent = false, waiting = false;
uint32_t since = 0;
bool verifying = false;

bool transmit(const char* packet) {
    const size_t length = strlen(packet);
    Wire.beginTransmission(GPS_ADDRESS);
    const size_t bytes = Wire.write(reinterpret_cast<const uint8_t*>(packet),length);
    const auto result = Wire.endTransmission();
    return result == 0 && bytes == length;
}

bool handle(const char* command) {
    const bool disable = !strcmp(command,"!NAV0");
    const bool restore = !strcmp(command,"!NAV1");
    if (!disable && !restore && strcmp(command,"!NAV?")) return false;
    if (SIMULATION_MODE || logger.active() || verifying) {
        Serial.println("NAV: unavailable or busy");
        return true;
    }
    connected = true;
    sent = false;
    waiting = false;
    since = millis();
    if (disable || restore) {
        const char* packet = disable ? "$PMTK386,0.0*3D\r\n" : "$PMTK386,1.0*3C\r\n";
        verifying = true;
        Serial.println(transmit(packet) ? "NAV: sent PMTK386, checking value" :
                                          "NAV: I2C write failed, checking value");
    } else {
        since -= 2000;
    }
    return true;
}

void poll() {
    if (logger.active()) { waiting = verifying = false; return; }
    if (!Serial) { connected = sent = waiting = verifying = false; return; }
    const uint32_t now = millis();
    if (!connected) { connected = true; since = now; }
    if (!sent && now-since >= 2000) {
        sent = true;
        verifying = false;
        if (!transmit("$PMTK447*35\r\n")) {
            debugLine("NAV: I2C query failed\n");
            return;
        }
        since = now;
        waiting = true;
        debugLine("NAV: sent PMTK447 query\n");
    }
    if (waiting && now-since >= 5000) {
        waiting = false;
        debugLine("NAV: no verified reply; threshold unknown\n");
    }
}

void inspect(const char* line) {
    if ((!waiting && !verifying) || logger.active()) return;
    const bool answer = waiting && strncmp(line,"$PMTK527,",9)==0;
    const bool ack = strncmp(line,"$PMTK001,447,",13)==0 ||
                     strncmp(line,"$PMTK001,386,",13)==0;
    if (!answer && !ack) return;
    const char* star = strchr(line,'*');
    if (!star || star-line>42 || strlen(star)<3) return;
    unsigned sum = 0;
    for (const char* p=line+1;p<star;++p) sum ^= static_cast<unsigned char>(*p);
    char expected[4];
    snprintf(expected,sizeof expected,"%02X",sum);
    if (strncmp(star+1,expected,2)!=0) return;
    char text[60];
    snprintf(text,sizeof text,"NAV: %.*s\n",int(star-line+3),line);
    Serial.print(text);
    if (answer) waiting = false;
}
}

void readGPS() {

    if (SIMULATION_MODE) {
        return;
    }

    NavProbe::poll();
    GPS.read();

    if (!GPS.newNMEAreceived()) {
        return;
    }

    char* sentence = GPS.lastNMEA();
    NavProbe::inspect(sentence);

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
    const uint32_t logStart = millis();
    logger.append(now, {"gps",FieldLog::resultName(result),&sample,
                         accepted ? &currentPosition : nullptr,battery.reading});
    if (logger.active()) LoopTiming::Peaks::observe(LoopTiming::peaks.storage,logStart,millis());
}

void serviceLog() {
    const uint32_t now = millis();
    if (SIMULATION_MODE && logger.due(now,1000)) {
        logger.append(now, {"sim","simulated",nullptr,&currentPosition,battery.reading});
    } else if (!SIMULATION_MODE && logger.due(now,2500)) {
        logger.append(now, {"gps","no_data",nullptr,nullptr,battery.reading});
    }
    if (logger.active()) LoopTiming::Peaks::observe(LoopTiming::peaks.storage,now,millis());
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
        else {
            logger.start(millis());
            if (logger.active()) LoopTiming::peaks = {};
        }
    } else if (buttonPressed(point, MAP_BUTTON)) {
        changeScreen(Screen::HOLE_MAP);
    } else if (buttonPressed(point, TRACK_SHOT_BUTTON)) {

        changeScreen(Screen::SHOT_TRACKER);

        debugLine("Opening shot tracker.\n");
    }
}

// ========================================
// Handle Shot Tracker Input
// ========================================

void handleShotTrackerInput(TouchPoint point) {

    // BACK
    if (buttonPressed(point, BACK_BUTTON)) {

        changeScreen(Screen::RANGEFINDER);

        debugLine("Returning to rangefinder.\n");
    }

    // MARK
    else if (buttonPressed(point, MARK_BUTTON)) {

        if (hasValidGPS()) {

            markShot(tracker, currentPosition);

            debugLine("Shot marked.\n");
        }
        else {

            debugLine("GPS unavailable.\n");
        }
    }

    // STOP
    else if (buttonPressed(point, STOP_BUTTON)) {

        if (tracker.state == ShotState::TRACKING &&
            hasValidGPS()) {

            updateShot(tracker, currentPosition);

            stopShot(tracker);

            debugLine("Shot stopped.\n");
        }
    }

    // CLEAR
    else if (buttonPressed(point, CLEAR_BUTTON)) {

        clearShot(tracker);

        debugLine("Shot cleared.\n");
    }

    // SIMULATED MOVEMENT
    else if (SIMULATION_MODE &&
             buttonPressed(point, MOVE_BUTTON)) {

        currentPosition = HoleMap::advance(
            currentPosition, currentHole.green.center, SIM_STEP_YARDS);

        updateCalculations();

        debugLine("Simulated movement toward center.\n");
    }

    // RESET SIMULATED GPS
    else if (SIMULATION_MODE &&
             buttonPressed(point, RESET_BUTTON)) {

        currentPosition = SIM_START;

        updateCalculations();

        debugLine("Simulated GPS reset.\n");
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
    static uint32_t previousPrintTime = 0;
    const uint32_t now = millis();
    if (logger.active() || now - previousPrintTime < 1000) return;
    previousPrintTime = now;
    if (!hasValidGPS()) {
        debugLine("Waiting for GPS fix...\n");
        return;
    }
    char text[112];
    snprintf(text, sizeof text, "Front: %.1f | Center: %.1f | Back: %.1f | Shot: %.1f yd\n",
             greenDistances.front,greenDistances.center,greenDistances.back,tracker.distanceYards);
    debugLine(text);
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
    // Skip the start/stop iterations so opening or closing a file cannot
    // masquerade as a stall during sampling. GPS includes its row append.
    const bool measuring = logger.active();
    const uint32_t start = millis();
    readGPS();
    const uint32_t afterGps = millis();
    processTouch();
    const uint32_t afterTouch = millis();
    pollBattery();
    const uint32_t afterBattery = millis();
    serviceLog();
    const uint32_t afterLog = millis();
    FieldLog::serviceUsb(logger, NavProbe::handle);
    const uint32_t afterUsb = millis();
    refreshDisplay();
    const uint32_t afterDisplay = millis();
    printGPSDiagnostics();
    const uint32_t end = millis();
    if (measuring && logger.active()) {
        auto& p = LoopTiming::peaks;
        p.observe(p.gps,start,afterGps);
        p.observe(p.touch,afterGps,afterTouch);
        p.observe(p.battery,afterTouch,afterBattery);
        p.observe(p.usb,afterLog,afterUsb);
        p.observe(p.display,afterUsb,afterDisplay);
        p.observe(p.diagnostics,afterDisplay,end);
        p.complete(start,end);
    }
}

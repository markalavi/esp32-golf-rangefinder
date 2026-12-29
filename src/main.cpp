#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GPS.h>

// ========================================
// GPS Object
// ========================================

Adafruit_GPS GPS(&Wire);

// ========================================
// LED Timing Variables
// ========================================

unsigned long previousTime = 0;
const unsigned long interval = 2000;

bool ledState = false;

// ========================================
// GPS Display Timing Variables
// ========================================

unsigned long previousDisplayTime = 0;
const unsigned long displayInterval = 1000;

// Track successful GPS messages
unsigned long lastGPSUpdate = 0;
bool receivedGPSData = false;

// ========================================
// Read and Parse GPS Data
// ========================================

void readGPS() {

    // Read incoming GPS characters
    GPS.read();

    // Check if a complete NMEA message has arrived
    if (GPS.newNMEAreceived()) {

        // Parse the message and check for success
        if (GPS.parse(GPS.lastNMEA())) {

            lastGPSUpdate = millis();
            receivedGPSData = true;

        }
    }
}

// ========================================
// Display GPS Information
// ========================================

void displayGPS() {

    Serial.println("================================");
    Serial.println("        GOLF RANGEFINDER");
    Serial.println("================================");

    // Check whether GPS data is still arriving
    if (!receivedGPSData || millis() - lastGPSUpdate > 3500) {

        Serial.println("Waiting for GPS data...");

    }
    else if (GPS.fix) {

        // Convert knots to miles per hour
        float speedMPH = GPS.speed * 1.15078f;

        Serial.println("GPS Fix: VALID");

        Serial.print("Latitude: ");
        Serial.println(GPS.latitudeDegrees, 6);

        Serial.print("Longitude: ");
        Serial.println(GPS.longitudeDegrees, 6);

        Serial.print("Satellites: ");
        Serial.println(GPS.satellites);

        Serial.print("Altitude: ");
        Serial.print(GPS.altitude, 1);
        Serial.println(" m");

        Serial.print("HDOP: ");
        Serial.println(GPS.HDOP, 2);

        Serial.print("Speed: ");
        Serial.print(speedMPH, 2);
        Serial.println(" mph");

    }
    else {

        Serial.println("GPS Fix: INVALID");
        Serial.println("Searching for satellites...");

        Serial.print("Satellites: ");
        Serial.println(GPS.satellites);

    }

    Serial.println("================================");
    Serial.println();
}

// ========================================
// Initial Setup
// ========================================

void setup() {

    // Initialize serial communication
    Serial.begin(115200);

    // Initialize onboard LED
    pinMode(LED_BUILTIN, OUTPUT);

    // Initialize I2C
    Wire.begin();

    // Initialize GPS receiver
    GPS.begin(0x10);

    // Request only RMC and GGA messages
    GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);

    // Set GPS update frequency to 1 Hz
    GPS.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);

    Serial.println("Golf Rangefinder Initialized");
}

// ========================================
// Main Program Loop
// ========================================

void loop() {

    unsigned long currentTime = millis();

    // Task 1: Continuously read GPS data
    readGPS();

    // Task 2: Toggle LED every 2 seconds
    if (currentTime - previousTime >= interval) {

        previousTime = currentTime;

        ledState = !ledState;

        digitalWrite(LED_BUILTIN, ledState);
    }

    // Task 3: Display GPS information every second
    if (currentTime - previousDisplayTime >= displayInterval) {

        previousDisplayTime = currentTime;

        displayGPS();
    }
}
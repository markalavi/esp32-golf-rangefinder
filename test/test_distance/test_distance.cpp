#include <iostream>
#include <cassert>
#include <cmath>
#include "Distance.h"

// ========================================
// Testing Constants
// ========================================

constexpr double DISTANCE_TOLERANCE = 0.01;
constexpr double RADIAN_TOLERANCE = 1e-10;

// ========================================
// Test 1: Identical Coordinates
// ========================================

void testIdenticalCoordinates() {

    const double distance = calculateDistance(
        33.550000, -82.100000,
        33.550000, -82.100000
    );

    assert(std::abs(distance) < DISTANCE_TOLERANCE);

    std::cout << "Test 1 Passed: Identical coordinates"
              << std::endl;
}

// ========================================
// Test 2: Northward Distance
// ========================================

void testNorthDistance() {

    const double distance = calculateDistance(
        33.550000, -82.100000,
        33.551000, -82.100000
    );

    constexpr double expDistance = 121.60;
    const double distanceDiff = expDistance - distance;

    assert(std::abs(distanceDiff) < DISTANCE_TOLERANCE);

    std::cout << "Test 2 Passed: North distance"
              << std::endl;
}

// ========================================
// Test 3: Double Northward Distance
// ========================================

void testDoubleNorthDistance() {

    const double distance = calculateDistance(
        33.550000, -82.100000,
        33.552000, -82.100000
    );

    constexpr double expDistance = 243.21;
    const double distanceDiff = expDistance - distance;

    assert(std::abs(distanceDiff) < DISTANCE_TOLERANCE);

    std::cout << "Test 3 Passed: Double north distance"
              << std::endl;
}

// ========================================
// Test 4: Eastward Distance at Equator
// ========================================

void testEastDistanceEquator() {

    const double distance = calculateDistance(
        0.000000, 0.000000,
        0.000000, 0.001000
    );

    constexpr double expDistance = 121.60;
    const double distanceDiff = expDistance - distance;

    assert(std::abs(distanceDiff) < DISTANCE_TOLERANCE);

    std::cout << "Test 4 Passed: East distance at equator"
              << std::endl;
}

// ========================================
// Test 5: Eastward Distance at 60 Degrees
// ========================================

void testEastDistanceHighLatitude() {

    const double distance = calculateDistance(
        60.000000, 0.000000,
        60.000000, 0.001000
    );

    constexpr double expDistance = 60.80;
    const double distanceDiff = expDistance - distance;

    assert(std::abs(distanceDiff) < DISTANCE_TOLERANCE);

    std::cout << "Test 5 Passed: East distance at high latitude"
              << std::endl;
}

// ========================================
// Test 6: Distance Symmetry
// ========================================

void testDistanceSymmetry() {

    // Calculate distance from A to B
    const double distanceAB = calculateDistance(
        33.550000, -82.100000,
        33.552000, -82.103000
    );

    // Calculate distance from B to A
    const double distanceBA = calculateDistance(
        33.552000, -82.103000,
        33.550000, -82.100000
    );

    const double distanceDiff = distanceAB - distanceBA;

    assert(std::abs(distanceDiff) < DISTANCE_TOLERANCE);

    std::cout << "Test 6 Passed: Distance symmetry"
              << std::endl;
}

// ========================================
// Test 7: Degrees to Radians Conversion
// ========================================

void testDegreesToRadians() {

    const double radians = degreesToRadians(180.0);

    constexpr double expectedRadians = 3.141592653589793;
    const double radianDiff = expectedRadians - radians;

    assert(std::abs(radianDiff) < RADIAN_TOLERANCE);

    std::cout << "Test 7 Passed: Degrees to radians"
              << std::endl;
}

// ========================================
// Main Test Runner
// ========================================

int main() {

    std::cout << "========================================"
              << std::endl;
    std::cout << "    GOLF RANGEFINDER UNIT TESTS"
              << std::endl;
    std::cout << "========================================"
              << std::endl;

    testIdenticalCoordinates();
    testNorthDistance();
    testDoubleNorthDistance();
    testEastDistanceEquator();
    testEastDistanceHighLatitude();
    testDistanceSymmetry();
    testDegreesToRadians();

    std::cout << "========================================"
              << std::endl;
    std::cout << "All 7 tests passed!" << std::endl;
    std::cout << "========================================"
              << std::endl;

    return 0;
}
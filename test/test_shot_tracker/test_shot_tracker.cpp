#include <iostream>
#include <cassert>
#include <cmath>
#include "ShotTracker.h"

// ========================================
// Testing Constants
// ========================================

constexpr double DISTANCE_TOLERANCE = 0.01;

// Simulated GPS coordinates
constexpr Coordinate START = {33.550000, -82.100000};
constexpr Coordinate MIDPOINT = {33.551000, -82.100000};
constexpr Coordinate END = {33.552000, -82.100000};

// ========================================
// Test 1: Initialization
// ========================================

void testInitialization() {

    ShotTracker tracker;

    assert(tracker.state == ShotState::IDLE);
    assert(tracker.distanceYards == 0.0);
    assert(tracker.startPosition.latitude == 0.0);
    assert(tracker.startPosition.longitude == 0.0);

    std::cout << "Test 1 Passed: Initialization"
              << std::endl;
}

// ========================================
// Test 2: Mark Shot
// ========================================

void testMarkShot() {

    ShotTracker tracker;

    markShot(tracker, START);

    assert(tracker.state == ShotState::TRACKING);
    assert(tracker.startPosition.latitude == START.latitude);
    assert(tracker.startPosition.longitude == START.longitude);
    assert(tracker.distanceYards == 0.0);

    std::cout << "Test 2 Passed: Mark shot"
              << std::endl;
}

// ========================================
// Test 3: Update Shot Distance
// ========================================

void testUpdateShot() {

    ShotTracker tracker;

    markShot(tracker, START);

    updateShot(tracker, MIDPOINT);

    constexpr double expectedMidpoint = 121.60;

    assert(std::abs(tracker.distanceYards - expectedMidpoint)
           < DISTANCE_TOLERANCE);

    updateShot(tracker, END);

    constexpr double expectedDistance = 243.21;

    assert(std::abs(tracker.distanceYards - expectedDistance)
           < DISTANCE_TOLERANCE);

    // Verify that the starting position is preserved
    assert(tracker.startPosition.latitude == START.latitude);
    assert(tracker.startPosition.longitude == START.longitude);

    assert(tracker.state == ShotState::TRACKING);

    std::cout << "Test 3 Passed: Update shot distance"
              << std::endl;
}

// ========================================
// Test 4: Stop Shot
// ========================================

void testStopShot() {

    ShotTracker tracker;

    markShot(tracker, START);
    updateShot(tracker, END);

    const double distanceBeforeStop = tracker.distanceYards;

    stopShot(tracker);

    assert(tracker.state == ShotState::STOPPED);
    assert(tracker.distanceYards == distanceBeforeStop);
    assert(tracker.startPosition.latitude == START.latitude);
    assert(tracker.startPosition.longitude == START.longitude);

    std::cout << "Test 4 Passed: Stop shot"
              << std::endl;
}

// ========================================
// Test 5: Frozen Distance After Stopping
// ========================================

void testFrozenDistance() {

    ShotTracker tracker;

    markShot(tracker, START);
    updateShot(tracker, MIDPOINT);
    stopShot(tracker);

    const double frozenDistance = tracker.distanceYards;

    // Simulate continued movement after stopping
    updateShot(tracker, END);

    assert(tracker.distanceYards == frozenDistance);
    assert(tracker.state == ShotState::STOPPED);

    std::cout << "Test 5 Passed: Frozen distance"
              << std::endl;
}

// ========================================
// Test 6: Clear Shot
// ========================================

void testClearShot() {

    ShotTracker tracker;

    markShot(tracker, START);
    updateShot(tracker, END);
    stopShot(tracker);

    clearShot(tracker);

    assert(tracker.state == ShotState::IDLE);
    assert(tracker.distanceYards == 0.0);
    assert(tracker.startPosition.latitude == 0.0);
    assert(tracker.startPosition.longitude == 0.0);

    // Also verify clearing during active tracking
    markShot(tracker, START);
    updateShot(tracker, MIDPOINT);
    clearShot(tracker);

    assert(tracker.state == ShotState::IDLE);
    assert(tracker.distanceYards == 0.0);
    assert(tracker.startPosition.latitude == 0.0);
    assert(tracker.startPosition.longitude == 0.0);

    std::cout << "Test 6 Passed: Clear shot"
              << std::endl;
}

// ========================================
// Test 7: Update While Idle
// ========================================

void testUpdateWhileIdle() {

    ShotTracker tracker;

    // Attempt to update without marking a shot
    updateShot(tracker, END);

    assert(tracker.state == ShotState::IDLE);
    assert(tracker.distanceYards == 0.0);
    assert(tracker.startPosition.latitude == 0.0);
    assert(tracker.startPosition.longitude == 0.0);

    std::cout << "Test 7 Passed: Update while idle"
              << std::endl;
}

// ========================================
// Test 8: Stop While Idle
// ========================================

void testStopWhileIdle() {

    ShotTracker tracker;

    // Attempt to stop a nonexistent measurement
    stopShot(tracker);

    assert(tracker.state == ShotState::IDLE);
    assert(tracker.distanceYards == 0.0);

    std::cout << "Test 8 Passed: Stop while idle"
              << std::endl;
}

// ========================================
// Test 9: Start a New Shot
// ========================================

void testNewShot() {

    ShotTracker tracker;

    // Complete first shot
    markShot(tracker, START);
    updateShot(tracker, END);
    stopShot(tracker);

    assert(tracker.state == ShotState::STOPPED);
    assert(tracker.distanceYards > 0.0);

    // Begin second shot
    markShot(tracker, END);

    assert(tracker.state == ShotState::TRACKING);
    assert(tracker.distanceYards == 0.0);
    assert(tracker.startPosition.latitude == END.latitude);
    assert(tracker.startPosition.longitude == END.longitude);

    // Verify measurement from the new starting position
    updateShot(tracker, MIDPOINT);

    constexpr double expectedDistance = 121.60;

    assert(std::abs(tracker.distanceYards - expectedDistance)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 9 Passed: Start a new shot"
              << std::endl;
}

// ========================================
// Main Test Runner
// ========================================

int main() {

    std::cout << "========================================"
              << std::endl;
    std::cout << "       SHOT TRACKER UNIT TESTS"
              << std::endl;
    std::cout << "========================================"
              << std::endl;

    testInitialization();
    testMarkShot();
    testUpdateShot();
    testStopShot();
    testFrozenDistance();
    testClearShot();
    testUpdateWhileIdle();
    testStopWhileIdle();
    testNewShot();

    std::cout << "========================================"
              << std::endl;
    std::cout << "All 9 shot tracker tests passed!"
              << std::endl;
    std::cout << "========================================"
              << std::endl;

    return 0;
}
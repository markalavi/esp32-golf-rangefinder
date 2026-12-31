#include <iostream>
#include <cassert>
#include <cmath>

#include "GolfCourse.h"
#include "courses/JonesCreek.h"

// ========================================
// Testing Constants
// ========================================

constexpr double DISTANCE_TOLERANCE = 0.01;

constexpr GolfHole hole = JonesCreek::HOLE_8;
static_assert(JonesCreek::findGreen(0) == nullptr);
static_assert(JonesCreek::findGreen(19) == nullptr);
static_assert(JonesCreek::findGreen(8)->par == 5);

// ========================================
// Test 1: Distance to Front
// ========================================

void testFrontDistance() {

    const GreenDistances distances =
        calculateGreenDistances(hole.whiteTee, hole);

    constexpr double expectedDistance = 472.67;

    assert(std::abs(distances.front - expectedDistance)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 1 Passed: Front distance"
              << std::endl;
}

// ========================================
// Test 2: Distance to Center
// ========================================

void testCenterDistance() {

    const GreenDistances distances =
        calculateGreenDistances(hole.whiteTee, hole);

    constexpr double expectedDistance = 486.59;

    assert(std::abs(distances.center - expectedDistance)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 2 Passed: Center distance"
              << std::endl;
}

// ========================================
// Test 3: Distance to Back
// ========================================

void testBackDistance() {

    const GreenDistances distances =
        calculateGreenDistances(hole.whiteTee, hole);

    constexpr double expectedDistance = 502.09;

    assert(std::abs(distances.back - expectedDistance)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 3 Passed: Back distance"
              << std::endl;
}

// ========================================
// Test 4: Standing at Front
// ========================================

void testAtFront() {

    const GreenDistances distances =
        calculateGreenDistances(hole.green.front, hole);

    assert(std::abs(distances.front)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 4 Passed: Standing at front"
              << std::endl;
}

// ========================================
// Test 5: Standing at Center
// ========================================

void testAtCenter() {

    const GreenDistances distances =
        calculateGreenDistances(hole.green.center, hole);

    assert(std::abs(distances.center)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 5 Passed: Standing at center"
              << std::endl;
}

// ========================================
// Test 6: Standing at Back
// ========================================

void testAtBack() {

    const GreenDistances distances =
        calculateGreenDistances(hole.green.back, hole);

    assert(std::abs(distances.back)
           < DISTANCE_TOLERANCE);

    std::cout << "Test 6 Passed: Standing at back"
              << std::endl;
}

// ========================================
// Test 7: Distance Ordering
// ========================================

void testDistanceOrdering() {

    const GreenDistances distances =
        calculateGreenDistances(hole.whiteTee, hole);

    assert(distances.front < distances.center);
    assert(distances.center < distances.back);

    std::cout << "Test 7 Passed: Distance ordering"
              << std::endl;
}

// ========================================
// Main Test Runner
// ========================================

int main() {

    std::cout << "========================================"
              << std::endl;
    std::cout << "        GOLF COURSE UNIT TESTS"
              << std::endl;
    std::cout << "========================================"
              << std::endl;

    testFrontDistance();
    testCenterDistance();
    testBackDistance();
    testAtFront();
    testAtCenter();
    testAtBack();
    testDistanceOrdering();

    std::cout << "========================================"
              << std::endl;
    std::cout << "All 7 golf course tests passed!"
              << std::endl;
    std::cout << "========================================"
              << std::endl;

    return 0;
}
#include <iostream>
#include <cassert>
#include <cmath>
#include "Distance.h"

void testIdenticalCoordinates() {

    double distance = calculateDistance(
        33.550000, -82.100000,
        33.550000, -82.100000
    );

    assert(std::abs(distance) < 0.01);

    std::cout << "Test 1 Passed: Identical coordinates"
              << std::endl;
}

int main() {

    testIdenticalCoordinates();

    return 0;
}
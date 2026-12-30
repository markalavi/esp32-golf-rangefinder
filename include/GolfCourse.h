#ifndef GOLF_COURSE_H
#define GOLF_COURSE_H

#include "Coordinate.h"

// ========================================
// Green Coordinates
// ========================================

struct Green {

    Coordinate front;
    Coordinate center;
    Coordinate back;
};

// ========================================
// Golf Hole
// ========================================

struct GolfHole {

    int holeNumber;

    int par;

    Coordinate whiteTee;

    Green green;
};

// ========================================
// Calculated Green Distances
// ========================================

struct GreenDistances {

    double front;
    double center;
    double back;
};

// ========================================
// Function Declarations
// ========================================

GreenDistances calculateGreenDistances(
    Coordinate playerPosition,
    const GolfHole& hole
);

#endif
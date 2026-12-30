#include "GolfCourse.h"
#include "Distance.h"

// ========================================
// Calculate Green Yardages
// ========================================

GreenDistances calculateGreenDistances(
    Coordinate playerPosition,
    const GolfHole& hole
) {

    GreenDistances distances;

    // Distance to front of green
    distances.front = calculateDistance(
        playerPosition.latitude,
        playerPosition.longitude,
        hole.green.front.latitude,
        hole.green.front.longitude
    );

    // Distance to center of green
    distances.center = calculateDistance(
        playerPosition.latitude,
        playerPosition.longitude,
        hole.green.center.latitude,
        hole.green.center.longitude
    );

    // Distance to back of green
    distances.back = calculateDistance(
        playerPosition.latitude,
        playerPosition.longitude,
        hole.green.back.latitude,
        hole.green.back.longitude
    );

    return distances;
}
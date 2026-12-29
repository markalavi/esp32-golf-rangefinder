#include "Distance.h"
#include <cmath>

// Constants
constexpr double PI_VALUE = 3.141592653589793;
constexpr double EARTH_RADIUS = 6371000.0;
constexpr double METERS_PER_YARD = 0.9144;

// Convert degrees to radians
double degreesToRadians(double degrees) {
    double radians = degrees * (PI_VALUE / 180);
    return radians;
}

// Calculate distance in yards
double calculateDistance(double lat1, double lon1,
                         double lat2, double lon2) {

    // Convert coordinates to radians
    double lat1Rad = degreesToRadians(lat1);
    double lon1Rad = degreesToRadians(lon1);
    double lat2Rad = degreesToRadians(lat2);
    double lon2Rad = degreesToRadians(lon2);

    // Calculate coordinate differences
    double deltaLat = lat2Rad - lat1Rad;
    double deltaLon = lon2Rad - lon1Rad;

    // Calculate Haversine value
    double sinHalfLat = std::sin(deltaLat / 2.0);
    double sinHalfLon = std::sin(deltaLon / 2.0);

    double a = sinHalfLat * sinHalfLat
             + std::cos(lat1Rad) * std::cos(lat2Rad)
             * sinHalfLon * sinHalfLon;

    // Prevent floating-point rounding from exceeding valid bounds
    a = std::fmin(1.0, std::fmax(0.0, a));

    // Calculate central angle (c)
    double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));

    // Calculate distance in meters
    double distanceMeters = EARTH_RADIUS * c;

    // Convert meters to yards
    double distanceYards = distanceMeters / METERS_PER_YARD;

    // Return distance in yards
    return distanceYards;
}
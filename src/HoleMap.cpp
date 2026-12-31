#include "HoleMap.h"
#include "Distance.h"
#include "courses/Details.h"
#include <cmath>

namespace HoleMap {
double yards(Coordinate a, Coordinate b) {
    return calculateDistance(a.latitude, a.longitude, b.latitude, b.longitude);
}

// Use a local plane for drawing only. Distances always use Haversine.
// Rotate the tee-to-center vector onto the horizontal screen axis.
Projection::Projection(const GolfHole& h) : number(h.holeNumber), origin(h.whiteTee) {
    const auto& frame = CourseArt::holes[number-1];
    teeX=frame.teeX;
    axis=frame.axis;
    span=frame.span;
    const Coordinate c = h.green.center;
    longitudeScale = std::cos((c.latitude + origin.latitude) * 0.5 * 0.017453292519943295);
    east = (c.longitude - origin.longitude) * longitudeScale;
    north = c.latitude - origin.latitude;
    const double squared = east * east + north * north;
    factor = span / squared; // Requires distinct tee and center.
}
Pixel Projection::project(Coordinate p) const {
    double e = (p.longitude - origin.longitude) * longitudeScale;
    double n = p.latitude - origin.latitude;
    return {teeX + factor * (east * e + north * n),
            axis + factor * (north * e - east * n)};
}
Coordinate Projection::unproject(Pixel p) const {
    double f = (p.x - teeX) / span;
    double r = (p.y - axis) / span;
    return {origin.latitude + f * north - r * east,
            origin.longitude + (f * east + r * north) / longitudeScale};
}
double Projection::pixelsPerYard() const {
    return span / yards(origin, unproject(green()));
}
Coordinate advance(Coordinate from, Coordinate to, double stepYards) {
    double remaining = yards(from,to);
    if (remaining <= stepYards) return to;
    double t = stepYards / remaining;
    return {from.latitude + t * (to.latitude - from.latitude),
            from.longitude + t * (to.longitude - from.longitude)};
}
}

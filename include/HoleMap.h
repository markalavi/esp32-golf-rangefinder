#pragma once
#include "GolfCourse.h"

// Pixels relative to the map panel. +x points down the hole, +y to the right.
namespace HoleMap {
struct Pixel { double x, y; };
constexpr int left = 68, centerX = 448, axisY = 98;
constexpr int top = 48, height = 188;

class Projection {
    int number;
    double teeX, axis, span;
    Coordinate origin;
    double longitudeScale, east, north, factor;
public:
    explicit Projection(const GolfHole& hole);
    int holeNumber() const { return number; }
    Pixel green() const { return {teeX+span,axis}; }
    Pixel project(Coordinate point) const;
    Coordinate unproject(Pixel point) const;
    double pixelsPerYard() const;
};

double yards(Coordinate a, Coordinate b);
Coordinate advance(Coordinate from, Coordinate to, double stepYards);
}

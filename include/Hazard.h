#pragma once
#include "HoleMap.h"
#include <cstddef>

namespace Hazard {
using HoleMap::Pixel;
enum class Type { Sand, Water };

// Distances along a unit ray, in units of the input plane.
struct Crossing {
    bool hit=false;
    double start=0, end=0, covered=0;
};
Crossing intersect(const Pixel* ring, std::size_t n, Pixel player, Pixel aim);

struct Reading {
    bool hit=false;
    Type type=Type::Sand;
    Pixel entry{}, exit{};
    double front=0, carry=0, covered=0;  // yards
};

// Trace against the current course's unrounded OSM vertices. Use the green
// center when no target is selected. Map pan and zoom never enter this API.
Reading measure(const HoleMap::Projection& projection, Pixel player, Pixel aim);
bool bunkerPoint(const HoleMap::Projection& projection, Pixel& out, unsigned index=0);
}

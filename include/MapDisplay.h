#pragma once
#include "HoleMap.h"

namespace HoleMap {
void open(bool simulated);
void tap(int x, int y);
void render(const GolfHole& hole, Coordinate player, bool valid);
}

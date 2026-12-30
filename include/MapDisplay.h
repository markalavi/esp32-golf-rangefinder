#pragma once
#include "HoleMap.h"

namespace HoleMap {
void open(bool simulated);
void press(int x, int y);
void move(int x, int y);
void release();
void render(const GolfHole& hole, Coordinate player, bool valid);
}

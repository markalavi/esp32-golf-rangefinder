#pragma once
#include "Display.h"
namespace Round {
void draw(const Session& session);
void status(bool force, bool sim, bool fix, unsigned satellites, const Battery::Reading& battery);
void diagnostics(bool force, bool sim, bool fix, float hdop, Navigation::State nav, const Battery::Reading& battery);
void yardages(const GreenDistances& distances, bool valid, bool force);
void overview(int number, Coordinate position, bool valid, bool force);
}

#pragma once
#include "Coordinate.h"
#include <cstdint>

struct GpsSample {
    Coordinate position;
    bool fix;
    unsigned satellites;
    double hdop;
    uint32_t utcMs;  // Receiver time of day, independent of millis().
};

class GpsFilter {
public:
    enum class Result { Waiting, Accepted, PoorQuality, Jump, Duplicate };
    Result push(const GpsSample& sample, uint32_t now);
    bool valid(uint32_t now) const;
    Coordinate position() const { return estimate; }

private:
    bool seeded = false;
    bool ready = false;
    bool seenTime = false;
    uint32_t lastUtc = 0;
    uint32_t lastAccepted = 0;
    Coordinate previousRaw{};
    Coordinate estimate{};
};

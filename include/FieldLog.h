#pragma once
#include "Battery.h"
#include "GpsFilter.h"
#include <cstddef>
#include <cstdio>

namespace FieldLog {
constexpr char header[] = "elapsed_ms,source,utc_ms,fix,status,raw_lat,raw_lon,filtered_lat,filtered_lon,satellites,hdop,battery_pct,battery_mv\n";
constexpr size_t rowSize = 180;

enum class State { Idle, Recording, Saved, Full, Error };
struct Sample {
    const char* source;
    const char* status;
    const GpsSample* gps;
    const Coordinate* filtered;
    Battery::Reading battery;
};
const char* resultName(GpsFilter::Result result);
int encode(char* out, size_t size, uint32_t elapsed, const Sample& s);
class Recorder {
public:
    State state = State::Idle;
    unsigned rows = 0;
    bool active() const { return state == State::Recording; }
    bool due(uint32_t now, uint32_t interval) const {
        return active() && now - last >= interval;
    }
    void start(uint32_t now);
    void stop(State finalState = State::Saved);
    void append(uint32_t now, const Sample& sample);
private:
    int file = -1;
    uint32_t last = 0, started = 0;
    unsigned remaining = 0, buffered = 0;
    char buffer[2048];
    bool commit();
};
void serviceUsb(const Recorder& logger, bool (*extra)(const char*) = nullptr);
}

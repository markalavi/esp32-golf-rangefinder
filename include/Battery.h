#pragma once
#include <cstdint>

namespace Battery {
constexpr uint8_t address = 0x36;
constexpr uint32_t intervalMs = 5000;
enum class Level { Unknown, Normal, Low, Critical };
struct Reading {
    Level level = Level::Unknown;
    unsigned percent = 0;
    unsigned millivolts = 0;
};

// MAX17048 register pairs are big endian. A read does not prove a cell is
// attached: USB power alone can produce plausible values on this board.
template<class Bus>
bool readPair(Bus& bus, uint8_t reg, uint16_t& value) {
    bus.beginTransmission(address);
    bus.write(reg);
    if (bus.endTransmission(false) != 0) return false;
    if (bus.requestFrom(address, static_cast<uint8_t>(2)) != 2) return false;
    const int high = bus.read();
    const int low = bus.read();
    if (high < 0 || low < 0) return false;
    value = static_cast<uint16_t>((high << 8) | low);
    return true;
}

template<class Bus>
Reading sample(Bus& bus) {
    uint16_t cell, soc;
    if (!readPair(bus, 0x02, cell) || !readPair(bus, 0x04, soc)) return {};
    // VCELL = 78.125 microvolts per count. SOC = 1/256 percent per count.
    const unsigned mv = (cell * 5u + 32u) / 64u;
    if (mv < 2000 || mv > 4350 || soc == 0xffff) return {};
    const unsigned rounded = (soc + 128u) / 256u;
    const unsigned percent = rounded > 100 ? 100 : rounded;
    Level level = Level::Normal;
    if (percent <= 10 || mv <= 3300) level = Level::Critical;
    else if (percent <= 20 || mv <= 3500) level = Level::Low;
    return {level, percent, mv};
}

class Monitor {
public:
    Reading reading{};
    template<class Bus>
    bool poll(Bus& bus, uint32_t now) {
        if (started && now - last < intervalMs) return false;
        started = true;
        last = now;
        reading = sample(bus);
        return true;
    }
private:
    bool started = false;
    uint32_t last = 0;
};
}

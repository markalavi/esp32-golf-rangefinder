#include "Battery.h"
#include <cassert>
#include <iostream>

struct FakeWire {
    uint16_t cell = 0xbe00; // 3.800 V
    uint16_t soc = 0x3280;  // 50.5%
    int reg = 0, reads = 0, calls = 0, failure = 0;
    void beginTransmission(int addr) { assert(addr == 0x36); ++calls; }
    void write(int value) { reg = value; assert(reg == 2 || reg == 4); }
    int endTransmission(bool stop) { assert(!stop); return failure == reg ? 1 : 0; }
    int requestFrom(int addr, int n) {
        assert(addr == 0x36 && n == 2);
        reads = 0;
        return failure == 10 + reg ? 1 : 2;
    }
    int read() {
        if (failure == 20 + reg) return -1;
        unsigned value = reg == 2 ? cell : soc;
        return reads++ == 0 ? value >> 8 : value & 255;
    }
};

int main() {
    using Battery::Level;
    FakeWire bus;
    auto r = Battery::sample(bus);
    assert(r.percent == 51 && r.millivolts == 3800 && r.level == Level::Normal);
    bus.soc = 101 * 256;
    assert(Battery::sample(bus).percent == 100);
    bus.soc = 20 * 256;
    assert(Battery::sample(bus).level == Level::Low);
    bus.soc = 10 * 256;
    assert(Battery::sample(bus).level == Level::Critical);
    bus.soc = 0;
    assert(Battery::sample(bus).level == Level::Critical);
    bus.soc = 50 * 256;
    bus.cell = 44800;
    assert(Battery::sample(bus).level == Level::Low);
    bus.cell = 42240;
    assert(Battery::sample(bus).level == Level::Critical);
    bus.cell = 0;
    assert(Battery::sample(bus).level == Level::Unknown);
    bus = FakeWire{};
    for (int failure : {2,4,12,14,22,24}) {
        bus.failure = failure;
        assert(Battery::sample(bus).level == Level::Unknown);
    }
    bus = FakeWire{};
    Battery::Monitor monitor;
    assert(monitor.poll(bus, UINT32_MAX - 999));
    assert(!monitor.poll(bus, 3999) && bus.calls == 2);
    bus.failure = 4;
    assert(monitor.poll(bus, 4000) && monitor.reading.level == Level::Unknown);
    bus.failure = 0;
    assert(monitor.poll(bus, 9000) && monitor.reading.percent == 51);
    std::cout << "Battery register, alert, bus failure and timing checks passed.\n";
}

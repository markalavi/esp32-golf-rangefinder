// Desktop-only driver. Reuse the exact firmware filter and vary only GpsTuning.
// Standard input contains rows validated by optimize_gps.py, then the grid.
#include "GpsFilter.h"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>

struct Frame {
    uint32_t elapsed;
    GpsSample fix;
};

int main() {
    size_t count;
    if (!(std::cin >> count) || !count || count > 100000) return 1;
    std::vector<Frame> frames(count);
    for (Frame& f : frames) {
        auto& s = f.fix;
        if (!(std::cin >> f.elapsed >> s.utcMs >> s.fix >> s.satellites >> s.hdop
                      >> s.position.latitude >> s.position.longitude)) return 1;
    }
    std::cout << std::setprecision(13);
    auto replay = [&](GpsTuning tuning) {
        GpsFilter filter(tuning);
        std::cout << tuning.slowSeconds << ' ' << tuning.fastSeconds << ' ' << tuning.switchMeters;
        for (const auto& frame : frames) {
            const auto result = filter.push(frame.fix,frame.elapsed);
            if (result == GpsFilter::Result::Accepted) {
                auto p = filter.position();
                std::cout << ' ' << p.latitude << ' ' << p.longitude;
            } else {
                std::cout << " - -";
            }
        }
        std::cout << '\n';
    };
    replay(GpsTuning{}); // Always measure the firmware defaults first.
    GpsTuning t;
    while (std::cin >> t.slowSeconds >> t.fastSeconds >> t.switchMeters) {
        if (!(t.slowSeconds >= t.fastSeconds && t.fastSeconds > 0 && t.switchMeters > 0)) return 1;
        replay(t);
    }
    return std::cin.eof() ? 0 : 1;
}

#pragma once
#include <cstddef>
#include <cstdint>

// All timing is in RAM. Never print or write timing data inside the measured path.
namespace LoopTiming {
struct Peaks {
    uint32_t loop = 0, gps = 0, touch = 0, battery = 0, storage = 0;
    uint32_t usb = 0, display = 0, diagnostics = 0;
    uint32_t loops = 0, over100 = 0;
    static void observe(uint32_t& peak, uint32_t start, uint32_t end) {
        const uint32_t elapsed = end - start; // wrap-safe millis delta
        if (elapsed > peak) peak = elapsed;
    }
    void complete(uint32_t start, uint32_t end) {
        observe(loop,start,end);
        ++loops;
        if (end-start > 100) ++over100;
    }
};
inline Peaks peaks;

template<class Port>
void diagnostic(Port& port, bool recording, const char* line, size_t length) {
    // When recording, skip even the USB connection and buffer checks.
    if (recording || !length || !port) return;
    const int available = port.availableForWrite();
    if (available > 0 && size_t(available) >= length)
        port.write(reinterpret_cast<const uint8_t*>(line), length);
}
}

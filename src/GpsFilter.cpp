#include "GpsFilter.h"
#include "Distance.h"
#include <cmath>

namespace {
constexpr uint32_t timeoutMs = 3500;
constexpr double maxHdop = 3.0;
constexpr unsigned minSatellites = 4;
constexpr double noiseAllowanceM = 6.0;
constexpr double maxSpeedMps = 12.0; // Allow cart travel between 1 Hz fixes.

double meters(Coordinate a, Coordinate b) {
    return calculateDistance(a.latitude, a.longitude,
                             b.latitude, b.longitude) * 0.9144;
}

bool usable(const GpsSample& s) {
    return s.fix && s.satellites >= minSatellites &&
           s.hdop > 0 && s.hdop <= maxHdop &&
           std::abs(s.position.latitude) <= 90 &&
           std::abs(s.position.longitude) <= 180;
}
}

bool GpsFilter::valid(uint32_t now) const {
    return ready && now - lastAccepted < timeoutMs;
}

GpsFilter::Result GpsFilter::push(const GpsSample& s, uint32_t now) {
    const uint32_t elapsed = now - lastAccepted; // Unsigned for millis rollover.
    if (elapsed >= timeoutMs) {
        seeded = false;
        ready = false;
    }
    if (!usable(s)) {
        seeded = false;
        ready = false;
        return Result::PoorQuality;
    }
    if (seenTime && s.utcMs == lastUtc) return Result::Duplicate;
    seenTime = true;
    lastUtc = s.utcMs;

    if (!seeded) {
        previousRaw = estimate = s.position;
        lastAccepted = now;
        seeded = true;
        return Result::Waiting;
    }

    const double seconds = elapsed / 1000.0;
    // Compare against raw data so normal smoothing lag never counts as speed.
    if (meters(previousRaw, s.position) > noiseAllowanceM + maxSpeedMps * seconds) {
        // A bad first fix must not trap us at the wrong startup location.
        if (!ready) {
            previousRaw = estimate = s.position;
            lastAccepted = now;
        }
        return Result::Jump;
    }

    // Average the first pair. Subsequently reduce the time constant as
    // displacement grows, so small jitter is damped and movement catches up.
    const double offsetM = meters(estimate, s.position);
    const double tau = offsetM < tuning.switchMeters ? tuning.slowSeconds : tuning.fastSeconds;
    const double alpha = ready ? 1.0 - std::exp(-seconds / tau) : 0.5;
    estimate.latitude += alpha * (s.position.latitude - estimate.latitude);
    estimate.longitude += alpha * std::remainder(s.position.longitude - estimate.longitude, 360.0);
    estimate.longitude = std::remainder(estimate.longitude, 360.0);
    previousRaw = s.position;
    lastAccepted = now;
    ready = true;
    return Result::Accepted;
}

// Host-only comparison. Run make tune-gps, or ./gps_sweep > results.csv.
#include "GpsFilter.h"
#include "Distance.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
constexpr double scale = 6371000.0 * 3.141592653589793 / 180;
constexpr int trials = 64;
Coordinate point(double north, double east) {
    return {33.55 + north / scale, -82.10 + east / (scale * std::cos(degreesToRadians(33.55)))};
}

double error(Coordinate a, Coordinate b) {
    return calculateDistance(a.latitude,a.longitude,b.latitude,b.longitude) * 0.9144;
}

Coordinate feed(GpsFilter& f, unsigned sec, Coordinate p) {
    const unsigned ms = sec * 1000;
    auto result = f.push({p,true,9,0.9,ms}, ms);
    if (sec && result != GpsFilter::Result::Accepted)
        throw std::runtime_error("Unexpected rejection in sweep");
    return f.position();
}

struct Noise {
    uint32_t state;
    double next() {
        state = 1664525u * state + 1013904223u;
        return (state / 4294967296.0 - 0.5) * 3.0;
    }
};

// All candidates see exactly the same streams. Start walking after 10 s.
double rms(GpsTuning settings, bool walk, bool raw = false) {
    double sum = 0;
    unsigned count = 0;
    for (unsigned k = 0; k < trials; ++k) {
        GpsFilter f(settings);
        Noise noise{42u + k * 7919u};
        for (unsigned t = 0; t <= (walk ? 40u : 120u); ++t) {
            const double east = walk && t > 10 ? (t - 10) * 1.5 : 0;
            const double n = noise.next();
            const Coordinate sample = point(n, east + noise.next());
            const Coordinate estimate = feed(f,t,sample);
            if (t <= (walk ? 10u : 0u)) continue;
            const double e = error(raw ? sample : estimate,point(0,east));
            sum += e * e;
            ++count;
        }
    }
    return std::sqrt(sum / count);
}

// Check the seconds a golfer actually spends standing over the ball.
// Vary the stop instant so the crossover cannot line up with every finish.
void stopTest(GpsTuning settings) {
    double squares[16]{};
    unsigned runs = 0;
    for (double speed : {1.0, 1.5, 2.0}) {
        for (unsigned duration : {27u, 28u, 29u, 30u, 31u}) {
            const unsigned stop = 10 + duration;
            for (unsigned k = 0; k < trials; ++k) {
                GpsFilter f(settings);
                Noise noise{104729u + runs * 7919u};
                ++runs;
                for (unsigned t = 0; t <= stop + 15; ++t) {
                    unsigned steps = t <= 10 ? 0 : (t < stop ? t - 10 : duration);
                    double east = speed * steps;
                    const double n = noise.next();
                    Coordinate estimate = feed(f, t, point(n, east + noise.next()));
                    if (t < stop) continue;
                    double e = error(estimate, point(0, east));
                    squares[t - stop] += e * e;
                }
            }
        }
    }
    // First whole second when pooled RMS stays within one yard through t=15.
    int settled = 0;
    for (int t = 0; t <= 15; ++t)
        if (std::sqrt(squares[t] / runs) > 0.9144) settled = t + 1;

    std::cout << settings.slowSeconds << ',' << settings.fastSeconds << ','
              << settings.switchMeters << ',' << rms(settings,false) << ',';
    if (settled <= 15) std::cout << settled;
    else std::cout << ">15";
    for (double sum : squares) std::cout << ',' << std::sqrt(sum / runs);
    std::cout << '\n';
}

void compare(GpsTuning settings) {
    GpsFilter f(settings);
    feed(f,0,point(0,0));
    feed(f,1,point(0,0));
    double peak = 0;
    for (unsigned i = 1; i <= 30; ++i) {
        Coordinate truth = point(0,i * 1.5);
        double lag = error(feed(f,i+1,truth),truth);
        if (lag > peak) peak = lag;
    }
    const Coordinate end = point(0,45);
    unsigned settle = 0;
    double rest = error(f.position(),end);
    for (unsigned t = 1; t <= 60; ++t) {
        if (rest >= 0.30) settle = t;
        rest = error(feed(f,31+t,end),end);
    }
    if (rest >= 0.30) throw std::runtime_error("Did not settle in 60 seconds");
    std::cout << settings.slowSeconds << ',' << settings.fastSeconds << ','
              << settings.switchMeters << ',' << rms(settings,false) << ','
              << rms(settings,true) << ',' << peak << ',' << settle << '\n';
}
}

int main(int argc, char** argv) {
    const bool stops = argc == 2 && std::string(argv[1]) == "--stops";
    if (argc > 1 && !stops) {
        std::cerr << "Usage: gps_sweep [--stops]\n";
        return 1;
    }
    std::cout << std::fixed << std::setprecision(4);
    std::cerr << "Raw RMS in meters, stationary " << rms({},false,true)
              << ", walking " << rms({},true,true) << '\n';
    if (stops) {
        std::cout << "slow_s,fast_s,switch_m,stationary_rms_m,within_yard_s";
        for (int t = 0; t <= 15; ++t) std::cout << ",rms_" << t << "s_m";
        std::cout << '\n';
    } else std::cout << "slow_s,fast_s,switch_m,stationary_rms_m,walking_rms_m,clean_peak_lag_m,clean_settle_s\n";
    for (double slow : {1.0,2.0,3.0,4.0,5.0})
        for (double fast : {0.35,0.65,1.0})
            for (double threshold : {1.5,2.0,2.5,3.0})
                (stops ? stopTest : compare)({slow,fast,threshold});
}

#include "GpsFilter.h"
#include "Distance.h"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

using Result = GpsFilter::Result;
constexpr Coordinate origin{33.55, -82.10};
constexpr double metersPerDegree = 6371000.0 * 3.141592653589793 / 180.0;

// Synthetic offsets in a small local north/east plane. The reference track
// stays independent of the filter and never requires a connected GPS.
Coordinate point(double north, double east = 0) {
    return {origin.latitude + north / metersPerDegree,
            origin.longitude + east / (metersPerDegree * std::cos(degreesToRadians(origin.latitude)))};
}
double errorM(Coordinate a, Coordinate b) {
    return calculateDistance(a.latitude,a.longitude,b.latitude,b.longitude) * 0.9144;
}
GpsSample fix(uint32_t t, double north = 0, double east = 0) {
    return {point(north,east), true, 9, 0.9, t};
}
GpsFilter started() {
    GpsFilter f;
    assert(!f.valid(0));
    assert(f.push(fix(0),0) == Result::Waiting);
    assert(!f.valid(0));
    assert(f.push(fix(1000),1000) == Result::Accepted);
    assert(f.valid(1000));
    return f;
}

void qualityAndRecovery() {
    auto reject = [](GpsSample bad) {
        auto f = started();
        assert(f.push(bad,2000) == Result::PoorQuality);
        assert(!f.valid(2000));
        assert(f.push(fix(3000,40),3000) == Result::Waiting);
        assert(f.push(fix(4000,40),4000) == Result::Accepted);
        assert(errorM(f.position(),point(40)) < 0.001);
    };
    auto s = fix(2000); s.fix=false; reject(s);
    s=fix(2000); s.satellites=3; reject(s);
    s=fix(2000); s.hdop=3.1; reject(s);
    s=fix(2000); s.hdop=0; reject(s);
    s=fix(2000); s.hdop=NAN; reject(s);
    s=fix(2000); s.position.latitude=91; reject(s);
    s=fix(2000); s.position.longitude=-181; reject(s);
    s=fix(2000); s.position.latitude=NAN; reject(s);
    s=fix(2000); s.satellites=4; s.hdop=3;
    assert(started().push(s,2000)==Result::Accepted);
}

void timingAndJumps() {
    auto f=started();
    assert(f.push(fix(2000,100),2000)==Result::Jump);
    assert(errorM(f.position(),origin)<0.001);
    assert(f.push(fix(3000,1),3000)==Result::Accepted);
    assert(f.push(fix(3000,1),5000)==Result::Duplicate);
    assert(f.valid(6499) && !f.valid(6500));
    assert(f.push(fix(7000,80),7000)==Result::Waiting);
    assert(f.push(fix(8000,80),8000)==Result::Accepted);
    assert(errorM(f.position(),point(80))<0.001);

    f=started();
    for (uint32_t t=2000;t<=4000;t+=1000)
        assert(f.push(fix(t,100),t)==Result::Jump);
    assert(!f.valid(4500));
    assert(f.push(fix(5000,100),5000)==Result::Waiting);
    assert(f.push(fix(6000,100),6000)==Result::Accepted);

    GpsFilter boot;
    assert(boot.push(fix(0,150),0)==Result::Waiting);
    assert(boot.push(fix(1000),1000)==Result::Jump);
    assert(boot.push(fix(2000),2000)==Result::Accepted);
    assert(errorM(boot.position(),origin)<0.001);

    GpsFilter wrap;
    assert(wrap.push(fix(86399000),UINT32_MAX-499)==Result::Waiting);
    assert(wrap.push(fix(0),500)==Result::Accepted);
    assert(wrap.valid(3999) && !wrap.valid(4000));
}

double stationary(GpsTuning tuning, double amplitude) {
    GpsFilter f(tuning);
    double raw=0, filtered=0;
    uint32_t state=42;
    auto noise=[&]() {
        state=1664525u*state+1013904223u;
        return (state/4294967296.0-0.5)*2.0*amplitude;
    };
    for (uint32_t i=0;i<=120;++i) {
        double north=noise(), east=noise();
        auto s=fix(i*1000,north,east);
        auto result=f.push(s,i*1000);
        if (i==0) continue;
        assert(result==Result::Accepted);
        raw+=std::pow(errorM(s.position,origin),2);
        filtered+=std::pow(errorM(f.position(),origin),2);
    }
    raw=std::sqrt(raw/120);
    filtered=std::sqrt(filtered/120);
    std::cout<<"Stationary RMS error (synthetic): "<<raw<<" m raw, "<<filtered<<" m filtered\n";
    return filtered/raw;
}

void fieldResponse() {
    // Verify the actual production defaults, including both branches at 1 Hz.
    for (double step : {0.49, 0.51}) {
        auto f = started();
        assert(f.push(fix(2000,step),2000)==Result::Accepted);
        const double tau = step < .5 ? 5.5 : .20;
        const double expected = step * (1 - std::exp(-1/tau));
        assert(std::abs(errorM(origin,f.position())-expected)<1e-5);
    }
}

void walkingAndStopping() {
    auto f=started();
    double peak=0;
    for (int i=1;i<=30;++i) {
        auto s=fix(1000*(i+1),0,1.5*i);
        assert(f.push(s,s.utcMs)==Result::Accepted);
        const double lag=errorM(f.position(),s.position);
        if (lag>peak) peak=lag;
    }
    for (int i=32;i<=37;++i)
        assert(f.push(fix(1000*i,0,45),1000*i)==Result::Accepted);
    const double rest=errorM(f.position(),point(0,45));
    std::cout<<"Walking at 1.5 m/s: peak lag "<<peak<<" m, after 6 s stopped "<<rest<<" m\n";
    assert(peak<2 && rest<0.3);
    for (int i=1;i<=10;++i)
        assert(f.push(fix(37000+i*1000,10*i,45),37000+i*1000)==Result::Accepted);
}

int main(int argc, char** argv) {
    std::cout<<std::fixed<<std::setprecision(3);
    const double noisy = stationary({},1.5);
    if (noisy>=0.75) std::cout<<"High-noise benchmark: 25% reduction target NOT met.\n";
    if (argc==2 && std::string(argv[1])=="--check-jitter") return noisy<0.75 ? 0 : 1;
    qualityAndRecovery();
    timingAndJumps();
    assert(noisy <= 1.0);
    std::cout<<"Previous settings, same high-noise case. ";
    assert(stationary({5.0,0.65,2.5},1.5)<0.75);
    std::cout<<"Field settings, small stationary offsets. ";
    assert(stationary({},0.15)<0.75);
    fieldResponse();
    walkingAndStopping();
    std::cout<<"GPS filter checks passed.\n";
}

#include "FieldLog.h"
#include <Arduino.h>
#include <FFat.h>
#include <iostream>
#include <cassert>

int main() {
    using namespace FieldLog;
    Recorder log;
    FFat.space = 4096;
    log.start(0);
    assert(!FFat.allowFormat && log.state == State::Full);
    FFat.space = 900000;
    log.start(UINT32_MAX-499);
    assert(log.active() && !log.due(499,1000) && log.due(500,1000));
    Battery::Reading battery{Battery::Level::Normal,64,3830};
    Coordinate point{33.55,-82.1};
    for (unsigned i=0; i<23; ++i)
        log.append(500+1000*i,{"sim","simulated",nullptr,&point,battery});
    log.stop();
    assert(log.state==State::Saved && log.rows==23);
    log.start(0);
    assert(log.active() && log.rows==0);
    GpsSample fix{point,true,9,0.9,123456};
    log.append(1000,{"gps","accepted",&fix,&point,battery});
    log.append(2000,{"gps","jump",&fix,nullptr,battery});
    fix.fix=false;
    log.append(3000,{"gps","poor_quality",&fix,nullptr,{}});
    log.append(5500,{"gps","no_data",nullptr,nullptr,{}});
    log.stop();
    assert(log.state==State::Saved && log.rows==4);
    std::string line;
    while (std::getline(std::cin,line)) {
        Serial.input=line+"\n";
        Serial.index=0;
        std::cout<<"Battery gauge: 64% | 3830 mV\n";
        serviceUsb(log);
        std::cout.flush();
    }
}

#include "LoopTiming.h"
#include <cassert>
#include <iostream>

struct FakeConsole {
    bool online = true;
    int free = 64, checks = 0, writes = 0;
    explicit operator bool() { ++checks; return online; }
    int availableForWrite() { return free; }
    void write(const uint8_t*,size_t) { ++writes; }
};

int main() {
    FakeConsole port;
    LoopTiming::diagnostic(port,true,"line",4);
    assert(!port.checks && !port.writes);
    port.online=false;
    LoopTiming::diagnostic(port,false,"line",4);
    assert(!port.writes);
    port.online=true;
    port.free=3;
    LoopTiming::diagnostic(port,false,"line",4);
    assert(!port.writes);
    port.free=4;
    LoopTiming::diagnostic(port,false,"line",4);
    assert(port.writes==1);
    LoopTiming::Peaks p;
    p.complete(UINT32_MAX-9,10);
    assert(p.loop==20 && p.over100==0);
    p.complete(50,5050);
    p.complete(5060,5065);
    assert(p.loops==3 && p.loop==5000 && p.over100==1);
    std::cout<<"USB diagnostics and loop timing checks passed.\n";
}

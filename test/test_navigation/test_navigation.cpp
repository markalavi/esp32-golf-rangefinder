#include "Navigation.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using State = Navigation::State;
using Request = Navigation::Request;
std::vector<std::string> writes;

bool transmit(const char* line) {
    writes.emplace_back(line);
    return true;
}
bool busFailure(const char* line) {
    writes.emplace_back(line);
    return false;
}

void batteryStartup() {
    Navigation nav;
    nav.begin(0);
    nav.poll(1199,transmit);
    assert(writes.empty());
    nav.poll(1200,transmit);
    nav.poll(1201,transmit);
    assert(writes.size()==1 && writes.back()=="$PMTK386,0.0*3D\r\n");
    assert(!nav.request(Request::Restore,1202));
    assert(!nav.inspect("$GNGGA,1234",1210));
    assert(!nav.inspect("$PMTK527,0.00*00",1211)); // stale before query
    assert(nav.inspect("$PMTK001,386,3*3D\r\n",1300));
    assert(nav.state()==State::Checking);
    nav.poll(1301,transmit);
    assert(writes.back()=="$PMTK447*35\r\n");
    assert(!nav.inspect("$PMTK527,0.00*FF",1302));
    assert(!nav.inspect("$PMTK527,0.00*00junk",1303));
    assert(!nav.inspect("$PMTK527,*",1304));
    assert(nav.inspect("$PMTK527,0.00*00\r\n",1305));
    assert(nav.state()==State::Disabled && !nav.busy());
    nav.poll(60000,transmit);
    assert(writes.size()==2);
}

void manualOverride() {
    Navigation nav;
    assert(nav.request(Request::Restore,0));
    nav.poll(0,transmit);
    assert(writes.back()=="$PMTK386,1.0*3C\r\n");
    // No ack. Verify with a fresh query anyway.
    nav.poll(2001,transmit);
    nav.poll(2002,transmit);
    assert(writes.back()=="$PMTK447*35\r\n");
    assert(nav.inspect("$PMTK527,1.00*01",2100));
    assert(nav.state()==State::Enabled);
    assert(nav.request(Request::Query,2200));
    nav.poll(2201,transmit);
    assert(writes.back()=="$PMTK447*35\r\n");
    assert(nav.inspect("$PMTK527,1.00*01",2202));
    assert(nav.state()==State::Enabled);
    assert(nav.request(Request::Disable,2300));
    nav.poll(2301,transmit);
    assert(writes.back()=="$PMTK386,0.0*3D\r\n");
}

void retries() {
    for (int mode=0;mode<3;++mode) {
        writes.clear();
        Navigation nav;
        nav.begin(UINT32_MAX-100);
        for (uint32_t t=0;t<30000;t+=100) {
            const auto before = writes.size();
            nav.poll(t, mode==0 ? busFailure : transmit);
            if (mode==2 && writes.size()!=before && writes.back()=="$PMTK447*35\r\n")
                assert(nav.inspect("$PMTK527,1.00*01",t));
        }
        assert(writes.size()==(mode==0 ? 3 : 6));
        assert(nav.state()==State::Failed && !nav.busy());
        assert(!nav.inspect("$PMTK527,0.00*00",30001));
        assert(nav.request(Request::Query,30002));
        nav.poll(30003,transmit);
        assert(nav.inspect("$PMTK527,0.00*00",30004));
        assert(nav.state()==State::Disabled);
    }
}

int main() {
    batteryStartup();
    manualOverride();
    retries();
    std::cout<<"Navigation startup, verification, manual override and failure checks passed.\n";
}

#include "Round.h"
#include "courses/JonesCreek.h"
#include "courses/Overviews.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Round;
static TouchPoint tapAt(Box box) { return {box.x+box.w/2,box.y+box.h/2}; }

int main() {
    Session s;
    assert(s.screen==Screen::HOME);
    s.tap(tapAt(play));
    assert(s.screen==Screen::COURSES);
    s.tap(tapAt(back));
    assert(s.screen==Screen::HOME);
    s.tap(tapAt(play));
    s.tap(tapAt(course));
    s.tap(tapAt(prev));
    assert(s.number==1 && s.screen==Screen::RANGEFINDER);
    for(int n=1;n<=18;++n) {
        const auto h=s.hole();
        const auto& m=Overview::maps[n-1];
        assert(n==s.number && h.holeNumber==n && m.number==n);
        assert(h.green.center.latitude==m.center.latitude && h.green.center.longitude==m.center.longitude);
        assert(m.x>0 && m.x<map.w && m.y>=24 && m.y<map.h);
        auto d=calculateGreenDistances(h.whiteTee,h);
        assert(d.center>50 && d.center<700);
        bool green=false,route=false;
        for(unsigned j=0;j<m.count;++j) {
            const auto& r=Overview::rings[m.first+j];
            assert(r.count<=128 && r.start+r.count<=sizeof(Overview::vertices)/sizeof(Overview::vertices[0]));
            green |= r.kind==5;
            route |= r.kind==6;
        }
        assert(green && route);
        s.tap(tapAt(next));
    }
    assert(s.number==18);
    s.tap(tapAt(prev));
    assert(s.number==17);
    s.tap(tapAt(holes));
    s.tap(tapAt(back));
    assert(s.number==17 && s.screen==Screen::RANGEFINDER);
    for(int n=18;n>=1;--n) {
        s.tap(tapAt(holes));
        assert(s.screen==Screen::HOLES);
        s.tap({80,80}); // gutter between 1 and 2
        assert(s.screen==Screen::HOLES);
        s.tap(tapAt(cell(n)));
        assert(s.number==n && s.screen==Screen::RANGEFINDER);
        s.tap(tapAt(map));
        if(n==8) {
            assert(s.screen==Screen::HOLE_MAP);
            s.tap(tapAt(back));
        }
        assert(s.screen==Screen::RANGEFINDER);
        s.tap(tapAt(shot));
        assert(s.screen==Screen::SHOT_TRACKER);
        s.tap(tapAt(back));
        assert(s.number==n && s.screen==Screen::RANGEFINDER);
    }
    s.tap(tapAt(next));
    s.tap(tapAt(back));
    assert(s.screen==Screen::COURSES);
    s.tap(tapAt(course));
    assert(s.number==1 && s.screen==Screen::RANGEFINDER);
    puts("Round navigation and all 18 overview maps passed.");
}

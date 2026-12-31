#pragma once
#include "GolfCourse.h"
#include "TouchInput.h"

enum class Screen { HOME, COURSES, RANGEFINDER, HOLES, SHOT_TRACKER, HOLE_MAP };

namespace Round {
struct Box {
    int x,y,w,h;
    bool has(TouchPoint p) const {
        return p.x>=x && p.x<x+w && p.y>=y && p.y<y+h;
    }
};
constexpr Box back{4,3,82,42}, play{16,186,448,64}, course{14,104,452,82};
constexpr Box prev{4,265,99,51}, holes{107,265,113,51}, next{224,265,99,51};
constexpr Box shot{327,265,149,51}, map{0,49,304,210};
constexpr Box cell(int n) { return {6+(n-1)%6*79,72+(n-1)/6*81,73,74}; }
constexpr int count=18;
struct Session {
    Screen screen=Screen::HOME;
    int number=1;
    void tap(TouchPoint p);
    GolfHole hole() const;
};
}

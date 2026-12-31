#include "Round.h"
#include "courses/JonesCreek.h"
#include "courses/Overviews.h"

namespace Round {
static_assert(sizeof(Overview::maps)/sizeof(Overview::maps[0])==count);
static_assert(sizeof(JonesCreek::targets)/sizeof(JonesCreek::targets[0])==count);

GolfHole Session::hole() const {
    const auto& target = *JonesCreek::findGreen(number);
    return {number,target.par,Overview::maps[number-1].anchor,target.green};
}

void Session::tap(TouchPoint p) {
    switch(screen) {
    case Screen::HOME:
        if(play.has(p)) screen=Screen::COURSES;
        break;
    case Screen::COURSES:
        if(back.has(p)) screen=Screen::HOME;
        else if(course.has(p)) {
            number=1;
            screen=Screen::RANGEFINDER;
        }
        break;
    case Screen::RANGEFINDER:
        if(back.has(p)) screen=Screen::COURSES;
        else if(prev.has(p) && number>1) --number;
        else if(next.has(p) && number<count) ++number;
        else if(holes.has(p)) screen=Screen::HOLES;
        else if(shot.has(p)) screen=Screen::SHOT_TRACKER;
        else if(map.has(p) && number==8) screen=Screen::HOLE_MAP;
        break;
    case Screen::HOLES:
        if(back.has(p)) screen=Screen::RANGEFINDER;
        for(int i=1; i<=count; ++i) {
            if(cell(i).has(p)) {
                number=i;
                screen=Screen::RANGEFINDER;
                break;
            }
        }
        break;
    case Screen::HOLE_MAP:
    case Screen::SHOT_TRACKER:
        if(back.has(p)) screen=Screen::RANGEFINDER;
        break;
    }
}
}

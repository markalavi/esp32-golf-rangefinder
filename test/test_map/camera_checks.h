#pragma once
#include "MapCamera.h"
#include "CourseLayer.h"
#include <cassert>
#include <cmath>

inline void testCamera(const HoleMap::Projection& map) {
    using namespace HoleMap;
    Camera c;
    auto follow=[&](double yardsLeft, int level) {
        Pixel p={centerX-yardsLeft*map.pixelsPerYard(),axisY};
        c.follow(p,yardsLeft,true);
        assert(c.zoom==level && Camera::visible(c.screen(p)) && Camera::visible(c.screen(greenPoint)));
    };
    follow(486.59,1); follow(221,1); follow(220,2);
    follow(225,2); follow(240,2); follow(241,1);
    follow(219,2); follow(96,2); follow(95,4); follow(110,4); follow(111,2);
    follow(0,4);
    c.follow({395,50},88,true); // too far laterally for 4x
    assert(c.zoom==2);
    c.follow({-1,-1},0,false);
    assert(c.zoom==1 && c.automatic);

    Pixel target={258,98};
    Coordinate saved=map.unproject(target);
    c.manualZoom(1,target,true);
    assert(c.zoom==2 && !c.automatic && c.focus.x==258);
    c.follow(greenPoint,0,true);
    assert(c.zoom==2);
    Gesture finger;
    finger.begin({240,87},c);
    assert(!finger.move({243,91},c)); // small contact jitter
    assert(finger.end(target) && target.x==258 && target.y==98);
    finger.begin({240,87},c);
    assert(finger.move({156,96},c));
    assert(!finger.end(target));
    assert(!finger.end(target)); // release after a header press
    auto dot=c.screen(target);
    assert(dot.x==156 && dot.y==96);
    assert(yards(saved,map.unproject(c.world(dot)))<1e-6);
    c.manualZoom(1,target,true);
    assert(c.zoom==4 && c.focus.x==258);
    c.manualZoom(1,target,true);
    assert(c.zoom==4);
    c.automatic=true;
    follow(85,4);
    CourseArt::Layer layer(map);
    for(int z : {1,2,4}) {
        c.zoom=z;
        c.centerOn(greenPoint);
        layer.apply(c);
        bool paintedCenter=false;
        Pixel flag=c.screen(greenPoint);
        for(int start=0;start<height;start+=47) {
            layer.draw(start,start+47,[&](CourseArt::Kind k,int a,int b,int row){
                assert(a>=0 && b<480 && a<=b && row>=start && row<start+47);
                if(k==CourseArt::Kind::green && row==flag.y && a<=flag.x && b>=flag.x)
                    paintedCenter=true;
            });
        }
        assert(paintedCenter);
        for(Pixel p : {Pixel{0,0},Pixel{130,75},Pixel{479,173}}) {
            Pixel v=c.screen(map.project(map.unproject(c.world(p))));
            assert(std::abs(v.x-p.x)<1e-5 && std::abs(v.y-p.y)<1e-5);
        }
    }
    c.automatic=false;
    c.follow({0,0},0,false);
    assert(c.zoom==4);
    c.manualZoom(-1,target,false); c.manualZoom(-1,target,false);
    assert(c.zoom==1 && c.focus.x==middle.x);
    finger.begin({100,80},c);
    finger.move({165,90},c);
    assert(!finger.end(target));
    assert(yards(saved,map.unproject(target))<1e-6);
    std::cout << "Camera, clipping, input and GPS loss checks passed.\n";
}

#include <cassert>
#include <cmath>
#include <iostream>
#include "HoleMap.h"
#include "CourseLayer.h"
#include "camera_checks.h"
#include "courses/JonesCreek.h"

int main() {
    using namespace HoleMap;
    const auto& h = JonesCreek::HOLE_8;
    Projection map(h);
    testCamera(map);
    const Pixel tee = map.project(h.whiteTee);
    const Pixel center = map.project(h.green.center);
    assert(std::abs(tee.x-68)<1e-6 && std::abs(tee.y-98)<1e-6);
    assert(std::abs(center.x-448)<1e-6 && std::abs(center.y-98)<1e-6);

    // Exercise both axes, including taps away from the centerline.
    for (int x : {0, 68, 258, 448, 479}) {
        for (int y : {0, 77, 98, 187}) {
            const Pixel p = map.project(map.unproject({double(x), double(y)}));
            assert(std::abs(p.x-x)<1e-6 && std::abs(p.y-y)<1e-6);
        }
    }
    assert(map.project(h.green.front).x < center.x && map.project(h.green.back).x > center.x);
    const Coordinate target = map.unproject({258,98});
    const double leg1 = yards(h.whiteTee,target);
    const double leg2 = yards(target,h.green.center);
    assert(std::abs(leg1-243.3)<0.01 && std::abs(leg2-243.3)<0.01);
    Coordinate player = h.whiteTee;
    for(int i=0; i<10; ++i) player=advance(player,h.green.center,12.16);
    assert(std::abs(yards(h.whiteTee,player)-121.6)<0.01);
    assert(std::abs(yards(player,target)-121.7)<0.01);
    assert(yards(advance(player,h.green.center,500),h.green.center)<0.001);
    // Exercise the firmware rasterizer using the four 47-row screen strips.
    using CourseArt::Kind;
    CourseArt::Layer layer(map);
    static unsigned char image[188][480]={};
    for (int first=0; first<188; first+=47) {
        layer.draw(first,first+47,[&](Kind k,int a,int b,int row) {
            assert(a>=0 && a<=b && b<480 && row>=first && row<first+47);
            for(int x=a;x<=b;++x) image[row][x]=1+int(k);
        });
    }
    assert(image[98][68]==1+int(Kind::tee));
    assert(image[98][448]==1+int(Kind::green));
    assert(image[86][260]==1+int(Kind::fairway));
    assert(image[104][433]==1+int(Kind::bunker));
    assert(image[0][0]==0);
    std::cout << "OSM layer and strip bounds passed. ";
    std::cout << "Map checks passed. Midpoint legs " << leg1 << ", " << leg2
              << " yd. After ten moves " << yards(player,target) << " yd to target.\n";
}

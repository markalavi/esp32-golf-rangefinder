#include "Hazard.h"
#include "courses/JonesCreek.h"
#include <cassert>
#include <cmath>
#include <iostream>

using HoleMap::Pixel;
using Hazard::intersect;

void checkShape() {
    const Pixel box[]={{10,-2},{20,-2},{20,2},{10,2}};
    auto shoot=[&](Pixel from,Pixel to){return intersect(box,4,from,to);};
    auto full=shoot({0,0},{30,0});
    assert(full.hit && full.start==10 && full.end==20 && full.covered==10);
    assert(!shoot({0,0},{8,0}).hit);
    assert(!shoot({0,0},{10,0}).hit);
    assert(shoot({0,0},{15,0}).end==20);
    assert(!shoot({0,0},{0,0}).hit);
    assert(!shoot({0,0},{-30,0}).hit);
    assert(!shoot({0,-2},{30,-2}).hit);
    assert(!shoot({0,0},{30,6}).hit);
    assert(!shoot({10,0},{0,0}).hit);
    auto inside=shoot({15,0},{30,0});
    assert(inside.hit && inside.start==0 && inside.end==5);
    auto reverse=shoot({35,0},{0,0});
    assert(reverse.start==15 && reverse.end==25);
    const Pixel diamond[]={{2,0},{4,-1},{6,0},{4,1}};
    auto vertex=intersect(diamond,4,{0,0},{10,0});
    assert(vertex.start==2 && vertex.end==6);
}

void checkConcave() {
    const Pixel u[]={{2,0},{8,0},{8,3},{6,3},{6,1},{4,1},{4,3},{2,3}};
    auto gap=intersect(u,8,{0,2},{5,2});
    assert(gap.start==2 && gap.end==4);
    auto both=intersect(u,8,{0,2},{7,2});
    assert(both.start==2 && both.end==8 && both.covered==4);
}

void checkHole8() {
    const auto& h=JonesCreek::HOLE_8;
    HoleMap::Projection proj(h);
    auto player=h.whiteTee;
    Pixel tee=proj.project(player),center=proj.project(h.green.center),sand{};
    assert(Hazard::bunkerPoint(proj,sand));
    auto edge=Hazard::measure(proj,tee,center);
    assert(edge.hit && edge.covered>0 && edge.covered<2);
    assert(!Hazard::measure(proj,tee,{258,98}).hit);
    auto far=Hazard::measure(proj,tee,sand);
    assert(far.hit && far.type==Hazard::Type::Sand);
    assert(std::abs(far.front-462.59)<0.01 && std::abs(far.carry-472.37)<0.01);
    for(int i=0;i<33;++i) player=HoleMap::advance(player,h.green.center,12.16);
    auto near=Hazard::measure(proj,proj.project(player),sand);
    assert(near.hit && std::abs(near.front-61.80)<0.01);
    assert(std::abs(near.carry-71.59)<0.01);
}

int main() {
    checkShape();
    checkConcave();
    checkHole8();
    std::cout<<"Hazard tests passed (geometry, concave crossings, Hole 8)\n";
}

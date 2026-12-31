#include <initializer_list>
#include "CourseLayer.h"
#include "Hazard.h"
#include "Round.h"
#include <cassert>
#include <cstdio>

using namespace HoleMap;

static void checkCamera(const GolfHole& hole,const Projection& proj) {
    Camera camera;
    camera.green=proj.green();
    double full=yards(hole.whiteTee,hole.green.center);
    for(int step=0;step<=100;++step) {
        Coordinate player=advance(hole.whiteTee,hole.green.center,step*full/100);
        Pixel world=proj.project(player);
        camera.follow(world,yards(player,hole.green.center),true);
        assert(Camera::visible(camera.screen(world)));
        assert(Camera::visible(camera.screen(camera.green)));
    }
    assert(camera.zoom==4);
    camera.follow({},0,false);
    assert(camera.zoom==1);

    Pixel aim{};
    Gesture finger;
    finger.begin({238,87},camera);
    assert(finger.end(aim));
    const Coordinate saved=proj.unproject(aim);
    for(int zoom:{2,4}) {
        camera.manualZoom(1,aim,true);
        assert(camera.zoom==zoom && !camera.automatic);
        finger.begin({220,80},camera);
        assert(finger.move({185,90},camera));
        assert(!finger.end(aim));
        assert(yards(proj.unproject(camera.world(camera.screen(aim))),saved)<1e-5);
    }
}

static void checkLayer(const Projection& proj,CourseArt::Layer& layer) {
    using namespace CourseArt;
    const auto& data=holes[proj.holeNumber()-1];
    assert(data.vertices<=maxVertices);
    assert(data.base+data.vertices<=sizeof(points)/sizeof(points[0]));
    assert(data.first+data.count<=sizeof(rings)/sizeof(rings[0]));
    for(unsigned i=0;i<data.count;++i) {
        const auto& ring=rings[data.first+i];
        assert(ring.start>=data.base && ring.start+ring.count<=data.base+data.vertices);
        assert(ring.count<=maxRing);
        if(ring.kind==Kind::water || ring.kind==Kind::stream) continue;
        for(unsigned j=0;j<ring.count;++j) {
            auto point=points[ring.start+j];
            Pixel p=proj.project({point.lat*1e-7,point.lon*1e-7});
            assert(Camera::visible(p));
        }
    }
    layer.load(proj);
    Camera c;
    c.green=proj.green();
    for(int z:{1,2,4}) {
        c.zoom=z;
        c.centerOn(c.green);
        layer.apply(c);
        Pixel pin=c.screen(c.green);
        bool painted=false;
        for(int y=0;y<height;y+=47) {
            layer.draw(y,y+47,[&](Kind kind,int a,int b,int row) {
                assert(a>=0 && a<=b && b<480 && row>=y && row<y+47);
                assert(kind!=Kind::route && kind!=Kind::stream);
                if(kind==Kind::green && row==pin.y && a<=pin.x && b>=pin.x)
                    painted=true;
            });
        }
        assert(painted);
    }
}

int main() {
    Round::Session session;
    CourseArt::Layer layer(Projection{session.hole()});
    unsigned bunkers=0,water=0;
    for(int i=1;i<=Round::count;++i) {
        session.number=i;
        const auto h=session.hole();
        Projection proj(h);
        assert(proj.holeNumber()==i);
        assert(yards(proj.unproject(proj.green()),h.green.center)<1e-5);
        assert(yards(proj.unproject(proj.project(h.whiteTee)),h.whiteTee)<1e-5);
        checkCamera(h,proj);
        checkLayer(proj,layer);
        Pixel tee=proj.project(h.whiteTee),aim{};
        auto direct=Hazard::measure(proj,tee,proj.green());
        if(direct.hit && direct.type==Hazard::Type::Water) ++water;
        if(i==2) {
            assert(direct.hit && direct.type==Hazard::Type::Water);
            assert(std::floor(direct.front)==145 && std::ceil(direct.carry)==191);
            assert(!Hazard::measure(proj,tee,proj.project(advance(h.whiteTee,h.green.center,120))).hit);
        }
        unsigned count=0;
        const auto& data=CourseArt::holes[i-1];
        for(unsigned j=0;j<data.count;++j)
            if(CourseArt::rings[data.first+j].kind==CourseArt::Kind::bunker) ++count;
        for(unsigned j=0;j<count;++j) {
            assert(Hazard::bunkerPoint(proj,aim,j));
            auto hit=Hazard::measure(proj,tee,aim);
            assert(hit.hit && hit.front>=0 && hit.carry>hit.front);
            ++bunkers;
        }
        assert(!Hazard::bunkerPoint(proj,aim,count));
    }
    session.number=1;
    checkLayer(Projection(session.hole()),layer);
    assert(bunkers==40 && water==4);
    printf("18 detailed maps, %u bunker aims and %u tee-to-center water crossings passed.\n",bunkers,water);
}

#pragma once
#include "MapCamera.h"
#include "courses/Details.h"

// Project once. Paint inclusive spans into a TFT strip or a host test buffer.
namespace CourseArt {
class Layer {
    struct XY { float x,y; };
    XY original[maxVertices];
    XY screen[maxVertices];
    const Geometry* data=nullptr;
public:
    explicit Layer(const HoleMap::Projection& proj) { load(proj); }
    void load(const HoleMap::Projection& proj) {
        const Geometry* next=&holes[proj.holeNumber()-1];
        if(data==next) return;
        data=next;
        for(unsigned i=0;i<data->vertices;++i) {
            const auto& p=points[data->base+i];
            auto q=proj.project({p.lat * 1e-7,p.lon * 1e-7});
            original[i]=screen[i]=XY{float(q.x),float(q.y)};
        }
    }

    // Transform vertices before rasterizing to preserve detail at 4x.
    void apply(const HoleMap::Camera& camera) {
        for(unsigned i=0;i<data->vertices;++i) {
            auto p=camera.screen({original[i].x,original[i].y});
            screen[i]={float(p.x),float(p.y)};
        }
    }

    // Open polylines have no far bank and must never be filled as polygons.
    template<class Draw>
    void lines(Draw draw) const {
        for(unsigned k=0;k<data->count;++k) {
            const Ring& ring=rings[data->first+k];
            if(ring.kind!=Kind::route && ring.kind!=Kind::stream) continue;
            const XY* v=screen+(ring.start-data->base);
            for(unsigned j=1;j<ring.count;++j)
                draw(ring.kind,v[j-1].x,v[j-1].y,v[j].x,v[j].y);
        }
    }

    template<class Paint>
    void draw(int firstRow, int endRow, Paint paint) const {
        float crossings[maxRing];
        for(unsigned k=0;k<data->count;++k) {
            const Ring& ring=rings[data->first+k];
            if(ring.kind==Kind::route || ring.kind==Kind::stream) continue;
            const XY* v=screen+(ring.start-data->base);
            for(int row=firstRow;row<endRow;++row) {
                const float y=row+0.5f;
                unsigned count=0;
                // Half-open edge rule avoids double counting shared vertices.
                XY a=v[ring.count-1];
                for(unsigned j=0;j<ring.count;++j) {
                    const XY b=v[j];
                    if((a.y>y)!=(b.y>y)) {
                        float x=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y);
                        unsigned k=count++;
                        while(k && crossings[k-1]>x) {
                            crossings[k]=crossings[k-1];
                            --k;
                        }
                        crossings[k]=x;
                    }
                    a=b;
                }
                for(unsigned j=1;j<count;j+=2) {
                    int x0=int(crossings[j-1]+0.5f);
                    int x1=int(crossings[j]+0.5f)-1;
                    if(x0<0) x0=0;
                    if(x1>479) x1=479;
                    if(x0<=x1) paint(ring.kind, x0, x1, row);
                }
            }
        }
    }
};
}

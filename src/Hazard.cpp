#include "Hazard.h"
#include "courses/Details.h"
#include <algorithm>
#include <cmath>

namespace Hazard {
namespace {
constexpr double eps=1e-8;
using CourseArt::maxRing;
Pixel diff(Pixel a,Pixel b) { return {a.x-b.x,a.y-b.y}; }
Pixel offset(Pixel a,Pixel v,double t) {return {a.x+v.x*t,a.y+v.y*t};}
double dot(Pixel a,Pixel b) { return a.x*b.x+a.y*b.y; }
double cross(Pixel a,Pixel b) { return a.x*b.y-a.y*b.x; }
double length(Pixel a) {return std::sqrt(dot(a,a));}

// Boundary alone has no sand depth. Split at all vertices before classifying.
bool interior(const Pixel* poly, size_t n, Pixel q) {
    bool inside=false;
    for(size_t i=0,j=n-1;i<n;j=i++) {
        Pixel a=poly[j],b=poly[i],v=diff(b,a);
        if(std::abs(cross(v,diff(q,a)))<=eps && dot(diff(q,a),diff(q,b))<=eps)
            return false;
        if((a.y>q.y)!=(b.y>q.y) && q.x<a.x+v.x*(q.y-a.y)/v.y)
            inside=!inside;
    }
    return inside;
}
void vertices(const HoleMap::Projection& projection,CourseArt::Ring ring,Pixel* poly) {
    for(size_t i=0;i<ring.count;++i) {
        const auto& p=CourseArt::points[ring.start+i];
        poly[i]=projection.project({p.lat*1e-7,p.lon*1e-7});
    }
}
}

Crossing intersect(const Pixel* ring,size_t n,Pixel player,Pixel aim) {
    Crossing hit;
    Pixel v=diff(aim,player);
    double range=length(v);
    if(n<3 || n>maxRing || range<=eps) return hit;
    v={v.x/range,v.y/range};

    // One start vertex OR one strict crossing per edge. Include t=0 so an
    // inside start gets zero front distance. Ignore everything behind us.
    double cuts[maxRing+1]={0};
    size_t count=1;
    for(size_t i=0;i<n;++i) {
        Pixel a=diff(ring[i],player),b=diff(ring[(i+1)%n],player);
        double u=cross(v,a),w=cross(v,b),t;
        if(std::abs(u)<=eps) t=dot(a,v);
        else if((u>eps && w< -eps)||(u< -eps && w>eps))
            t=dot(offset(a,diff(b,a),u/(u-w)),v);
        else continue;
        if(t>eps) cuts[count++]=t;
    }
    std::sort(cuts,cuts+count);
    // Only include portions entered before the target. For an aim in sand
    // continue to that interval's far edge. Use the last reached exit on a
    // concave ring. Never add a separate hazard beyond a layup point.
    for(size_t i=1;i<count;++i) {
        double a=cuts[i-1],b=cuts[i];
        if(b-a<=eps) continue;
        if(a>=range-eps && !(hit.hit && std::abs(a-hit.end)<eps)) break;
        if(!interior(ring,n,offset(player,v,(a+b)*0.5))) continue;
        if(!hit.hit) hit.start=a;
        hit.hit=true;
        hit.end=b;
        hit.covered+=b-a;
    }
    return hit;
}

Reading measure(const HoleMap::Projection& projection,Pixel player,Pixel aim) {
    Reading nearest;
    Pixel poly[maxRing];
    double best=1e30;
    const auto& data=CourseArt::holes[projection.holeNumber()-1];
    for(unsigned i=0;i<data.count;++i) {
        const auto& ring=CourseArt::rings[data.first+i];
        if(ring.kind!=CourseArt::Kind::bunker && ring.kind!=CourseArt::Kind::water) continue;
        vertices(projection,ring,poly);
        const auto hit=intersect(poly,ring.count,player,aim);
        if(!hit.hit || hit.start>=best) continue;
        best=hit.start;
        Pixel v=diff(aim,player);
        double d=length(v);
        nearest.hit=true;
        nearest.type=ring.kind==CourseArt::Kind::bunker?Type::Sand:Type::Water;
        nearest.entry=offset(player,v,hit.start/d);
        nearest.exit=offset(player,v,hit.end/d);
        auto origin=projection.unproject(player);
        nearest.front=HoleMap::yards(origin,projection.unproject(nearest.entry));
        nearest.carry=HoleMap::yards(origin,projection.unproject(nearest.exit));
        nearest.covered=hit.covered/projection.pixelsPerYard();
    }
    return nearest;
}

bool bunkerPoint(const HoleMap::Projection& projection,Pixel& out,unsigned index) {
    // A polygon centroid can be outside a
    // concave shape. Choose an interior point away from its edges instead.
    Pixel poly[maxRing];
    const auto& data=CourseArt::holes[projection.holeNumber()-1];
    for(unsigned k=0;k<data.count;++k) {
        const auto& r=CourseArt::rings[data.first+k];
        if(r.kind!=CourseArt::Kind::bunker) continue;
        if(index) { --index; continue; }
        vertices(projection,r,poly);
        Pixel lo=poly[0],hi=poly[0];
        for(unsigned i=1;i<r.count;++i) {
            lo.x=std::min(lo.x,poly[i].x); lo.y=std::min(lo.y,poly[i].y);
            hi.x=std::max(hi.x,poly[i].x); hi.y=std::max(hi.y,poly[i].y);
        }
        double best=-1;
        for(int y=1;y<16;++y) for(int x=1;x<16;++x) {
            Pixel q={lo.x+(hi.x-lo.x)*x/16.,lo.y+(hi.y-lo.y)*y/16.};
            if(!interior(poly,r.count,q)) continue;
            double closest=1e30;
            for(unsigned i=0;i<r.count;++i) {
                Pixel a=poly[i],v=diff(poly[(i+1)%r.count],a);
                double len2=dot(v,v);
                double t=len2>0?dot(diff(q,a),v)/len2:0;
                Pixel delta=diff(q,offset(a,v,std::max(0.,std::min(1.,t))));
                closest=std::min(closest,dot(delta,delta));
            }
            if(closest>best) { best=closest; out=q; }
        }
        return best>0;
    }
    return false;
}
}

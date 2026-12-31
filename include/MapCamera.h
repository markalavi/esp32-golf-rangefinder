#pragma once
#include "HoleMap.h"
#include <cmath>

namespace HoleMap {
// All persistent locations use unzoomed map coordinates. The camera never
// changes the projection or the geographic point used for a distance.
constexpr int mapRows=174; // reserve last 14 rows for OSM credit
constexpr Pixel greenPoint={centerX,axisY};
constexpr Pixel middle={240,87};

struct Camera {
    int zoom=1;
    bool automatic=true;
    Pixel focus=middle;
    Pixel green=greenPoint;

    Pixel screen(Pixel world) const {
        return {middle.x+(world.x-focus.x)*zoom,middle.y+(world.y-focus.y)*zoom};
    }
    Pixel world(Pixel view) const {
        return {focus.x+(view.x-middle.x)/zoom,focus.y+(view.y-middle.y)/zoom};
    }
    static bool visible(Pixel p) {
        return p.x>=0 && p.x<480 && p.y>=0 && p.y<mapRows;
    }
    void centerOn(Pixel p) {
        // Allow high zoom to reach either edge of a dogleg.
        if (zoom==1) { focus=middle; return; }
        focus.x=std::fmax(0,std::fmin(479,p.x));
        focus.y=std::fmax(0,std::fmin(173,p.y));
    }
    void manualZoom(int direction, Pixel target, bool selected) {
        int next=direction>0 ? zoom*2 : zoom/2;
        if(next<1 || next>4) return;
        Pixel anchor=focus;
        if (direction>0) {
            if(selected && visible(screen(target))) anchor=target;
            else if(zoom==1) anchor=green;
        }
        automatic=false;
        zoom=next;
        centerOn(anchor);
    }
    // Use different entry and exit distances to avoid oscillating near a cutoff.
    void follow(Pixel player, double remaining, bool valid) {
        if (!automatic) return;
        if (!valid || !visible(player)) { zoom=1; focus=middle; return; }
        int desired=remaining <= (zoom==4?110:95) ? 4 :
                    remaining <= (zoom>=2?240:220) ? 2 : 1;
        // Reduce magnification for shots well to the side of the green.
        const double lateral=std::abs(player.y-green.y);
        const double along=std::abs(player.x-green.x);
        while(desired>1 && (lateral*desired > (zoom>=desired ? 120 : 108) ||
                           along*desired > (zoom>=desired ? 438 : 420))) desired/=2;
        // At high zoom keep the green, player and landing area in view.
        Pixel aim={(player.x+green.x)/2,(player.y+green.y)/2};
        if(desired!=zoom || std::abs(aim.x-focus.x)*desired>=5 ||
           std::abs(aim.y-focus.y)*desired>=5) {
            zoom=desired;
            centerOn(aim);
        }
    }
};

// One touch is either a tap, or a pan. Defer selection until confirmed release.
struct Gesture {
    bool down=false, dragging=false;
    Pixel start={},initial={},touchWorld={};
    void begin(Pixel p, const Camera& camera) {
        down=true; dragging=false; start=p; initial=camera.focus;
        touchWorld=camera.world(p);
    }
    bool move(Pixel p, Camera& camera) {
        if(!down) return false;
        double dx=p.x-start.x, dy=p.y-start.y;
        if(!dragging && dx*dx+dy*dy < 100) return false;
        dragging=true;
        if(camera.zoom==1) return false;
        Pixel before=camera.focus;
        camera.automatic=false;
        camera.centerOn({initial.x-dx/camera.zoom,initial.y-dy/camera.zoom});
        return before.x!=camera.focus.x || before.y!=camera.focus.y;
    }
    bool end(Pixel& target) {
        const bool tap=down && !dragging;
        if(tap) target=touchWorld;
        down=dragging=false;
        return tap;
    }
};
}

#include "MapDisplay.h"
#include "Display.h"
#include "CourseLayer.h"
#include <cmath>
#include <cstdio>

extern Adafruit_HX8357 tft; // Existing SPI display in Display.cpp

namespace HoleMap {
namespace {
constexpr uint16_t bg=0x0841, white=0xffff, mint=0xa7ef, yellow=0xff04;
constexpr uint16_t rough=0x0985;
constexpr int stripH=47;
static_assert(height % stripH == 0, "Use full strips");
Pixel cursor={centerX,axisY};
bool selected=false, dirty=true, lastValid=false;
int lastX=0, lastY=0, lastDistance=-1;

void label(int x,int y,int size,uint16_t color,const char* s) {
    tft.setTextColor(color);
    tft.setTextSize(size);
    tft.setCursor(x,y);
    tft.print(s);
}

uint16_t terrainColor(CourseArt::Kind layer) {
    using CourseArt::Kind;
    switch(layer) {
        case Kind::tee: return 0xe777;
        case Kind::fairway: return 0x3ccc;
        case Kind::apron: return 0x34ed;
        case Kind::green: return 0xa6ee;
        case Kind::bunker: return 0xff13;
        case Kind::water: return 0x4cfb;
    }
    return rough;
}
void dashed(Adafruit_GFX& g,int x,int y,int u,int v,uint16_t color) {
    int steps=(int)std::hypot(double(u-x),double(v-y));
    for (int i=0;i<steps;i+=8) {
        int j=(i+4<steps)?i+4:steps;
        g.drawLine(x+(u-x)*i/steps,y+(v-y)*i/steps,
                   x+(u-x)*j/steps,y+(v-y)*j/steps,color);
    }
}
Camera camera;
Gesture finger;
bool simulation=false;
bool headerDirty=true, dirtyFooter=true;
constexpr int plusX=273, minusX=213, autoX=333, centerButtonX=407;

void button(int x,int width,const char* text,uint16_t color,int textWidth) {
    tft.fillRoundRect(x,3,width,41,6,color);
    label(x+(width-textWidth)/2,16,2,white,text);
}
void controls() {
    button(minusX,55,"-",camera.zoom==1?0x2104:0x19ea,12);
    button(plusX,55,"+",camera.zoom==4?0x2104:0x19ea,12);
    button(autoX,69,"AUTO",camera.automatic?0x03e0:0x4208,48);
    tft.fillRect(87,0,123,47,bg);
    char title[20];
    snprintf(title,sizeof title,"HOLE 08 %dx",camera.zoom);
    label(90,5,2,white,title);
    label(90,29,1,simulation?yellow:mint,simulation?"SIM":"GPS");
    label(135,29,1,camera.automatic?mint:yellow,camera.automatic?"FOLLOW":"MANUAL");
    headerDirty=false;
}
int rounded(double x) { return int(std::lround(x)); }

void drawMap(const Projection& proj,const GolfHole& h,Pixel player,bool onHole) {
    static GFXcanvas16 g(480,stripH);
    static CourseArt::Layer layer(proj);
    if (!g.getBuffer()) {
        label(15,112,2,yellow,"Map buffer unavailable");
        return;
    }
    layer.apply(camera);
    Pixel t=camera.screen(cursor), c=camera.screen(greenPoint);
    Pixel front=camera.screen(proj.project(h.green.front));
    Pixel back=camera.screen(proj.project(h.green.back));
    const int cx=rounded(c.x),cy=rounded(c.y),tx=rounded(t.x),ty=rounded(t.y);
    const int px=rounded(player.x),py=rounded(player.y);
    const double scale=proj.pixelsPerYard()*camera.zoom;
    const int step=100/camera.zoom;
    for(int offset=0; offset<height; offset+=stripH) {
        int y=-offset;
        g.fillScreen(rough);
        g.setTextWrap(false);
        g.setTextSize(1);
        g.setTextColor(mint);
        layer.draw(offset,offset+stripH,[&](CourseArt::Kind k,int x0,int x1,int row) {
            g.drawFastHLine(x0,row-offset,x1-x0+1,terrainColor(k));
        });
        // A dashed line still points toward a target outside the current view.
        if(selected) dashed(g,tx,y+ty,cx,y+cy,yellow);
        if(onHole) dashed(g,px,y+py,tx,y+ty,white);
        g.fillCircle(rounded(front.x),y+rounded(front.y),3,white);
        g.fillCircle(rounded(back.x),y+rounded(back.y),3,white);
        g.drawFastVLine(cx,y+cy-27,28,white);
        g.fillTriangle(cx,y+cy-28,cx+15,y+cy-23,cx,y+cy-17,0xf986);
        g.fillCircle(cx,y+cy,3,bg);
        if(onHole) {
            g.fillCircle(px,y+py,9,bg);
            g.fillCircle(px,y+py,8,white);
            g.fillCircle(px,y+py,6,0x125f);
        }
        if(selected) {
            g.drawCircle(tx,y+ty,10,bg);
            g.drawCircle(tx,y+ty,7,bg);
            g.drawCircle(tx,y+ty,9,yellow);
            g.drawCircle(tx,y+ty,8,yellow);
            g.drawFastHLine(tx-13,y+ty,27,yellow);
            g.drawFastVLine(tx,y+ty-13,27,yellow);
        }

        if(camera.zoom==1) {
            g.setCursor(12,y+9);
            g.print("JONES CREEK");
            for(int dist=100;dist<=300;dist+=100) {
                int dx=cx-rounded(dist*scale);
                g.drawFastVLine(dx,y+137,5,mint);
                g.setCursor(dx-9,y+146);
                g.print(dist);
            }
            g.setCursor(181,y+159);
            g.print("YARDS TO GREEN CENTER");
        } else {
            // Scale bar measures the same physical length anywhere on the map.
            int length=rounded(step*scale);
            g.fillRoundRect(4,y+4,length+52,18,3,bg);
            g.drawFastHLine(10,y+13,length+1,mint);
            g.drawFastVLine(10,y+10,7,mint);
            g.drawFastVLine(10+length,y+10,7,mint);
            g.setCursor(16+length,y+10);
            g.print(step); g.print(" yd");
        }
        g.fillRect(0,y+mapRows,480,height-mapRows,bg);
        g.setCursor(6,y+177);
        g.print("(c) OpenStreetMap contributors | openstreetmap.org/copyright");
        g.setCursor(382,y+177);
        g.print("GREEN APPROX.");
        tft.drawRGBBitmap(0,top+offset,g.getBuffer(),480,stripH);
    }
}
}

void open(bool simulated) {
    simulation=simulated;
    finger=Gesture{};
    dirtyFooter=true;
    dirty=headerDirty=true;
    tft.fillScreen(bg);
    button(3,80,"< BACK",0x4208,72);
    button(centerButtonX,70,"RESET",0x19ea,60);
}

void press(int x,int y) {
    if(y<top) {
        if(x>=centerButtonX) {
            selected=false;
            cursor=greenPoint;
            camera.automatic=true;
        } else if(x>=autoX) {
            camera.automatic=true;
        } else if(x>=minusX) {
            camera.manualZoom(x>=plusX?1:-1,cursor,selected);
        } else return;
        dirty=headerDirty=true;
    } else if(y<top+mapRows) {
        finger.begin({double(x),double(y-top)},camera);
    }
}
void move(int x,int y) {
    if(!finger.down) return;
    bool wasAuto=camera.automatic;
    if(finger.move({double(x),double(y-top)},camera)) dirty=true;
    if(wasAuto!=camera.automatic) headerDirty=true;
}
void release() {
    if(finger.end(cursor)) {
        selected=true;
        dirty=true;
    }
}

void render(const GolfHole& h,Coordinate player,bool valid) {
    static const Projection proj(h);
    Pixel world=valid?proj.project(player):Pixel{-1,-1};
    const int oldZoom=camera.zoom;
    const Pixel oldFocus=camera.focus;
    // Freeze automatic framing under the finger, even across a GPS update.
    if(!finger.down && camera.automatic)
        camera.follow(world,valid?yards(player,h.green.center):0,valid);
    if(oldZoom!=camera.zoom) headerDirty=true;
    if(oldZoom!=camera.zoom || oldFocus.x!=camera.focus.x || oldFocus.y!=camera.focus.y)
        dirty=true;
    if(headerDirty) controls();

    Pixel p=camera.screen(world);
    const bool onHole=valid && Camera::visible(world);
    const bool inside=onHole && Camera::visible(p);
    const int px=onHole?rounded(p.x):-1,py=onHole?rounded(p.y):-1;
    Coordinate target=selected?proj.unproject(cursor):h.green.center;
    const int d=valid?rounded(yards(player,target)):-1;
    const bool moved=px!=lastX || py!=lastY;
    if(!dirty && !moved && valid==lastValid && d==lastDistance) return;
    if(dirty || moved || valid!=lastValid) drawMap(proj,h,p,onHole);
    // Pan frames only need a footer redraw if distances or hints changed.
    static bool wasInside=false, wasTargetVisible=false, wasSelected=false;
    static int priorZoom=0, priorLeg=-1;
    const bool targetVisible=Camera::visible(camera.screen(cursor));
    const int leg=selected?rounded(yards(target,h.green.center)):-1;
    if (!dirtyFooter && d==lastDistance && leg==priorLeg && inside==wasInside &&
        targetVisible==wasTargetVisible && selected==wasSelected && camera.zoom==priorZoom) {
        lastX=px; lastY=py; lastValid=valid; dirty=false;
        return;
    }
    dirtyFooter=false;
    wasInside=inside; wasTargetVisible=targetVisible; wasSelected=selected;
    priorZoom=camera.zoom; priorLeg=leg;
    tft.fillRect(0,236,480,84,bg);
    label(12,245,2,white,selected?"TO TARGET":"TO CENTER");
    label(254,245,2,mint,selected?"TARGET TO CENTER":"TAP TO MEASURE");
    char buf[32];
    if(!valid) label(12,278,2,yellow,"NO GPS FIX");
    else {
        snprintf(buf,sizeof buf,"%d yd",d);
        label(12,272,d>99999?2:3,white,buf);
        if(!inside) label(12,306,1,yellow,onHole?"PLAYER OFF VIEW - USE AUTO":"PLAYER OFF MAP");
    }
    if(selected) {
        snprintf(buf,sizeof buf,"%d yd",leg);
        label(254,272,3,yellow,buf);
    } else label(254,279,1,white,camera.zoom==1?"Use + to zoom in":"Drag to pan");
    if(!targetVisible)
        label(254,306,1,yellow,selected?"TARGET OFF VIEW":"CENTER OFF VIEW");
    lastX=px; lastY=py; lastDistance=d; lastValid=valid; dirty=false;
}
}

#include "MapDisplay.h"
#include "Hazard.h"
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
Pixel cursor{};
int activeHole=0;
bool selected=false, dirty=true;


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
        case Kind::water:
        case Kind::stream: return 0x4cfb;
        case Kind::route: return 0x8776;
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
constexpr int bunkerX=365;
constexpr uint16_t sand=0xff13, orange=0xfc40;
// Zero means no bunker shortcut. Positive values are 1-based.
unsigned bunkerCount=0, bunkerIndex=0;
bool aimPending=false;
Hazard::Reading hazard;

// Project entry and exit only for drawing. Yardages never use screen pixels.
void hazardMarks(Adafruit_GFX& g,int y) {
    if(!hazard.hit) return;
    Pixel a=camera.screen(hazard.entry), b=camera.screen(hazard.exit);
    int x1=std::lround(a.x), y1=std::lround(a.y)+y;
    int x2=std::lround(b.x), y2=std::lround(b.y)+y;
    for(int offset=-1;offset<=1;++offset)
        g.drawLine(x1,y1+offset,x2,y2+offset,orange);
    g.fillCircle(x1,y1,4,bg);
    g.fillCircle(x1,y1,3,white);
    g.fillCircle(x2,y2,4,bg);
    g.fillCircle(x2,y2,3,orange);
}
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
    snprintf(title,sizeof title,"HOLE %02d %dx",activeHole,camera.zoom);
    label(90,5,2,white,title);
    label(90,29,1,simulation?yellow:mint,simulation?"SIM":"GPS");
    label(135,29,1,camera.automatic?mint:yellow,camera.automatic?"FOLLOW":"MANUAL");
    headerDirty=false;
}
int rounded(double x) { return int(std::lround(x)); }

void drawMap(const Projection& proj,const GolfHole& h,Pixel player,bool onHole) {
    const auto& layout=CourseArt::holes[proj.holeNumber()-1];
    static GFXcanvas16 g(480,stripH);
    static CourseArt::Layer layer(proj);
    if (!g.getBuffer()) {
        label(15,112,2,yellow,"Map buffer unavailable");
        return;
    }
    layer.load(proj);
    layer.apply(camera);
    Pixel t=camera.screen(cursor), c=camera.screen(camera.green);
    Pixel front=camera.screen(proj.project(h.green.front));
    Pixel back=camera.screen(proj.project(h.green.back));
    const int cx=rounded(c.x),cy=rounded(c.y),tx=rounded(t.x),ty=rounded(t.y);
    const int px=rounded(player.x),py=rounded(player.y);
    const double scale=proj.pixelsPerYard()*camera.zoom;
    int step=100/camera.zoom;
    if(step*scale>175) step=camera.zoom==1?50:(camera.zoom==2?25:10);
    for(int offset=0; offset<height; offset+=stripH) {
        int y=-offset;
        g.fillScreen(rough);
        g.setTextWrap(false);
        g.setTextSize(1);
        g.setTextColor(mint);
        layer.draw(offset,offset+stripH,[&](CourseArt::Kind k,int x0,int x1,int row) {
            g.drawFastHLine(x0,row-offset,x1-x0+1,terrainColor(k));
        });
        layer.lines([&](CourseArt::Kind k,float a,float b,float u,float v) {
            if(k==CourseArt::Kind::stream) {
                g.drawLine(rounded(a),rounded(b)+y,rounded(u),rounded(v)+y,terrainColor(k));
                g.drawLine(rounded(a),rounded(b)+y+1,rounded(u),rounded(v)+y+1,terrainColor(k));
            } else if(!selected && camera.zoom==1) {
                dashed(g,rounded(a),rounded(b)+y,rounded(u),rounded(v)+y,terrainColor(k));
            }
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

        hazardMarks(g,y);
        if(camera.zoom==1 && layout.ruler) {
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
        g.print(layout.provisional?"GREEN APPROX.":"EST. YARDAGES");
        tft.drawRGBBitmap(0,top+offset,g.getBuffer(),480,stripH);
    }
}
}

void resetHole() {
    activeHole=0;
    finger=Gesture{};
    camera=Camera{};
    selected=aimPending=false;
    bunkerCount=bunkerIndex=0;
    hazard={};
    headerDirty=dirty=dirtyFooter=true;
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
            selected=aimPending=false;
            bunkerIndex=0;
            dirtyFooter=true;
            cursor=camera.green;
            camera.automatic=true;
        } else if(x>=autoX) {
            camera.automatic=true;
        } else if(x>=minusX) {
            camera.manualZoom(x>=plusX?1:-1,cursor,selected);
        } else return;
        dirty=headerDirty=true;
    } else if(y<top+mapRows) {
        finger.begin({double(x),double(y-top)},camera);
    } else if(y>=240 && x>=bunkerX && bunkerCount) {
        // Cycle all mapped bunkers, then restore the green center.
        bunkerIndex=(bunkerIndex+1)%(bunkerCount+1);
        selected=aimPending=bunkerIndex!=0;
        if(!selected) cursor=camera.green;
        dirtyFooter=dirty=true;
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
        bunkerIndex=0;
        aimPending=false;
        dirtyFooter=true;
        selected=true;
        dirty=true;
    }
}

namespace {
void metric(int x,const char* title,int value,uint16_t color) {
    label(x,244,2,color,title);
    char number[18];
    if(value<0) snprintf(number,sizeof number,"---");
    else snprintf(number,sizeof number,"%d",value);
    label(x,266,value>9999?2:3,color,number);
}
void footer(bool valid,bool onHole,bool inside,bool visible,int distance,int remaining) {
    tft.fillRect(0,236,480,84,bg);
    if(bunkerCount) {
        tft.fillRoundRect(bunkerX,244,110,66,7,bunkerIndex?0x19ea:0x4208);
        if(!bunkerIndex) label(384,269,2,sand,"BUNKER");
        else {
            char index[20];
            snprintf(index,sizeof index,"SAND %u/%u",bunkerIndex,bunkerCount);
            label(393,254,1,sand,index);
            if(bunkerIndex==bunkerCount) label(384,276,2,white,"CENTER");
            else label(396,276,2,white,"NEXT");
        }
    }
    char note[64];
    const char* name=hazard.type==Hazard::Type::Sand?"BUNKER":"WATER";
    if(hazard.hit) {
        metric(8,selected?"TARGET":"CENTER",distance,white);
        metric(124,"FRONT",int(std::floor(hazard.front)),white);
        metric(242,"CARRY",int(std::ceil(hazard.carry)),orange);
        const char* flag=hazard.front==0?"AT/IN":(hazard.covered<2?"EDGE":"");
        snprintf(note,sizeof note,"%s %s  /  EST YD",name,flag);
        label(8,296,1,sand,note);
        if(selected) {
            snprintf(note,sizeof note,"TARGET TO CENTER %d YD",remaining);
            label(195,296,1,mint,note);
        }
    } else {
        metric(8,selected?"TO TARGET":"TO CENTER",distance,white);
        if(selected) metric(185,"TO CENTER",remaining,mint);
        else {
            label(178,246,2,mint,"TAP TO AIM");
            label(178,273,1,white,camera.zoom==1?"Use + to zoom":"Drag to pan");
        }
        label(8,296,1,mint,"DISTANCES IN YARDS");
    }
    if(!valid) label(8,308,1,yellow,"NO GPS FIX");
    else if(!inside) label(8,308,1,yellow,onHole?"PLAYER OFF VIEW - AUTO":"PLAYER OFF MAP");
    else if(hazard.hit && hazard.covered<2) label(8,308,1,yellow,"NARROW CROSSING - VERIFY");
    if(!visible) label(195,308,1,yellow,selected?"TARGET OFF VIEW":"CENTER OFF VIEW");
}
}

void render(const GolfHole& h,Coordinate player,bool valid) {
    const Projection proj(h);
    const bool switched=activeHole!=h.holeNumber;
    if(switched) {
        resetHole();
        activeHole=h.holeNumber;
        cursor=camera.green=proj.green();
        const auto& data=CourseArt::holes[activeHole-1];
        for(unsigned i=0;i<data.count;++i)
            if(CourseArt::rings[data.first+i].kind==CourseArt::Kind::bunker) ++bunkerCount;
    }
    if(aimPending) {
        if(!Hazard::bunkerPoint(proj,cursor,bunkerIndex-1)) {
            bunkerIndex=0;
            cursor=camera.green;
            selected=false;
        }
        aimPending=false;
    }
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

    Coordinate target=selected?proj.unproject(cursor):h.green.center;
    // Recompute only on position, aim or fix changes. A subpixel GPS change
    // can move a line on or off the lip, even when rounded yardages agree.
    static bool hadFix=false;
    static Pixel priorOrigin{}, priorAim{};
    bool changed=switched || valid!=hadFix ||
        priorOrigin.x!=world.x || priorOrigin.y!=world.y ||
        priorAim.x!=cursor.x || priorAim.y!=cursor.y;
    if(!dirty && !changed) return;
    if(changed) {
        hazard=onHole?Hazard::measure(proj,world,cursor):Hazard::Reading{};
        priorOrigin=world; priorAim=cursor; hadFix=valid;
    }
    drawMap(proj,h,p,onHole);
    const bool targetVisible=Camera::visible(camera.screen(cursor));
    static bool oldInside=false, oldVisible=false;
    static int footerZoom=0;
    if(changed || dirtyFooter || inside!=oldInside || oldVisible!=targetVisible ||
       camera.zoom!=footerZoom) {
        const int d=valid?rounded(yards(player,target)):-1;
        const int leg=selected?rounded(yards(target,h.green.center)):-1;
        footer(valid,onHole,inside,targetVisible,d,leg);
        oldInside=inside; oldVisible=targetVisible; footerZoom=camera.zoom;
    }
    dirtyFooter=dirty=false;
}
}

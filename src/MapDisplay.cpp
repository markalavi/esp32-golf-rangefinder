#include "MapDisplay.h"
#include "Display.h"
#include <cmath>
#include <cstdio>

extern Adafruit_HX8357 tft; // Existing SPI display in Display.cpp

namespace HoleMap {
namespace {
constexpr uint16_t bg=0x0841, white=0xffff, mint=0xa7ef, yellow=0xff04;
constexpr uint16_t rough=0x01e7, fringe=0x032a, grass=0x044d;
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

// Artistic context only. These shapes never supply distance inputs.
struct Slice {int x,y,r;};
const Slice fairway[]={
    {132,91,4},{139,91,16},{156,92,23},{184,92,21},
    {219,94,16},{249,93,17},{276,96,21},{302,99,20},
    {334,103,22},{359,103,19},{377,100,14},{385,99,3}
};
void turf(Adafruit_GFX& g,int y,int margin,uint16_t color) {
    for (unsigned i=1; i<sizeof(fairway)/sizeof(fairway[0]); ++i) {
        Slice a=fairway[i-1], b=fairway[i];
        for (int x=a.x;x<b.x;++x) {
            int mid=a.y+(x-a.x)*(b.y-a.y)/(b.x-a.x);
            int r=a.r+(x-a.x)*(b.r-a.r)/(b.x-a.x)+margin;
            g.drawFastVLine(x,y+mid-r,2*r+1,color);
        }
    }
}
void dashed(Adafruit_GFX& g,int x,int y,int u,int v,uint16_t color) {
    int steps=(int)std::hypot(double(u-x),double(v-y));
    for (int i=0;i<steps;i+=8) {
        int j=(i+4<steps)?i+4:steps;
        g.drawLine(x+(u-x)*i/steps,y+(v-y)*i/steps,
                   x+(u-x)*j/steps,y+(v-y)*j/steps,color);
    }
}
void drawMap(const Projection& proj,const GolfHole& h,int px,int py,bool inside) {
    // Four strips keep the buffer below 46 KiB instead of a full screen.
    static GFXcanvas16 g(480,stripH);
    if (!g.getBuffer()) {
        label(15,112,2,yellow,"Map buffer unavailable");
        return;
    }
    const int tx=(int)cursor.x, ty=(int)cursor.y;
    Pixel front=proj.project(h.green.front), back=proj.project(h.green.back);
    for(int offset=0;offset<height;offset+=stripH) {
        int y=-offset;
        g.fillScreen(rough);
        g.setTextWrap(false);
        g.setTextSize(1);
        g.setTextColor(mint);
        g.setCursor(12,y+10);
        g.print("WHITE TEE > GREEN    /    SCHEMATIC");
        turf(g,y,12,fringe);
        turf(g,y,0,grass);
        g.fillRoundRect(left-9,y+axisY-5,18,10,3,white);
        g.fillCircle(centerX,y+axisY,19,fringe);
        g.fillCircle(centerX,y+axisY,14,0x66ae);
        for(int dist=100;dist<=300;dist+=100) {
            int dx=centerX-int(std::lround(dist*proj.pixelsPerYard()));
            g.drawFastVLine(dx,y+137,5,mint);
            g.setCursor(dx-9,y+147);
            g.print(dist);
        }
        g.setCursor(180,y+167);
        g.print("YARDS TO GREEN CENTER");
        if(selected) dashed(g,tx,y+ty,centerX,y+axisY,yellow);
        if(inside) dashed(g,px,y+py,tx,y+ty,white);
        g.fillCircle(std::lround(front.x),y+std::lround(front.y),2,white);
        g.fillCircle(std::lround(back.x),y+std::lround(back.y),2,white);
        g.drawFastVLine(centerX,y+axisY-27,28,white);
        g.fillTriangle(centerX,y+axisY-28,centerX+15,y+axisY-23,
                       centerX,y+axisY-17,0xf986);
        g.fillCircle(centerX,y+axisY,3,bg);
        if(inside) {
            g.fillCircle(px,y+py,7,white);
            g.fillCircle(px,y+py,5,0x125f);
        }
        if(selected) {
            g.drawCircle(tx,y+ty,9,yellow);
            g.drawCircle(tx,y+ty,8,yellow);
            g.drawFastHLine(tx-13,y+ty,27,yellow);
            g.drawFastVLine(tx,y+ty-13,27,yellow);
        }
        tft.drawRGBBitmap(0,top+offset,g.getBuffer(),480,stripH);
    }
}
}

void open(bool simulated) {
    dirty=true;
    tft.fillScreen(bg);
    tft.fillRoundRect(5,3,94,41,6,0x4208);
    label(15,16,2,white,"< BACK");
    label(117,16,2,white,"HOLE 08");
    label(226,16,2,simulated?yellow:mint,simulated?"SIM":"GPS");
    tft.fillRoundRect(363,3,112,41,6,0x19ea);
    label(383,16,2,white,"CENTER");
}

void tap(int x,int y) {
    if(x>=363 && y<top) {
        selected=false;
        cursor={centerX,axisY};
    } else if(y>=top && y<top+height) {
        selected=true;
        cursor={double(x),double(y-top)};
    } else return;
    dirty=true;
}

void render(const GolfHole& h, Coordinate player, bool valid) {
    static const Projection proj(h); // This screen is dedicated to Hole 8.
    int px=-1,py=-1;
    if(valid) {
        Pixel p=proj.project(player);
        px=std::lround(p.x);
        py=std::lround(p.y);
    }
    bool inside=valid && px>=0 && px<480 && py>=0 && py<height;
    Coordinate target=selected?proj.unproject(cursor):h.green.center;
    int d=valid?int(std::lround(yards(player,target))):-1;
    bool moved=px!=lastX || py!=lastY;
    if(!dirty && !moved && valid==lastValid && d==lastDistance) return;
    if(dirty || moved || valid!=lastValid) drawMap(proj,h,px,py,inside);
    if(dirty || d!=lastDistance || valid!=lastValid || moved) {
        tft.fillRect(0,236,480,84,bg);
        label(12,245,2,white,selected?"TO TARGET":"TO CENTER");
        label(254,245,2,mint,selected?"TARGET TO CENTER":"TAP TO MEASURE");
        char buf[32];
        if(!valid) label(12,278,2,yellow,"NO GPS FIX");
        else {
            snprintf(buf,sizeof buf,"%d yd",d);
            label(12,272,d>99999?2:3,white,buf);
            if(!inside) label(12,306,1,yellow,"PLAYER OFF MAP");
        }
        if(selected) {
            snprintf(buf,sizeof buf,"%.0f yd",yards(target,h.green.center));
            label(254,272,3,yellow,buf);
        } else label(254,279,1,white,"Blue dot = player");
    }
    lastX=px; lastY=py; lastDistance=d; lastValid=valid; dirty=false;
}
}

#include "RoundDisplay.h"
#include "courses/JonesCreek.h"
#include "courses/Overviews.h"
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <cmath>
#include <cstdio>
#include <cstring>

extern Adafruit_HX8357 tft;

namespace Round {
namespace {
constexpr uint16_t bg=0x08e4, panel=0x11e6, key=0x2229, lime=0xbf69,
                   white=0xffff, gray=0xb652, muted=0x6bce, lake=0x2c7a, sand=0xff13;
const auto *small=&FreeSansBold9pt7b, *medium=&FreeSansBold12pt7b,
           *large=&FreeSansBold18pt7b, *big=&FreeSansBold24pt7b;

void text(const char* s,int cx,int cy,uint16_t color,const GFXfont* font=small) {
    int16_t x,y;
    uint16_t w,h;
    tft.setFont(font);
    tft.setTextSize(1);
    tft.getTextBounds(s,0,0,&x,&y,&w,&h);
    tft.setTextColor(color);
    tft.setCursor(cx-x-w/2,cy-y-h/2);
    tft.print(s);
    tft.setFont(nullptr);
}
void button(Box b,const char* s,bool highlight=false,bool enabled=true) {
    tft.fillRoundRect(b.x,b.y,b.w,b.h,8,highlight?lime:key);
    text(s,b.x+b.w/2,b.y+b.h/2,highlight?bg:(enabled?white:muted));
}
void flag(Adafruit_GFX& g,int x,int y,int h) {
    g.drawFastVLine(x,y-h,h,white);
    g.drawFastVLine(x+1,y-h,h,white);
    g.fillTriangle(x+2,y-h,x+h*2/3,y-h*4/5,x+2,y-h*3/5,0xfac8);
}
void title(const char* s) {
    button(back,"< Back");
    text(s,175,24,white);
}
void home() {
    tft.fillRoundRect(16,56,448,120,14,panel);
    tft.fillCircle(381,122,44,0x2b49);
    tft.fillCircle(381,122,32,0x448b);
    tft.fillCircle(381,122,20,0x75af);
    tft.fillCircle(381,124,5,bg);
    flag(tft,380,124,56);
    text("Rangefinder",145,104,white,large);

    button(play,"Select course   >",true);
    text("GPS recording",111,285,gray);
}
}

void draw(const Session& session) {
    tft.fillScreen(bg);
    char buf[24];
    int n=session.number;
    switch(session.screen) {
    case Screen::HOME:
        text("Home",43,24,white);
        home();
        break;
    case Screen::COURSES:
        title("Courses");
        text("ON DEVICE",72,77,gray);
        tft.fillRoundRect(course.x,course.y,course.w,course.h,10,key);
        text(JonesCreek::COURSE_NAME,104,144,white,medium);
        text("18 holes",344,144,gray);
        text(">",432,143,lime,medium);
        text("Evans, GA",67,215,gray);
        break;
    case Screen::HOLES:
        title("Select hole");
        for(int i=1;i<=count;++i) {
            Box b=cell(i);
            tft.fillRoundRect(b.x,b.y,b.w,b.h,8,i==n?lime:key);
            snprintf(buf,sizeof buf,"%d",i);
            text(buf,b.x+36,b.y+23,i==n?bg:white,medium);
            snprintf(buf,sizeof buf,"Par %d",JonesCreek::findGreen(i)->par);
            text(buf,b.x+36,b.y+53,i==n?bg:gray);
        }
        break;
    case Screen::RANGEFINDER:
        snprintf(buf,sizeof buf,"Hole %02d   Par %d",n,session.hole().par);
        title(buf);
        text("CENTER  /  YD",392,68,lime);
        tft.drawFastHLine(316,151,152,key);
        tft.drawFastHLine(316,206,152,key);
        text("Front",344,178,gray);
        text("Back",344,232,gray);
        button(prev,"< Prev",false,n>1);
        button(holes,"Holes");
        button(next,"Next >",false,n<count);
        button(shot,"Track shot",true);
        break;
    default: break;
    }
}

void status(bool force,bool sim,bool fix,unsigned satellites,const Battery::Reading& battery) {
    static char last[32]={};
    static int previous=-2;
    char buf[32];
    if(sim) snprintf(buf,sizeof buf,"SIM");
    else if(fix) snprintf(buf,sizeof buf,"%u sat",satellites);
    else snprintf(buf,sizeof buf,"No fix");
    if(force || strcmp(last,buf)!=0) {
        strcpy(last,buf);
        tft.fillRect(261,0,110,48,bg);
        tft.fillCircle(275,24,5,sim?sand:(fix?lime:0xfae7));
        text(buf,326,24,white);
    }
    int pct=battery.level==Battery::Level::Unknown?-1:int(battery.percent);
    if(force || previous!=pct) {
        previous=pct;
        tft.fillRect(371,0,109,48,bg);
        tft.drawRoundRect(380,16,27,16,3,gray);
        tft.fillRect(407,21,3,6,gray);
        if(pct>=0) tft.fillRect(383,19,21*pct/100,10,pct<20?sand:lime);
        if(pct<0) strcpy(buf,"--");
        else snprintf(buf,sizeof buf,"%d%%",pct);
        text(buf,444,24,white);
    }
}

void diagnostics(bool force, bool sim, bool fix, float hdop, Navigation::State nav,
                 const Battery::Reading& battery) {
    static char previous[64]={};
    char line[64], signal[18], volts[16];
    const char* mode=nav==Navigation::State::Disabled?"Static off":
                     nav==Navigation::State::Enabled?"Static on":
                     nav==Navigation::State::Failed?"NAV error":"NAV ...";
    if(sim) strcpy(signal,"Simulation");
    else if(!fix) strcpy(signal,"Searching");
    else snprintf(signal,sizeof signal,"HDOP %.1f",hdop);
    if(battery.level==Battery::Level::Unknown) strcpy(volts,"-- V");
    else snprintf(volts,sizeof volts,"%.2f V",battery.millivolts/1000.0);
    snprintf(line,sizeof line,"%s  %s  %s",signal,sim?"":mode,volts);
    if(force || strcmp(line,previous)!=0) {
        strcpy(previous,line);
        tft.fillRect(21,130,303,36,panel);
        text(line,171,147,lime);
    }
}

void yardages(const GreenDistances& d,bool valid,bool force) {
    static long previous[3]={};
    const double values[]={d.center,d.front,d.back};
    for(int i=0;i<3;++i) {
        long yd=valid?std::lround(values[i]):-1;
        if(!force && yd==previous[i]) continue;
        previous[i]=yd;
        char label[16];
        if(yd<0) strcpy(label,"---");
        else if(yd>9999) strcpy(label,">9999");
        else snprintf(label,sizeof label,"%ld",yd);
        int cy=i==0?113:(i==1?178:232);
        if(!i) tft.fillRect(306,82,174,65,bg);
        else tft.fillRect(375,cy-22,105,44,bg);
        text(label,i?427:392,cy,i?white:lime,i?(yd>999?medium:large):big);
    }
}

// Draw the map in strips to keep the framebuffer under 19 KiB.
namespace {
constexpr int strip=30;
constexpr uint16_t colors[]={lake,0x350c,0x44ae,0xd7b6,sand,0xaf0e};
void paint(GFXcanvas16& g,const Overview::Map& m,int top) {
    g.fillScreen(0x1247);
    for(unsigned i=m.first;i<m.first+m.count;++i) {
        auto r=Overview::rings[i];
        const auto* p=Overview::vertices+r.start;
        if(r.kind>=6) {
            for(unsigned j=1;j<r.count;++j) {
                int x=p[j-1].x, y=p[j-1].y-top;
                int dx=p[j].x-x, dy=p[j].y-top-y;
                if(r.kind==7) {
                    g.drawLine(x,y,x+dx,y+dy,lake);
                    g.drawLine(x,y+1,x+dx,y+dy+1,lake);
                    continue;
                }
                int length=int(std::hypot(dx,dy));
                for(int t=0;t<length;t+=8)
                    g.drawLine(x+dx*t/length,y+dy*t/length,
                               x+dx*(t+3)/length,y+dy*(t+3)/length,white);
            }
            continue;
        }
        for(int row=top;row<top+strip;++row) {
            int cuts[128];
            int k=0;
            auto a=p[r.count-1];
            for(unsigned j=0;j<r.count;++j) {
                auto b=p[j];
                if((a.y>row)!=(b.y>row) && k<128) {
                    int x=std::lround(a.x+(row+0.5-a.y)*(b.x-a.x)/(b.y-a.y));
                    int z=k++;
                    while(z && cuts[z-1]>x) { cuts[z]=cuts[z-1]; --z; }
                    cuts[z]=x;
                }
                a=b;
            }
            for(int j=1;j<k;j+=2)
                g.drawFastHLine(cuts[j-1],row-top,cuts[j]-cuts[j-1],colors[r.kind]);
        }
    }
    g.fillCircle(m.x,m.y-top,3,bg);
    flag(g,m.x,m.y-top,24);
}
}

void overview(int number, Coordinate position,bool valid,bool force) {
    const auto& m=Overview::maps[number-1];
    const double e=(position.longitude-m.center.longitude)*m.lonScale;
    const double n=position.latitude-m.center.latitude;
    int px=m.x+std::lround(e*m.c-n*m.s);
    int py=m.y-std::lround(e*m.s+n*m.c);
    const bool outside=valid && (px<0 || px>=map.w || py<0 || py>=map.h-12);
    if(!valid || outside) px=py=-100;
    static int lastX=-100,lastY=-100;
    static bool wasOutside=false;
    if(!force && lastX==px && lastY==py && outside==wasOutside) return;
    static GFXcanvas16 g(map.w,strip);
    if(!g.getBuffer()) {
        text("Map unavailable",152,150,white);
        return;
    }
    for(int y=0;y<map.h;y+=strip) {
        if(!force && outside==wasOutside && (py+7<y || py-7>=y+strip)
           && (lastY+7<y || lastY-7>=y+strip)) continue;
        paint(g,m,y);
        g.setTextWrap(false);
        g.setTextColor(white);
        if(number==8 || outside) {
            g.setCursor(7,7-y);
            g.print(number==8?"TAP FOR DETAIL":"PLAYER OFF MAP");
            if(number==8 && outside) g.print("  /  PLAYER OFF MAP");
        }
        g.fillCircle(px,py-y,7,white);
        g.fillCircle(px,py-y,5,0x227f);
        g.fillRect(0,198-y,map.w,12,bg);
        g.setCursor(5,200-y);
        g.setTextColor(gray);
        g.print("(c) OpenStreetMap contributors  osm.org/copyright");
        tft.drawRGBBitmap(map.x,map.y+y,g.getBuffer(),map.w,strip);
    }
    lastX=px; lastY=py; wasOutside=outside;
}
}

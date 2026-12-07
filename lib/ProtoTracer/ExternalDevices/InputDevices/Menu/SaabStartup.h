#pragma once
#include <Arduino.h>
#include "../../../Utils/RGBColor.h"

// Native 51x32 recreation of the supplied seven-second green HUD startup.
class SaabStartup {
    uint32_t started=0, renderedFrame=0xffffffffu;
    bool running=false;
    static uint8_t pixels[51*32];
    static FLASHMEM __attribute__((noinline)) bool LogoPixel(int x,int y) {
        int dx=x-17,dy=y-11;
        int left=dx*dx+dy*dy;
        dx=x-33;
        int right=dx*dx+dy*dy;
        dx=x-25;
        bool symbol=(left>=25 && left<=43) || (right>=25 && right<=43)
            || left<=4 || right<=4 || dx*dx+dy*dy<=10
            || (y==11 && x>=5 && x<=45);
        static const uint8_t letters[3][7]={{15,16,16,14,1,1,30},
            {14,17,17,31,17,17,17},{30,17,17,30,17,17,30}};
        if (y>=21 && y<28 && x>=14 && x<37 && (x-14)%6<5) {
            int column=(x-14)/6;
            int glyph=column==0 ? 0 : column==3 ? 2 : 1;
            symbol |= letters[glyph][y-21]&(16>>((x-14)%6));
        }
        return symbol;
    }
public:
    static SaabStartup& Instance() { static SaabStartup startup; return startup; }
    void Start() { started=micros(); renderedFrame=0xffffffffu; running=true; }
    bool Active() const { return running && micros()-started<7040000u; }
    uint32_t FrameNumber() const { return uint64_t(micros()-started)*60/1000000u; }
    static uint8_t* Buffer() { return pixels; }
    FLASHMEM __attribute__((noinline)) void Update() {
        if (!Active() || renderedFrame==FrameNumber()) return;
        renderedFrame=FrameNumber();
        float age=renderedFrame*(1000.0f/60.0f);
        for (int y=0;y<32;++y) for (int x=0;x<51;++x)
            Buffer()[y*51+x]=RenderPixel(x,y,age);
    }
    RGBColor Pixel(int x,int y) const {
        if (!Active() || x<0 || x>=51 || y<0 || y>=32) return RGBColor(0,0,0);
        uint8_t green=Buffer()[y*51+x];
        return RGBColor(0,green,green/6);
    }
private:
    static float Clamp(float v) { return fminf(1,fmaxf(0,v)); }
    static float Smooth(float v) { v=Clamp(v); return v*v*(3-2*v); }
    static float Stroke(float distance) { return Clamp(1-fabsf(distance)); }
    static FLASHMEM __attribute__((noinline)) uint8_t RenderPixel(int x,int y,float age) {
        float unfold=Smooth((age-1700)/1900);
        float halfWidth=22*Smooth(age/1200)+Smooth((age-3300)/700);
        float halfHeight=14*unfold;
        float top=16-halfHeight,bottom=16+halfHeight;
        float left=25-halfWidth,right=25+halfWidth;
        float retract=Smooth((age-4100)/1000);
        float corner=halfWidth+(3-halfWidth)*retract;
        // These same two strokes open around the reveal and become the corners.
        float horizontal=max(Stroke(y-top),Stroke(y-bottom));
        horizontal*=max(Clamp(min(x-left+1,left+corner-x+1)),
                        Clamp(min(x-(right-corner)+1,right-x+1)));
        float sideLength=(halfHeight+(3-halfHeight)*retract)*Smooth((age-3400)/500);
        float vertical=max(Stroke(x-left),Stroke(x-right));
        vertical*=max(Clamp(min(y-top+1,top+sideLength-y+1)),
                      Clamp(min(y-(bottom-sideLength)+1,bottom-y+1)));
        float coverage=max(horizontal,vertical);
        if (age>=1700) {
            float height=1+23*unfold;
            float logoTop=16-height/2;
            // Area coverage, rather than rounded row positions, keeps motion
            // continuous between LED rows at every 60 Hz animation tick.
            float logo=0;
            for (int source=4;source<28;++source) {
                float first=logoTop+(source-4)*height/24;
                float last=logoTop+(source-3)*height/24;
                float overlap=min(y+0.5f,last)-max(y-0.5f,first);
                if (overlap>0 && LogoPixel(x,source)) logo+=overlap;
            }
            coverage=max(coverage,Clamp(logo));
        }
        return uint8_t(255*coverage*(1-Smooth((age-6400)/640))+0.5f);
    }
};

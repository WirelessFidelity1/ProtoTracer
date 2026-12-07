#pragma once
#include <Arduino.h>
#include "../../../Utils/RGBColor.h"

// Transparent defrost-symbol notification; only the yellow strokes are drawn.
class FanIndicator {
    uint32_t started=0;
    bool running=false;
    uint8_t mode=0;
public:
    static FanIndicator& Instance() { static FanIndicator indicator; return indicator; }
    void Start(uint8_t selectedMode) { started=millis(); mode=selectedMode; running=true; }
    bool Active() const { return running && millis()-started<1800; }
    bool Pixel(int x,int y,RGBColor& color) const {
        if (!Active()) return false;
        static const uint32_t icon[21]={
            0x00000000u,0x003ffe00u,0x03f007e0u,0x1e00003cu,0x30000006u,
            0x30000006u,0x10208204u,0x1820820cu,0x0871c708u,0x0871c708u,
            0x04fbef90u,0x04410410u,0x06410430u,0x024ffc20u,0x03f107e0u,
            0x01a082c0u,0x00104100u,0x00104100u,0x00104100u,0x00104100u,0x00000000u};
        bool lit=false;
        if (x>=10 && x<41 && y>=1 && y<22) lit=icon[y-1]&(1u<<(x-10));
        if (y>=24 && y<31) {
            // Center OFF, ON, or MAX below the symbol, using 5x7 lettering.
            static const uint8_t glyphs[6][7]={{14,17,17,17,17,17,14},
                {17,25,25,21,19,19,17},{31,16,16,30,16,16,16},
                {17,27,21,21,17,17,17},{14,17,17,31,17,17,17},
                {17,17,10,4,10,17,17}}; // O, N, F, M, A, X
            static const uint8_t labels[3][3]={{0,2,2},{0,1,0},{3,4,5}};
            int local=x-(mode==1 ? 20 : 17);
            int count=mode==1 ? 2 : 3;
            if (local>=0 && local<count*6 && local%6<5) {
                int glyph=labels[mode][local/6];
                lit |= glyphs[glyph][y-24]&(16>>(local%6));
            }
        }
        if (lit) {
            // Hold for 1.2 seconds, then blend back to the live scene over 0.6s.
            uint32_t age=millis()-started;
            float fade=age<=1200 ? 0.0f : fminf(1.0f,(age-1200)/600.0f);
            float alpha=1.0f-fade*fade*(3.0f-2.0f*fade);
            color=RGBColor(uint8_t(color.R+(255-color.R)*alpha+0.5f),
                uint8_t(color.G+(230-color.G)*alpha+0.5f),
                uint8_t(color.B*(1.0f-alpha)+0.5f));
        }
        return lit;
    }
};

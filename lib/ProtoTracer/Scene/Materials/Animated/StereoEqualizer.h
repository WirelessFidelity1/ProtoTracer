#pragma once
#include <Arduino.h>
#include <math.h>
#include "../../../Utils/RGBColor.h"

// Twelve segmented bands, with independent peak hold and slow peak decay.
class StereoEqualizer {
    float levels[12]={}, peaks[12]={}, hold[12]={};
    uint32_t previous=0;
public:
    void Update(const float* bins,bool enabled) {
        uint32_t now=millis();
        float dt=previous ? fminf((now-previous)/1000.0f,0.1f) : 0;
        previous=now;
        static const uint8_t edges[]={1,2,3,5,8,12,18,26,38,54,75,100,128};
        for (int band=0;band<12;++band) {
            float energy=0;
            if (enabled) for (int bin=edges[band];bin<edges[band+1];++bin)
                energy=fmaxf(energy,bins[bin]);
            float target=energy<0.001f ? 0 : fminf(27,fmaxf(0,energy)*81);
            levels[band]=target>levels[band] ? target : fmaxf(target,levels[band]-dt*35);
            if (levels[band]>=peaks[band]) { peaks[band]=levels[band]; hold[band]=0.45f; }
            else if (hold[band]>0) hold[band]-=dt;
            else peaks[band]=fmaxf(levels[band],peaks[band]-dt*10);
        }
    }
    RGBColor Pixel(int x,int y) const {
        // Keep the covered rear edge black, matching the game canvas.
        if (x<1 || x>=49 || y<1 || y>30 || (x-1)%4==3) return RGBColor(0,0,0);
        int band=(x-1)/4, height=30-y;
        int peak=int(ceilf(peaks[band]));
        if (peak>0 && height==peak+1) return RGBColor(255,220,120);
        if (height>=int(levels[band]) || y%3==0) return RGBColor(0,0,0);
        return height>22 ? RGBColor(255,60,20) : height>16 ? RGBColor(255,185,0) : RGBColor(30,230,75);
    }
};

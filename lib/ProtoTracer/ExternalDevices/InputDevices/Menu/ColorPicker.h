#pragma once
#include <EEPROM.h>
#include "../../../Utils/RGBColor.h"

// Separate from the legacy menu's EEPROM slots (0 through menuCount+1).
class ColorPicker {
    uint8_t choices[3];
    ColorPicker() {
        for (int i=0;i<3;++i) {
            uint8_t saved=EEPROM.read(64+i);
            choices[i]=saved<Count ? saved : 0;
        }
    }
public:
    enum Target { Antenna, End, Face };
    static constexpr uint8_t Count=11;
    static ColorPicker& Instance() { static ColorPicker picker; return picker; }
    uint8_t Choice(uint8_t target) const { return choices[target]; }
    void Change(uint8_t target,int direction) {
        choices[target]=(choices[target]+Count+direction)%Count;
#if defined(ARDUINO_ARCH_ESP32)
        EEPROM.write(64+target,choices[target]);
        EEPROM.commit();
#else
        EEPROM.update(64+target,choices[target]);
#endif
    }
    const char* Name(uint8_t target) const {
        static const char* names[]={"AUTO","RED","ORNG","YELLO","GREEN","CYAN","BLUE","PURPL","PINK","WHITE","OFF"};
        return names[choices[target]];
    }
    RGBColor Color(uint8_t target) const {
        static const uint8_t colors[][3]={{0,0,0},{255,0,0},{255,100,0},{255,255,0},
            {0,255,0},{0,220,255},{0,0,255},{160,0,255},{255,30,140},{255,255,255},{0,0,0}};
        const uint8_t* c=colors[choices[target]];
        return RGBColor(c[0],c[1],c[2]);
    }
};

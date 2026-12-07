#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_DotStar.h>
#include "BoardConfig.h"

struct rgb24 {
    uint8_t red=0, green=0, blue=0;
    rgb24()=default;
    rgb24(int r,int g,int b): red(r),green(g),blue(b) {}
};
constexpr int kApaMatrixWidth=176;

// Preserve the renderer's vertical 64x64 layout, mapped to two chained 64x32 panels.
class ESPPanelLayer {
    MatrixPanel_I2S_DMA* output=nullptr;
public:
    void Attach(MatrixPanel_I2S_DMA* driver) { output=driver; }
    void drawPixel(int x,int y,rgb24 c) {
        if (!output) return;
#ifdef HUB75_RBG
        output->drawPixelRGB888(x+(y/32)*64,y%32,c.red,c.blue,c.green);
#else
        output->drawPixelRGB888(x+(y/32)*64,y%32,c.red,c.green,c.blue);
#endif
    }
    void swapBuffers(bool=true) { if (output) output->flipDMABuffer(); }
};
class ESPPanelMatrix {
    MatrixPanel_I2S_DMA* output=nullptr;
    ESPPanelLayer* layer=nullptr;
public:
    void addLayer(ESPPanelLayer* value) { layer=value; }
    void begin() {
        HUB75_I2S_CFG::i2s_pins pins={Board::HubR1,Board::HubG1,Board::HubB1,Board::HubR2,Board::HubG2,Board::HubB2,
            Board::HubA,Board::HubB,Board::HubC,Board::HubD,-1,Board::HubLAT,Board::HubOE,Board::HubCLK};
        HUB75_I2S_CFG cfg(64,32,2,pins);
        cfg.double_buff=true;
        cfg.setPixelColorDepthBits(6);
        output=new MatrixPanel_I2S_DMA(cfg);
        if (!output->begin()) {
            Serial.println("HUB75 DMA allocation failed");
            while (true) delay(1000);
        }
        output->setBrightness8(0);
        output->clearScreen(); output->flipDMABuffer(); output->clearScreen();
        layer->Attach(output);
    }
    void setRefreshRate(int) {} // DMA driver selects a feasible refresh rate.
    void setBrightness(uint8_t value) { if (output) output->setBrightness8(value); }
};
class ESPAccentLayer {
public:
    Adafruit_DotStar leds=Adafruit_DotStar(176,Board::AccentData,Board::AccentClock,DOTSTAR_BGR);
    void drawPixel(int x,int,rgb24 c) { leds.setPixelColor(x,c.red,c.green,c.blue); }
    void swapBuffers(bool=true) { leds.show(); }
};
class ESPAccentMatrix {
    ESPAccentLayer* layer=nullptr;
public:
    void addLayer(ESPAccentLayer* value) { layer=value; }
    void begin() { layer->leds.begin(); layer->leds.clear(); layer->leds.show(); }
    void setRefreshRate(int) {}
    void setBrightness(uint8_t value) { layer->leds.setBrightness(value); }
};

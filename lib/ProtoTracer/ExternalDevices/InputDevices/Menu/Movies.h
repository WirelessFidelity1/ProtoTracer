#pragma once
#include <Arduino.h>
#include "../../../Utils/RGBColor.h"

// DVD is rendered from its mesh by ProtogenHUB75Project.
class Movies {
public:
    static constexpr uint8_t Count = 1;
    static const char* Name(uint8_t) { return "DVD"; }
    static void Start(uint8_t) {}
    static void Update() {}
    static RGBColor Pixel(int, int) { return RGBColor(0,0,0); }
    static RGBColor PreviewPixel(int x, int y) { return Pixel(x,y); }
};

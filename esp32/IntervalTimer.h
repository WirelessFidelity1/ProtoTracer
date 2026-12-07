#pragma once
#include <Arduino.h>

// Service menu callbacks on the Arduino task, where EEPROM and UI work are safe.
// Audio uses its own sampling task rather than this cooperative timer.
class IntervalTimer {
    void (*callback)() = nullptr;
    uint32_t interval = 0, previous = 0;
    static IntervalTimer* timers[8];
public:
    bool begin(void (*fn)(), unsigned us) {
        end();
        for (auto& timer : timers) if (!timer) {
            callback=fn; interval=us; previous=micros(); timer=this; return true;
        }
        return false;
    }
    void end() { for (auto& timer : timers) if (timer==this) timer=nullptr; callback=nullptr; }
    void priority(int) {}
    static void Service() {
        for (auto* timer : timers) if (timer && timer->callback && micros()-timer->previous >= timer->interval) {
            timer->previous=micros(); timer->callback();
        }
    }
};

#pragma once
#include "ButtonHandler.h"

template <uint8_t menuCount>
IntervalTimer MenuHandler<menuCount>::menuChangeTimer;

template <uint8_t menuCount>
long MenuHandler<menuCount>::previousMillisHold;

template <uint8_t menuCount>
uint16_t MenuHandler<menuCount>::holdingTime;

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::currentMenu;

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::currentValue[menuCount];

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::maxValue[menuCount];

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::pin;

template <uint8_t menuCount>
bool MenuHandler<menuCount>::holdingState;

template <uint8_t menuCount>
bool MenuHandler<menuCount>::previousState;

template <uint8_t menuCount>
bool MenuHandler<menuCount>::previousState2;

template <uint8_t menuCount>
void MenuHandler<menuCount>::UpdateState() {
    if (ButtonHandler::GamesInputActive()) return;

    bool right = ButtonHandler::GetRightPressed();
    bool left = ButtonHandler::GetLeftPressed();
    // Arrows cycle values in either direction, wrapping at the ends.
    if (right && !left) {

        currentValue[currentMenu]++;

        if (currentValue[currentMenu] >= maxValue[currentMenu])
            currentValue[currentMenu] = 0;
    }


    if (left && !right && maxValue[currentMenu]) {
        currentValue[currentMenu] = currentValue[currentMenu] == 0
            || currentValue[currentMenu] >= maxValue[currentMenu]
            ? maxValue[currentMenu] - 1 : currentValue[currentMenu] - 1;
    }

    // OK / Enter = save and change menu
    if (ButtonHandler::GetOKPressed()) {

        WriteEEPROM(currentMenu, currentValue[currentMenu]);

        currentMenu++;

        if (currentMenu >= menuCount)
            currentMenu = 0;
    }
}

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::ReadEEPROM(uint16_t index) {
    return EEPROM.read(index);
}

template <uint8_t menuCount>
void MenuHandler<menuCount>::WriteEEPROM(uint16_t index, uint8_t value) {
    EEPROM.write(index, value);
#if defined(ARDUINO_ARCH_ESP32)
    EEPROM.commit();
#endif
}

template <uint8_t menuCount>
void MenuHandler<menuCount>::Begin() {
    menuChangeTimer.begin(UpdateState, 1000);
}

template <uint8_t menuCount>
bool MenuHandler<menuCount>::Initialize(uint8_t pin, uint16_t holdingTime) {
    MenuHandler::holdingState = true;

    MenuHandler::previousState = false;

    pinMode(pin, INPUT_PULLUP);

    MenuHandler::pin = pin;
    MenuHandler::holdingTime = holdingTime;

    for (uint8_t i = 0; i < menuCount; i++) {
        currentValue[i] = ReadEEPROM(i);
    }

    return ReadEEPROM(menuCount + 1) != 255;
}

template <uint8_t menuCount>
void MenuHandler<menuCount>::SetDefaultValue(uint16_t menu, uint8_t value) {
    if (menu >= menuCount) return;

    currentValue[menu] = value;

    WriteEEPROM(menu, value);
}

template <uint8_t menuCount>
void MenuHandler<menuCount>::SetInitialized() {
    WriteEEPROM(menuCount + 1, 0);
}

template <uint8_t menuCount>
void MenuHandler<menuCount>::SetMenuMax(uint8_t menu, uint8_t maxValue) {
    if (menu >= menuCount) return;

    MenuHandler::maxValue[menu] = maxValue;
}

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::GetMenuValue(uint8_t menu) {
    return currentValue[menu];
}

template <uint8_t menuCount>
uint8_t MenuHandler<menuCount>::GetCurrentMenu() {
    return currentMenu;
}

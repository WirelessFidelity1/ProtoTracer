/**
 * @file ButtonHandler.h
 * @brief Declares the ButtonHandler class for managing button input and state.
 *
 * This file defines the ButtonHandler class, which provides static methods for
 * initializing a button, handling interrupts, and retrieving button states and values.
 *
 * @date 22/12/2024
 * @author Coela Can't
 */

#pragma once

#include <Arduino.h>

/**
 * @class ButtonHandler
 * @brief Manages button input and state with USB keyboard support.
 */
class ButtonHandler {
private:
    static long previousMillisISR;
    static long previousMillisHold;
    static uint16_t holdingToggle;
    static uint8_t currentValue;
    static uint8_t maxValue;
    static uint8_t pin;
    static bool holdingState;

    // USB keyboard state
    static volatile bool rightPressed;
    static volatile bool leftPressed;
    static volatile bool bPressed;
    static bool bHeld;
    static volatile bool mPressed;
    static bool mHeld;
    static volatile bool dPressed;
    static bool dHeld;
    static volatile bool rPressed;
    static bool rHeld;
    static bool rightTriplePressed;
    static volatile bool sPressed;
    static bool sHeld;
    static volatile bool okPressed;
    static volatile bool upPressed;
    static volatile bool spacePressed;
    static volatile bool downPressed;
    static volatile bool gamesInputActive;

    static volatile bool textInputActive;
    static volatile uint8_t textHead, textTail;
    static volatile char textKeys[64];
    static void OnTextPress(int key);

    // USB keyboard callbacks
    static void OnRawPress(uint8_t keycode);
    static void OnRawRelease(uint8_t keycode);

    // Original interrupt handler
    static void isr();

public:
    /**
     * @brief Initializes the ButtonHandler.
     */
    static void Initialize(uint8_t pin, uint8_t maxValue, uint16_t holdingToggle);

    /**
     * @brief Retrieves the holding state.
     */
    static bool GetHoldingState();

    /**
     * @brief Retrieves the current value.
     */
    static uint8_t GetValue();

    // --------------------------------------------------
    // USB Keyboard
    // --------------------------------------------------

    /**
     * @brief Initializes the USB Host keyboard.
     */
    static void BeginUSB();

    /**
     * @brief Services the USB Host.
     * Must be called repeatedly from loop().
     */
    static void UpdateUSB();

    // Consume relative mouse motion; return whether a mouse is connected.
    static bool ReadMouse(int& x, int& y, uint8_t& buttons);

    /**
     * @brief Returns true when a Right Arrow press occurred.
     * The press is consumed when read.
     */
    static bool GetRightPressed();
    static bool GetLeftPressed();
    static bool GetBPressed();
    static bool GetMPressed();
    static bool GetDPressed();
    static bool GetRPressed();
    static bool GetRightTriplePressed();
    static bool GetSPressed();
    static void SetTextInputActive(bool active);
    static int ReadTextKey();

    /**
     * @brief Returns true when an Enter/OK press occurred.
     * The press is consumed when read.
     */
    static bool GetOKPressed();
    static bool GetUpPressed();
    static bool GetSpacePressed();
    static bool GetDownPressed();
    static bool GamesInputActive();
    static void SetGamesInputActive(bool active);
};

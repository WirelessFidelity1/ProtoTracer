#include "ButtonHandler.h"
#include "USBHost_t36.h"

USBHost myusb;
USBHub hub1(myusb);
KeyboardController keyboard1(myusb);
MouseController mouse1(myusb);

USBHIDParser hid1(myusb);
USBHIDParser hid2(myusb);
USBHIDParser hid3(myusb);

volatile bool ButtonHandler::rightPressed = false;
volatile bool ButtonHandler::leftPressed = false;
volatile bool ButtonHandler::bPressed = false;
bool ButtonHandler::bHeld = false;
volatile bool ButtonHandler::mPressed = false;
bool ButtonHandler::mHeld = false;
volatile bool ButtonHandler::dPressed = false;
bool ButtonHandler::dHeld = false;
volatile bool ButtonHandler::rPressed = false;
bool ButtonHandler::rHeld = false;
bool ButtonHandler::rightTriplePressed = false;
volatile bool ButtonHandler::sPressed = false;
bool ButtonHandler::sHeld = false;
volatile bool ButtonHandler::textInputActive = false;
volatile uint8_t ButtonHandler::textHead = 0, ButtonHandler::textTail = 0;
volatile char ButtonHandler::textKeys[64] = {};
volatile bool ButtonHandler::okPressed = false;
volatile bool ButtonHandler::upPressed = false;
volatile bool ButtonHandler::spacePressed = false;
volatile bool ButtonHandler::downPressed = false;
volatile bool ButtonHandler::gamesInputActive = false;

long ButtonHandler::previousMillisISR;
long ButtonHandler::previousMillisHold;
uint16_t ButtonHandler::holdingToggle;
uint8_t ButtonHandler::currentValue;
uint8_t ButtonHandler::maxValue;
uint8_t ButtonHandler::pin;
bool ButtonHandler::holdingState;


// --------------------------------------------------
// Keyboard callbacks
// --------------------------------------------------

void ButtonHandler::OnRawPress(uint8_t keycode) {
    if (textInputActive) {
        if (keycode == 0x52 || keycode == 0x29) upPressed = true;
        return;
    }
    #if defined(PROJECT_PROTOGEN_HUB75)
    if (keycode == 0x05 && !bHeld) { bHeld = true; bPressed = true; }
    if (keycode == 0x10 && !mHeld) { mHeld = true; mPressed = true; }
    if (keycode == 0x07 && !dHeld) { dHeld = true; dPressed = true; }
    if (keycode == 0x15 && !rHeld) { rHeld = true; rPressed = true; }
    if (keycode == 0x16 && !sHeld) { sHeld = true; sPressed = true; }
    if (keycode == 0x52) upPressed = true;
    if (keycode == 0x51) downPressed = true;
    if (keycode == 0x2C) spacePressed = true;
    #endif

    Serial.print("USB KEY: ");
    Serial.print(keycode);
    Serial.print(" HEX: ");
    Serial.println(keycode, HEX);

    if (keycode == 0x50) leftPressed = true;

    if (keycode == 0x4F) {
        Serial.println("RIGHT");
        rightPressed = true;
    }

    if (keycode == 0x28) {
        Serial.println("OK");
        okPressed = true;
    }
}

void ButtonHandler::OnRawRelease(uint8_t keycode) {
    if (keycode == 0x05) bHeld = false;
    if (keycode == 0x10) mHeld = false;
    if (keycode == 0x07) dHeld = false;
    if (keycode == 0x15) rHeld = false;
    if (keycode == 0x16) sHeld = false;
}


// --------------------------------------------------
// USB initialization
// --------------------------------------------------

void ButtonHandler::BeginUSB() {

    myusb.begin();

    keyboard1.attachPress(OnTextPress);
    keyboard1.attachRawPress(OnRawPress);
    keyboard1.attachRawRelease(OnRawRelease);
}


// --------------------------------------------------
// Must be called from loop()
// --------------------------------------------------

void ButtonHandler::UpdateUSB() {
    myusb.Task();
}


bool ButtonHandler::ReadMouse(int& x, int& y, uint8_t& buttons) {
    static uint8_t heldButtons = 0;
    static bool rightHeld=false;
    static uint8_t rightClicks=0;
    static uint32_t clickStarted=0;
    x = 0; y = 0;
    bool connected = static_cast<USBHIDInput&>(mouse1).operator bool();
    if (mouse1.available()) {
        x = mouse1.getMouseX();
        y = mouse1.getMouseY();
        heldButtons = mouse1.getButtons();
        mouse1.mouseDataClear();
    }
    if (!connected) heldButtons = 0;
    uint32_t now=millis();
    if (!connected || now-clickStarted>900) rightClicks=0;
    bool rightDown=(heldButtons&2)!=0;
    if (rightDown && !rightHeld) {
        if (!rightClicks) clickStarted=now;
        if (++rightClicks==3) { rightTriplePressed=true; rightClicks=0; }
    }
    rightHeld=rightDown;
    buttons = heldButtons;
    return connected;
}

// --------------------------------------------------
// Get and clear Right Arrow press
// --------------------------------------------------

bool ButtonHandler::GetLeftPressed() {
    bool pressed = leftPressed;
    leftPressed = false;
    return pressed;
}

bool ButtonHandler::GetRightPressed() {

    if (rightPressed) {
        rightPressed = false;
        return true;
    }

    return false;
}


// --------------------------------------------------
// Get and clear OK press
// --------------------------------------------------

bool ButtonHandler::GetOKPressed() {

    if (okPressed) {
        okPressed = false;
        return true;
    }

    return false;
}

bool ButtonHandler::GetUpPressed() {
    bool pressed = upPressed;
    upPressed = false;
    return pressed;
}

bool ButtonHandler::GetDownPressed() {
    bool pressed = downPressed;
    downPressed = false;
    return pressed;
}

bool ButtonHandler::GetSpacePressed() {
    bool pressed = spacePressed;
    spacePressed = false;
    return pressed;
}

void ButtonHandler::SetTextInputActive(bool active) {
    textInputActive = false;
    textHead = textTail = 0;
    rightPressed = leftPressed = okPressed = spacePressed = bPressed = false;
    bHeld = false;
    mPressed = false;
    mHeld = false;
    dPressed = false;
    dHeld = false;
    rPressed = false;
    rHeld = false;
    sPressed = false;
    sHeld = false;
    textInputActive = active;
}

void ButtonHandler::OnTextPress(int key) {
    if (!textInputActive) return;
    if (!(key >= 32 && key <= 126) && key != 8 && key != 127 && key != 13 && key != 10) return;
    uint8_t next = (textHead + 1) % sizeof(textKeys);
    if (next == textTail) return;
    textKeys[textHead] = char(key);
    textHead = next;
}

int ButtonHandler::ReadTextKey() {
    if (textTail == textHead) return -1;
    uint8_t key = textKeys[textTail];
    textTail = (textTail + 1) % sizeof(textKeys);
    return key;
}

bool ButtonHandler::GetBPressed() {
    bool pressed = bPressed;
    bPressed = false;
    return pressed;
}

bool ButtonHandler::GetMPressed() {
    bool pressed = mPressed;
    mPressed = false;
    return pressed;
}

bool ButtonHandler::GetDPressed() {
    bool pressed=dPressed;
    dPressed=false;
    return pressed;
}

bool ButtonHandler::GetRPressed() {
    bool pressed=rPressed;
    rPressed=false;
    return pressed;
}

bool ButtonHandler::GetRightTriplePressed() {
    bool pressed=rightTriplePressed;
    rightTriplePressed=false;
    return pressed;
}

bool ButtonHandler::GetSPressed() {
    bool pressed=sPressed;
    sPressed=false;
    return pressed;
}

bool ButtonHandler::GamesInputActive() { return gamesInputActive || upPressed || bPressed; }

void ButtonHandler::SetGamesInputActive(bool active) {
    rightPressed = false;
    leftPressed = false;
    okPressed = false;
    downPressed = false;
    gamesInputActive = active;
}


// --------------------------------------------------
// Existing functions
// --------------------------------------------------

void ButtonHandler::isr() {
    if (millis() - previousMillisISR > 250) {
        currentValue += 1;

        if (currentValue > maxValue)
            currentValue = 0;

        previousMillisISR = millis();
    }
}

void ButtonHandler::Initialize(uint8_t pin, uint8_t maxValue, uint16_t holdingToggle) {

    ButtonHandler::maxValue = maxValue;
    ButtonHandler::pin = pin;
    ButtonHandler::holdingToggle = holdingToggle;
}

bool ButtonHandler::GetHoldingState() {
    return holdingState;
}

uint8_t ButtonHandler::GetValue() {
    return currentValue;
}

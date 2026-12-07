/**
 * @file main.cpp
 * @brief Entry point for various projects, managing initialization and main loop operations.
 *
 * This file determines which project to run based on the defined preprocessor directive
 * and provides functionality for initializing and executing the selected project.
 *
 * Supported projects:
 * - PROJECT_PROTOGEN_HUB75
 * - PROJECT_PROTOGEN_WS35
 * - PROJECT_PROTOGEN_BETA
 * - PROJECT_VERIFY_ENGINE
 * - PROJECT_VERIFY_HARDWARE
 *
 * @date 22/12/2024
 * @version 1.0
 * @author Coela Can't
 */

#include "Examples/UserConfiguration.h"
#include "ExternalDevices/InputDevices/ButtonHandler.h"

#if defined(PROJECT_PROTOGEN_HUB75)
    #include "ExternalDevices/InputDevices/Menu/Games.h"
    #include "Examples/Protogen/ProtogenHUB75Project.h"
    #if defined(ARDUINO_ARCH_ESP32)
    #include <esp_heap_caps.h>
    #include <new>
    static ProtogenHUB75Project* espProject=nullptr;
    #define project (*espProject)
    #else
    ProtogenHUB75Project project; ///< Instance of the Protogen HUB75 project.
    #endif

#elif defined(PROJECT_PROTOGEN_WS35)
    #include "Examples/Protogen/ProtogenWS35Project.h"
    ProtogenWS35Project project; ///< Instance of the Protogen WS35 project.

#elif defined(PROJECT_PROTOGEN_BETA)
    #include "Examples/Protogen/BetaProject.h"
    BetaProject project; ///< Instance of the Beta project.

#elif defined(PROJECT_VERIFY_ENGINE)
    #include "Examples/VerifyEngine.h"
    VerifyEngine project; ///< Instance of the Verify Engine project.

#elif defined(PROJECT_VERIFY_HARDWARE)
    #include "Examples/Protogen/ProtogenHardwareTest.h"
#else
    #error "No project defined! Please define one of PROJECT_PROTOGEN_HUB75, PROJECT_PROTOGEN_WS35, or PROJECT_VERIFY_ENGINE."
#endif

/**
 * @brief Arduino setup function, initializes the selected project.
 *
 * If PROJECT_VERIFY_HARDWARE is defined, runs continuous hardware testing.
 */
void setup() {
    Serial.begin(115200); ///< Initializes the serial port for debugging.
    Serial.println("\nStarting...");

#if defined(ARDUINO_ARCH_ESP32)
    if (!EEPROM.begin(128)) {
        Serial.println("EEPROM initialization failed");
        while (true) delay(1000);
    }
    if (!psramFound()) {
        Serial.println("PSRAM unavailable: select an N8R8 board with qio_opi memory");
        while (true) delay(1000);
    }
    void* projectStorage=heap_caps_malloc(sizeof(ProtogenHUB75Project),MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!projectStorage) {
        Serial.println("Project PSRAM allocation failed");
        while (true) delay(1000);
    }
    espProject=new (projectStorage) ProtogenHUB75Project();
    Wire.begin(Board::SDA, Board::SCL);
#endif
    ButtonHandler::BeginUSB();

    #ifndef PROJECT_VERIFY_HARDWARE
    project.Initialize(); ///< Initializes the selected project.
    delay(100); ///< Ensures stability after initialization.
    #else
    while (true) {
        HardwareTest::ScanDevices(); ///< Scans for connected hardware devices.
        HardwareTest::TestNeoTrellis(); ///< Tests the NeoTrellis input device.
        HardwareTest::TestBoopSensor(); ///< Tests the proximity (boop) sensor.
        HardwareTest::TestHUD(); ///< Tests the HUD (Head-Up Display) functionality.
    }
    #endif
}

/**
 * @brief Arduino main loop function, animates, renders, and updates the selected project.
 *
 * If PROJECT_VERIFY_HARDWARE is defined, this function is disabled.
 */
void loop() {

    ButtonHandler::UpdateUSB();
#if defined(ARDUINO_ARCH_ESP32)
    IntervalTimer::Service();
    delay(1); // Yield to USB, audio sampling and the watchdog.
#endif
    #if defined(PROJECT_PROTOGEN_HUB75)
    // Keep servicing USB while pacing game canvases and DVD at 60 frames/second.
    static uint32_t pacedFrameTime = 0;
    if (project.IsDVDVisible() || Games::Instance().FastCanvasActive()) {
        uint32_t now = micros();
        if (now - pacedFrameTime < 16667u) return;
        pacedFrameTime = now - pacedFrameTime < 33334u ? pacedFrameTime + 16667u : now;
    } else {
        pacedFrameTime = micros();
    }
    Games::Instance().Update();
    #endif
    #ifndef PROJECT_VERIFY_HARDWARE
    float ratio = (float)(millis() % 5000) / 5000.0f; ///< Calculates animation ratio based on time.

    project.Animate(ratio); ///< Animates the project based on the current ratio.
    project.Render(); ///< Renders the project's scene.
    project.Display(); ///< Displays the rendered frame.
    project.PrintStats(); ///< Outputs debugging and performance statistics.
    #endif
}

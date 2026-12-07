#pragma once

// ESP32-S3 DevKitC-1 N8R8. Change these to match your wiring.
// GPIO19/20 are reserved for native USB; 35..37 for octal PSRAM.
namespace Board {
constexpr int HubR1=4, HubG1=5, HubB1=6, HubR2=7, HubG2=15, HubB2=16;
constexpr int HubA=8, HubB=9, HubC=10, HubD=11, HubLAT=12, HubOE=13, HubCLK=14;
constexpr int SDA=17, SCL=18;
constexpr int Microphone=1, Button=2, Antenna=21;
constexpr int Fan=38, ExternalFan=39;
constexpr int AccentData=40, AccentClock=41;
}

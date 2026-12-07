# ESP32-S3 HUB75 port

Target: **ESP32-S3-DevKitC-1-N8R8**, 8 MB flash and 8 MB octal PSRAM,
two daisy-chained **64x32, 1/16 scan HUB75** panels. DVD is the only movie;
faces, games, text, colors, Matrix, fan overlay and Saab startup remain.
The WS35/OctoWS2811 configuration is still Teensy-only.

Build and upload from the PlatformIO terminal:

```powershell
pio run -e esp32s3hub75
pio run -e esp32s3hub75 -t upload
pio device monitor -b 115200
```

Use the board's native USB connector for CDC serial controls. If needed, hold
BOOT while resetting for the initial upload. The upload port can be selected
with `--upload-port COMx`. The firmware does not wait for a serial connection.

## Wiring

All assignments are in [BoardConfig.h](BoardConfig.h). This is a direct wiring
pinout, not a pinout for a commercial HUB75 shield. Connect the first panel's
output to the second panel's input. The renderer's first/second logical panels
map to the first/second panels in that chain.

| Signal | GPIO |
| --- | --- |
| HUB75 R1 / G1 / B1 | 4 / 5 / 6 |
| HUB75 R2 / G2 / B2 | 7 / 15 / 16 |
| HUB75 A / B / C / D | 8 / 9 / 10 / 11 |
| HUB75 LAT / OE / CLK | 12 / 13 / 14 |
| HUB75 E | Unused (1/16 scan panels) |
| OLED + APDS9960 SDA / SCL | 17 / 18 |
| Analog microphone output | 1 (ADC1, 0–3.3 V) |
| Enter button (to ground) | 2 |
| Five WS2812 antenna LEDs | 21 |
| Fan / external fan PWM | 38 / 39 |
| 176 APA102 accent LEDs data / clock | 40 / 41 |

Use a suitable external 5 V supply for panels/LEDs and a common ground with the
ESP32. Use appropriate signal level shifting for 5 V LED inputs. Fan GPIOs
drive MOSFET/driver inputs, never fan motors directly. GPIO19/20 are reserved
for USB; 35–37 are reserved for octal PSRAM. Optional OLED (0x3C) and boop sensor
(0x39) are detected on I2C; they can be absent. Enable BOOP in settings to use it.

## Controls

Open a serial terminal that sends keys immediately (not a line-buffered console).

| Key | Action |
| --- | --- |
| w / s | Up (activities/back) / Down |
| a / d | Left / Right |
| Enter | Advance settings, launch activity, game action |
| Space | Game action / launch DVD |
| B / R / D / M / S (uppercase) | Blue screen / Matrix / fans / OLED mirror / Saab startup |
| Text activity | Printable ASCII, Backspace, Enter to start; Escape to leave |

The physical button sends Enter. Teensy's USB host keyboard/mouse support is
replaced by serial input on the S3; Pong's mouse paddle is available in the
Windows simulator and on Teensy. CRLF is treated as one Enter event. Settings persist in emulated EEPROM.

## Simulator and validation

Double-click `simulator/Run Simulator.cmd`. To rebuild and run deterministic checks:

```powershell
powershell -ExecutionPolicy Bypass -File simulator/Start-Simulator.ps1 -Build -SelfTest
```

The native Windows simulator compiles the shared renderer and application.
It displays both panels, the OLED, accents and antenna; keyboard/mouse input
and synthetic audio replace board peripherals. It is not an ESP32 CPU or
electrical simulator. See [simulator controls](../simulator/README.md).

The S3 uses the [ESP32 HUB75 MatrixPanel DMA driver](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA)
with double buffering and six bits per color channel, remapping the renderer's vertical
64x64 layout onto a horizontal 128x32 chain. Audio samples on a separate task;
menu callbacks run cooperatively on the Arduino task. Pinout and real hardware
refresh/audio performance must be verified on the assembled visor.

# Windows simulator

Double-click **Run Simulator.cmd**, or run:

```powershell
.\simulator\Start-Simulator.ps1
```

The launcher builds the app if needed, then opens `simulator/build/ProtoTracerSimulator.exe`.
It also rebuilds automatically when model headers or simulator sources change.
Launch through **Run Simulator.cmd** to pick up saved face edits; opening the
executable directly uses the last build.
The first build needs Python 3 and internet access to install the pinned Zig compiler
(`ziglang==0.16.0`). PlatformIO's Python is detected automatically. Subsequent launches
of the executable require neither Python nor a connected Teensy.

To rebuild after firmware changes:

```powershell
.\simulator\Start-Simulator.ps1 -Build
```

The app compiles the existing HUB75 project, face meshes and materials, rendering
engine, menus, games, text scroller, and packed movies. Hardware adapters capture
the same panel output and OLED drawing commands in a native Windows window.
It displays both 64×32 panels, the 128×64 OLED, 176 accent LEDs, and five antenna LEDs.
Panel orientation, covered-edge margins, menu transitions, and movie timing use
the firmware code. Settings are saved beside the executable in
`simulator-settings.bin`; delete that file to restore defaults.

| Control | Action |
| --- | --- |
| Up | Open activities / return to the previous menu |
| Left / Right | Change settings, activity, or movie selection |
| Enter | Advance settings / launch / game action |
| Space | Game action / restart / start movie |
| Mouse movement | Pong paddle |
| Left click | Game action |
| B | Toggle the blue screen (types B in Text) |
| M | Toggle Matrix green rain on faces (types M in Text) |
| Typing / Backspace / Enter | Edit and start the text scroller |
| F2 or right mouse button | Hold the simulated boop sensor |
| F3 | Toggle synthetic microphone input |
| Mouse wheel | Adjust synthetic microphone level |

Enable BOOP in the firmware settings for sensor actions. Release between Dino
jumps. F2 remains available during text entry. Mouse inputs are confined to the
simulator window; it does not capture system-wide keyboard or mouse events.

Slots picks a winning interval of 3–5 spins at random, then picks a new
interval after each win. Extra inputs while the reels spin are ignored.

Open **COLORS** from the activity picker to choose independent antenna body,
antenna end, and face colors. Enter, Down, or Space cycles the target;
Left/Right changes its color, and Up returns. AUTO restores the existing
color behavior for that target. Choices are saved with the other settings.

**STEREO**, after TONGUE in the face picker, shows a twelve-band segmented
equalizer with thin peak-hold bars, like a classic car stereo. Enable MIC;
F3 supplies synthetic audio in the simulator. Peaks hold briefly, then fall
back toward the live levels. This face ignores boop and Matrix effects.

The face picker includes **WAVY** after AUDIO3: a reference-inspired narrow
slanted eye and wavy mouth. Its editable morph is **Wavy** in `NukudeFlat.h`.
This face is also included in the Teensy HUB75 build (Morse shortcut: W).

**TONGUE**, after WAVY, is inspired by the X-eye tongue reference: a green X
eye, thin smile, and outlined tongue with a central crease. It retains the base
nose and a fixed X eye, and supports the Matrix toggle (Morse shortcut: T).
Its eye and mouth are built in panel space by `ShapeTongue()` in
`lib/ProtoTracer/Examples/Templates/ProtogenHUB75Update.cpp`.

Press **M** on a face to toggle animated Matrix green rain. It applies to all
face selections, leaving activities and settings readable. The toggle lasts
until the simulator or Teensy restarts. A USB keyboard on the Teensy uses the
same key; hold/repeat does not repeatedly toggle it.

The microphone input is a synthetic signal, not a recording of the Windows
microphone. Fan outputs and I²C/USB electronics are emulated. LED hardware
brightness, refresh artifacts, and physical sensors are not reproduced.
This target simulates the HUB75 configuration; it does not emulate a Teensy CPU
or the WS35 wiring.

Run the deterministic smoke checks with:

```powershell
.\simulator\Start-Simulator.ps1 -Build -SelfTest
```

This exercises the shared face/settings navigation, activities, movies, text,
mouse input, Dino boop controls, and blue-screen toggle, and writes screenshots
and `self-test.txt` under `simulator/build`. Generated build files are ignored
by Git. The compatibility headers are only used by this build, so PlatformIO
continues using the actual Arduino and peripheral libraries.

`python simulator/test_window.py` additionally checks the real Windows message
loop, keyboard settings/save, mouse input, sensor keys, and clean shutdown using
a hidden window. Close any running simulator before testing. The test restores
the simulator's saved settings afterward.

The bundled Picopixel and classic bitmap font data and font structures come
from Adafruit GFX; see `compat/Fonts/ADAFRUIT_LICENSE.txt`.

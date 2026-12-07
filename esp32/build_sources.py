Import("env")

# Compile the same renderer used by the desktop simulator, excluding Teensy drivers
# and unrelated example projects which PlatformIO otherwise discovers recursively.
sources = ["-<*>"]
for folder in ("Animation", "Camera", "Engine", "Renderer", "Scene", "Utils", "Physics"):
    sources.append("+<" + folder + "/>")
sources += ["-<Scene/Materials/Special/Clock/Clock.cpp>"]
for file in (
    "Controller/Controller.cpp", "Controller/HUB75Controller.cpp",
    "Examples/Templates/Project.cpp", "Examples/Templates/ProtogenProjectTemplate.cpp",
    "Examples/Templates/ProtogenHUB75Update.cpp",
    "ExternalDevices/InputDevices/ButtonHandler.cpp",
    "ExternalDevices/InputDevices/Menu/Menu.cpp",
    "ExternalDevices/InputDevices/Menu/Movies.cpp",
    "ExternalDevices/InputDevices/Menu/TextScroller.cpp",
    "ExternalDevices/Displays/SSD1306.cpp", "ExternalDevices/Sensors/APDS9960.cpp",
    "ExternalDevices/Sensors/Microphone/Utils/MicrophoneFourierBase.cpp",
    "ExternalDevices/OutputDevices/FanController.cpp",
    "Assets/Models/FBX/Utils/Morph.cpp", "Assets/Textures/Animated/Utils/ImageSequence.cpp",
):
    sources.append("+<" + file + ">")
if env.GetProjectOption("board") == "esp32-s3-devkitc-1":
    env.Replace(SRC_FILTER=sources)

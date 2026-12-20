#pragma once
#include <cstdint>
#include <string>

class Engine;

class Settings {
public:
    static struct Audio_ {
        uint8_t master;
        uint8_t world;
        uint8_t ui;
        uint8_t music;
        bool toggleSound;
        bool muteInBackground;
    } audio;
    static struct Display_ {
        uint64_t fps;
        bool vSync;
        std::string graphicsApi; // "opengl", "vulkan" or "direct3d12". Applied on restart.
        bool fullscreen;
    } display;
    static struct Gameplay_ {
        bool vingette;
        bool cameraInertia;
        bool pauseInBackground;
        bool pauseOnWorldOpen;
        bool showDebugInfo;
        bool absoluteCoords;
    } gameplay;
    static struct GUI_ {
        std::string lang;
        uint8_t scale;
        bool customCursor;
        bool showConsole;
        bool showFPS;
    } gui;
public:
    static void writeSettings();
    static void readSettings();
    static void applySettings(Engine& engine);
};

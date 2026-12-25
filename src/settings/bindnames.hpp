#pragma once

using cString = const char*;

inline constexpr cString Move_up("Move_up");
inline constexpr cString Move_left("Move_left");
inline constexpr cString Move_down("Move_down");
inline constexpr cString Move_right("Move_right");

inline constexpr cString Drag_camera("Drag_camera");
inline constexpr cString Pause("Pause");
inline constexpr cString Hide_GUI("Hide_GUI");
inline constexpr cString Screenshot("Screenshot");
inline constexpr cString Show_FPS("Show_FPS");
inline constexpr cString Show_atlas("Show_atlas");
inline constexpr cString Show_console("Show_console");
inline constexpr cString Fullscreen("Fullscreen");

/*
#include "engine/custom_stl/string.hpp"

inline constexpr String Move_up("bind.moveUp");
inline constexpr String Move_left("bind.moveLeft");
inline constexpr String Move_down("bind.moveDown");
inline constexpr String Move_right("bind.moveRight");

inline constexpr String Drag_camera("bind.dragCamera");
inline constexpr String Pause("bind.pause");
inline constexpr String Hide_GUI("bind.hideGUI");
inline constexpr String Screenshot("bind.screenshot");
inline constexpr String Show_FPS("bind.howFPS");
inline constexpr String Show_atlas("bind.showAtlas");
inline constexpr String Show_console("bind.showConsole");
inline constexpr String Fullscreen("bind.fullscreen");
*/
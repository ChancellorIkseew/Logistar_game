#include "controls.hpp"
//
#include "bindnames.hpp"

void Controls::initDefaults() {
    rebind(Move_up, Key::key_w);
    rebind(Move_left, Key::key_a);
    rebind(Move_down, Key::key_s);
    rebind(Move_right, Key::key_d);
    //
    rebind(Drag_camera, Key::mouse_btn_left);
    rebind(Pause, Key::key_space);
    rebind(Hide_GUI, Key::key_f1);
    rebind(Screenshot, Key::key_f2);
    rebind(Show_FPS, Key::key_f3);
    rebind(Show_atlas, Key::key_f4);
    rebind(Fullscreen, Key::key_f11);
}

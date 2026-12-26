#pragma once
#include <cstdint>

struct KeyState {
    static constexpr uint8_t ACTIVE /*--*/ = 0b1000'0000;
    static constexpr uint8_t JACTIVE /*-*/ = 0b0100'0000;
    static constexpr uint8_t RELEASED /**/ = 0b0010'0000;
    static constexpr uint8_t REPEATED /**/ = 0b0001'0000;
    static constexpr uint8_t DOUBLED /*-*/ = 0b0000'1000;
    static constexpr uint8_t ONE_FRAME_FLAGS = JACTIVE | RELEASED | REPEATED | DOUBLED;
    uint8_t state = 0;
};

enum class Key : int16_t {
    unknown = 0,
    //======KEYBOARD===================
    keyboard_begin = 0,
    offset__ = 3, //same with SDL
    key_a, key_b, key_c, key_d, key_e, key_f, key_g,
    key_h, key_i, key_j, key_k, key_l, key_m, key_n,
    key_o, key_p, key_q, key_r, key_s, key_t, key_u,
    key_v, key_w, key_x, key_y, key_z,
    //
    key_1, key_2, key_3, key_4, key_5,
    key_6, key_7, key_8, key_9, key_0,
    //
    key_return,
    key_escape,
    key_backspace,
    key_tab,
    key_space,
    //
    key_minus,
    key_equals,
    key_lbracket,
    key_rbracket,
    key_backslash,
    //
    key_nonushash,
    key_semicolon,
    key_apostrophe,
    key_grave,
    key_comma,
    key_period,
    key_slash,
    key_capslock,
    //
    key_f1, key_f2, key_f3, key_f4, key_f5, key_f6,
    key_f7, key_f8, key_f9, key_f10, key_f11, key_f12,
    //
    key_printscreen,
    key_scrolllock,
    key_pause,
    key_insert,
    //
    key_home,
    key_pageup,
    key_delete,
    key_end,
    key_pagedown,
    key_right,
    key_left,
    key_down,
    key_up,
    //
    key_numlockclear,
    //
    key_kp_div, // kp - keypad (numpad is type of keypad)
    key_kp_mul,
    key_kp_minus,
    key_kp_plus,
    key_kp_enter,
    key_kp_1, key_kp_2, key_kp_3, key_kp_4, key_kp_5,
    key_kp_6, key_kp_7, key_kp_8, key_kp_9, key_kp_0,
    key_kp_period,
    key_nounbackslash,
    key_application,
    key_power,
    key_kp_equals,
    //
    key_f13, key_f14, key_f15, key_f16, key_f17, key_f18,
    key_f19, key_f20, key_f21, key_f22, key_f23, key_f24,
    //
    key_execute,
    key_help,
    key_menu,
    key_select,
    key_stop,
    key_again,
    key_undo,
    key_cut,
    key_copy,
    key_paste,
    key_find,
    key_mute,
    key_volumeup,
    key_volumedown,
    offset__1, offset__2, offset__3, //same with SDL
    key_kp_comma,
    key_kp_equals400,
    //
    key_international_1,
    key_international_2,
    key_international_3,
    key_international_4,
    key_international_5,
    key_international_6,
    key_international_7,
    key_international_8,
    key_international_9,
    key_lang_1, key_lang_2, key_lang_3,
    key_lang_4, key_lang_5, key_lang_6,
    key_lang_7, key_lang_8, key_lang_9,
    keyboard_end,
    //======MOUSE======================
    mouse_begin = 501,
    mouse_btns_begin = mouse_begin,
    mouse_btn_left = mouse_btns_begin,
    mouse_btn_mid,
    mouse_btn_right,
    mouse_btn_4,
    mouse_btn_5,
    mouse_btn_6,
    mouse_btn_7,
    mouse_btns_end = mouse_btn_7,
    mouse_wh_up,
    mouse_wh_down,
    mouse_wh_left,
    mouse_wh_right,
    mouse_end = mouse_wh_right,
    //add other keyboard keys later if need 
    //add joystick and gamepad later if need
    count = 512
};

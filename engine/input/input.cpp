// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "input.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <Xinput.h>

#pragma comment(lib, "Xinput9_1_0.lib")

#include <cmath>
#include <cstring>

Input::Input() {
    std::memset(key_bits_, 0, sizeof(key_bits_));
}

bool Input::init() {
    initialized_ = true;
    return true;
}

void Input::shutdown() {
    initialized_ = false;
}

static void set_bit(u32* bits, u32 idx) {
    bits[idx / 32] |= (1u << (idx % 32));
}

static bool test_bit(const u32* bits, u32 idx) {
    return (bits[idx / 32] & (1u << (idx % 32))) != 0;
}

Key Input::win32_vk_to_key(u32 vk) const {
    static const u32 table[256] = {};
    // Lazy init on first call
    static bool init = false;
    static u32 t[256];
    if (!init) {
        std::memset(t, 0, sizeof(t));
        t['A'] = (u32)Key::A; t['B'] = (u32)Key::B; t['C'] = (u32)Key::C;
        t['D'] = (u32)Key::D; t['E'] = (u32)Key::E; t['F'] = (u32)Key::F;
        t['G'] = (u32)Key::G; t['H'] = (u32)Key::H; t['I'] = (u32)Key::I;
        t['J'] = (u32)Key::J; t['K'] = (u32)Key::K; t['L'] = (u32)Key::L;
        t['M'] = (u32)Key::M; t['N'] = (u32)Key::N; t['O'] = (u32)Key::O;
        t['P'] = (u32)Key::P; t['Q'] = (u32)Key::Q; t['R'] = (u32)Key::R;
        t['S'] = (u32)Key::S; t['T'] = (u32)Key::T; t['U'] = (u32)Key::U;
        t['V'] = (u32)Key::V; t['W'] = (u32)Key::W; t['X'] = (u32)Key::X;
        t['Y'] = (u32)Key::Y; t['Z'] = (u32)Key::Z;
        t['0'] = (u32)Key::_0; t['1'] = (u32)Key::_1; t['2'] = (u32)Key::_2;
        t['3'] = (u32)Key::_3; t['4'] = (u32)Key::_4; t['5'] = (u32)Key::_5;
        t['6'] = (u32)Key::_6; t['7'] = (u32)Key::_7; t['8'] = (u32)Key::_8;
        t['9'] = (u32)Key::_9;
        t[VK_SPACE]   = (u32)Key::SPACE;
        t[VK_RETURN]  = (u32)Key::ENTER;
        t[VK_ESCAPE]  = (u32)Key::ESCAPE;
        t[VK_TAB]     = (u32)Key::TAB;
        t[VK_BACK]    = (u32)Key::BACKSPACE;
        t[VK_SHIFT]   = (u32)Key::LSHIFT;
        t[VK_CONTROL] = (u32)Key::LCTRL;
        t[VK_MENU]    = (u32)Key::LALT;
        t[VK_UP]      = (u32)Key::UP;
        t[VK_DOWN]    = (u32)Key::DOWN;
        t[VK_LEFT]    = (u32)Key::LEFT;
        t[VK_RIGHT]   = (u32)Key::RIGHT;
        t[VK_F1]  = (u32)Key::F1;  t[VK_F2]  = (u32)Key::F2;
        t[VK_F3]  = (u32)Key::F3;  t[VK_F4]  = (u32)Key::F4;
        t[VK_F5]  = (u32)Key::F5;  t[VK_F6]  = (u32)Key::F6;
        t[VK_F7]  = (u32)Key::F7;  t[VK_F8]  = (u32)Key::F8;
        t[VK_F9]  = (u32)Key::F9;  t[VK_F10] = (u32)Key::F10;
        t[VK_F11] = (u32)Key::F11; t[VK_F12] = (u32)Key::F12;
        init = true;
    }
    if (vk < 256) return (Key)t[vk];
    return Key::UNKNOWN;
}

void Input::poll() {
    if (!initialized_) return;

    // Shift previous state
    u32* prev = key_bits_[0];
    u32* curr = key_bits_[1];
    std::memcpy(prev, curr, sizeof(key_bits_[0]));

    // Poll keyboard via GetAsyncKeyState
    std::memset(curr, 0, sizeof(key_bits_[0]));
    for (int vk = 0; vk < 256; ++vk) {
        SHORT state = GetAsyncKeyState(vk);
        if (state & 0x8000) {
            Key k = win32_vk_to_key((u32)vk);
            if (k != Key::UNKNOWN) {
                set_bit(curr, (u32)k);
            }
        }
    }

    // Mouse position
    POINT pt;
    if (GetCursorPos(&pt)) {
        mouse_x_ = (f32)pt.x;
        mouse_y_ = (f32)pt.y;
    }

    // Mouse buttons
    mouse_bits_[0] = mouse_bits_[1];
    mouse_bits_[1] = 0;
    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) set_bit(&mouse_bits_[1], 0);
    if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) set_bit(&mouse_bits_[1], 1);
    if (GetAsyncKeyState(VK_MBUTTON) & 0x8000) set_bit(&mouse_bits_[1], 2);

    // Gamepad via XInput
    XINPUT_STATE xs;
    std::memset(&xs, 0, sizeof(xs));
    DWORD result = XInputGetState(0, &xs);
    if (result == ERROR_SUCCESS) {
        gamepad_connected_ = true;
        gamepad_buttons_ = xs.Gamepad.wButtons;

        // Left stick + deadzone
        f32 lx = (f32)xs.Gamepad.sThumbLX;
        f32 ly = (f32)xs.Gamepad.sThumbLY;
        static constexpr f32 DEADZONE = 7849.0f;
        if (std::abs(lx) < DEADZONE) lx = 0.0f;
        if (std::abs(ly) < DEADZONE) ly = 0.0f;
        f32 len = std::sqrt(lx * lx + ly * ly);
        static constexpr f32 MAX_VAL = 32767.0f;
        if (len > MAX_VAL) { lx = lx / len * MAX_VAL; ly = ly / len * MAX_VAL; }
        gamepad_lx_ = lx / MAX_VAL;
        gamepad_ly_ = ly / MAX_VAL;

        // Right stick
        f32 rx = (f32)xs.Gamepad.sThumbRX;
        f32 ry = (f32)xs.Gamepad.sThumbRY;
        if (std::abs(rx) < DEADZONE) rx = 0.0f;
        if (std::abs(ry) < DEADZONE) ry = 0.0f;
        len = std::sqrt(rx * rx + ry * ry);
        if (len > MAX_VAL) { rx = rx / len * MAX_VAL; ry = ry / len * MAX_VAL; }
        gamepad_rx_ = rx / MAX_VAL;
        gamepad_ry_ = ry / MAX_VAL;

        // Triggers
        gamepad_lt_ = (f32)xs.Gamepad.bLeftTrigger / 255.0f;
        gamepad_rt_ = (f32)xs.Gamepad.bRightTrigger / 255.0f;
    } else {
        gamepad_connected_ = false;
        gamepad_buttons_ = 0;
        gamepad_lx_ = 0.0f;
        gamepad_ly_ = 0.0f;
        gamepad_rx_ = 0.0f;
        gamepad_ry_ = 0.0f;
        gamepad_lt_ = 0.0f;
        gamepad_rt_ = 0.0f;
    }
}

bool Input::is_key_down(Key k) const {
    return test_bit(key_bits_[1], (u32)k);
}

bool Input::is_key_pressed(Key k) const {
    u32 idx = (u32)k;
    return test_bit(key_bits_[1], idx) && !test_bit(key_bits_[0], idx);
}

bool Input::is_key_released(Key k) const {
    u32 idx = (u32)k;
    return !test_bit(key_bits_[1], idx) && test_bit(key_bits_[0], idx);
}

bool Input::is_mouse_down(MouseButton b) const {
    return test_bit(&mouse_bits_[1], (u32)b);
}

bool Input::is_mouse_pressed(MouseButton b) const {
    u32 idx = (u32)b;
    return test_bit(&mouse_bits_[1], idx) && !test_bit(&mouse_bits_[0], idx);
}

bool Input::is_gamepad_button_down(GamepadButton b) const {
    return (gamepad_buttons_ & (u16)b) != 0;
}

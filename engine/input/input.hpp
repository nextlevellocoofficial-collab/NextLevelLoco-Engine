// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"

enum class Key : u32 {
    UNKNOWN = 0,
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    _0, _1, _2, _3, _4, _5, _6, _7, _8, _9,
    SPACE, ENTER, ESCAPE, TAB, BACKSPACE,
    LSHIFT, RSHIFT, LCTRL, RCTRL, LALT, RALT,
    UP, DOWN, LEFT, RIGHT,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    COUNT
};

enum class MouseButton : u8 {
    LEFT,
    RIGHT,
    MIDDLE,
    COUNT
};

enum class GamepadButton : u16 {
    DPAD_UP      = 0x0001,
    DPAD_DOWN    = 0x0002,
    DPAD_LEFT    = 0x0004,
    DPAD_RIGHT   = 0x0008,
    START        = 0x0010,
    BACK         = 0x0020,
    LEFT_THUMB   = 0x0040,
    RIGHT_THUMB  = 0x0080,
    LEFT_SHOULDER = 0x0100,
    RIGHT_SHOULDER = 0x0200,
    A            = 0x1000,
    B            = 0x2000,
    X            = 0x4000,
    Y            = 0x8000,
};

class Input {
public:
    Input();
    ~Input() = default;

    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    bool init();
    void shutdown();
    void poll();

    // Keyboard (tri-state polling)
    bool is_key_down(Key k) const;
    bool is_key_pressed(Key k) const;
    bool is_key_released(Key k) const;

    // Mouse
    f32 mouse_x() const { return mouse_x_; }
    f32 mouse_y() const { return mouse_y_; }
    bool is_mouse_down(MouseButton b) const;
    bool is_mouse_pressed(MouseButton b) const;

    // Gamepad
    bool is_gamepad_connected() const { return gamepad_connected_; }
    bool is_gamepad_button_down(GamepadButton b) const;
    f32 gamepad_left_x() const { return gamepad_lx_; }
    f32 gamepad_left_y() const { return gamepad_ly_; }
    f32 gamepad_right_x() const { return gamepad_rx_; }
    f32 gamepad_right_y() const { return gamepad_ry_; }
    f32 gamepad_left_trigger() const { return gamepad_lt_; }
    f32 gamepad_right_trigger() const { return gamepad_rt_; }

private:
    Key win32_vk_to_key(u32 vk) const;

    bool initialized_{false};

    // Keyboard state (previous + current)
    u32 key_bits_[2][(u32)Key::COUNT / 32 + 1]{};

    // Mouse
    f32 mouse_x_{0.0f};
    f32 mouse_y_{0.0f};
    u32 mouse_bits_[2]{};

    // Gamepad
    bool gamepad_connected_{false};
    u16 gamepad_buttons_{0};
    f32 gamepad_lx_{0.0f};
    f32 gamepad_ly_{0.0f};
    f32 gamepad_rx_{0.0f};
    f32 gamepad_ry_{0.0f};
    f32 gamepad_lt_{0.0f};
    f32 gamepad_rt_{0.0f};
};

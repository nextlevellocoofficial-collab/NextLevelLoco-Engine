// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "renderer.hpp"

#include <vector>
#include <string>
#include <functional>

// ---------------------------------------------------------------------------
// Minimal built-in debug overlay (no external dependencies)
// ---------------------------------------------------------------------------
struct DebugUIEntry {
    std::string label;
    std::function<std::string()> getter;
};

class DebugUI {
public:
    DebugUI();
    ~DebugUI();

    void init(Renderer& renderer);
    void shutdown();

    void begin_frame();
    void end_frame(Renderer& renderer);

    // Text overlay
    void text(const char* label, const char* fmt, ...);

    // Property editing (ECS integration)
    bool slider_f32(const char* label, f32* val, f32 min, f32 max);
    bool checkbox(const char* label, bool* val);
    bool button(const char* label);

    // Performance tracking
    void add_timing(const char* name, f32 ms);
    void add_stat(const char* name, const char* value);

    bool visible() const { return visible_; }
    void toggle() { visible_ = !visible_; }

private:
    void draw_rect(f32 x, f32 y, f32 w, f32 h, u32 color);
    void draw_text(const char* text, f32 x, f32 y, u32 color);

    bool initialized_{false};
    bool visible_{true};
    f32 scale_{1.0f};

    // Timing ring buffer
    struct Timing { std::string name; f32 ms; };
    std::vector<Timing> timings_;

    struct Stat { std::string name; std::string value; };
    std::vector<Stat> stats_;

    // Simple vertex buffer for overlay rendering
    Renderer* renderer_{nullptr};
    ShaderHandle overlay_shader_{INVALID_SHADER};
    BufferHandle vb_{INVALID_BUFFER};
    BufferHandle ib_{INVALID_BUFFER};
    BufferHandle cb_{INVALID_BUFFER};

    static constexpr u32 MAX_VERTS = 4096;
    struct OverlayVert { f32 x, y; u32 col; };
    u32 vert_count_{0};
    u32 idx_count_{0};
    OverlayVert verts_[4096];
    u32 indices_[4096 * 3];

    void flush(Renderer& renderer);
};

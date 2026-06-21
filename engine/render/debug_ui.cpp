// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "debug_ui.hpp"
#include "../core/logger.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <algorithm>

// Inline HLSL for overlay shader (VS: pos + color, PS: solid color)
static const char* overlay_vs = R"(
struct VSOut {
    float4 pos : SV_Position;
    float4 col : COLOR0;
};
VSOut main(float2 pos : POSITION, float4 col : COLOR0) {
    VSOut o;
    o.pos = float4(pos.x, pos.y, 0.0f, 1.0f);
    o.col = col;
    return o;
}
)";

static const char* overlay_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float4 col : COLOR0;
};
float4 main(PSIn i) : SV_Target {
    return i.col;
}
)";

DebugUI::DebugUI() = default;
DebugUI::~DebugUI() { shutdown(); }

void DebugUI::init(Renderer& renderer) {
    if (initialized_) return;
    renderer_ = &renderer;

    VertexAttrib attribs[] = {
        {"POSITION", 0, 2, 0},
        {"COLOR", 0, 4, 8},
    };

    overlay_shader_ = renderer.create_shader(overlay_vs, overlay_ps, attribs, 2);
    if (overlay_shader_ == INVALID_SHADER) {
        LOG_ERROR("DebugUI: overlay shader creation failed");
        return;
    }

    cb_ = renderer.create_constant_buffer(64);

    // Pre-allocate VB (dynamic)
    vb_ = renderer.create_vertex_buffer(nullptr, MAX_VERTS * sizeof(OverlayVert),
                                         sizeof(OverlayVert), BufferUsage::DYNAMIC);
    // Pre-compute index buffer (immutable — max indices pre-filled)
    u32* idx_data = new u32[MAX_VERTS * 3];
    u32 max_quads = MAX_VERTS / 4;
    for (u32 i = 0; i < max_quads; ++i) {
        u32 base = i * 4;
        idx_data[i * 6 + 0] = base;
        idx_data[i * 6 + 1] = base + 1;
        idx_data[i * 6 + 2] = base + 2;
        idx_data[i * 6 + 3] = base + 1;
        idx_data[i * 6 + 4] = base + 3;
        idx_data[i * 6 + 5] = base + 2;
    }
    ib_ = renderer.create_index_buffer(idx_data, max_quads * 6, sizeof(u32));
    delete[] idx_data;

    initialized_ = true;
    LOG_INFO("DebugUI initialized");
}

void DebugUI::shutdown() {
    if (!initialized_) return;
    if (renderer_) {
        if (overlay_shader_ != INVALID_SHADER) renderer_->destroy_shader(overlay_shader_);
        if (vb_ != INVALID_BUFFER) renderer_->destroy_buffer(vb_);
        if (ib_ != INVALID_BUFFER) renderer_->destroy_buffer(ib_);
        if (cb_ != INVALID_BUFFER) renderer_->destroy_buffer(cb_);
    }
    initialized_ = false;
}

void DebugUI::begin_frame() {
    vert_count_ = 0;
    idx_count_ = 0;
    timings_.clear();
    stats_.clear();
}

void DebugUI::end_frame(Renderer& renderer) {
    if (!initialized_ || !visible_ || vert_count_ == 0) return;
    flush(renderer);
}

void DebugUI::text(const char* label, const char* fmt, ...) {
    if (!visible_) return;
    char buf[512];
    int n = snprintf(buf, sizeof(buf), "%s: ", label);
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf + n, sizeof(buf) - n, fmt, args);
    va_end(args);

    draw_text(buf, 10.0f, 10.0f + vert_count_ * 16.0f * scale_, 0xFFFFFFFF);
}

bool DebugUI::slider_f32(const char* label, f32* val, f32 min, f32 max) {
    if (!visible_) return false;
    // Simplified: just display value
    text(label, "%.2f", *val);
    return false;
}

bool DebugUI::checkbox(const char* label, bool* val) {
    if (!visible_) return false;
    text(label, *val ? "ON" : "OFF");
    return false;
}

bool DebugUI::button(const char* label) {
    if (!visible_) return false;
    text(label, "");
    return false;
}

void DebugUI::add_timing(const char* name, f32 ms) {
    timings_.push_back({name, ms});
}

void DebugUI::add_stat(const char* name, const char* value) {
    stats_.push_back({name, value});
}

void DebugUI::draw_text(const char* text, f32 x, f32 y, u32 color) {
    // Simple colored quad as text placeholder
    if (vert_count_ + 4 > MAX_VERTS) return;

    f32 w = (f32)std::strlen(text) * 8.0f * scale_;
    f32 h = 12.0f * scale_;

    // 4 verts (triangle strip)
    OverlayVert* v = &verts_[vert_count_];
    v[0] = {x, y, color};
    v[1] = {x + w, y, color};
    v[2] = {x, y + h, color};
    v[3] = {x + w, y + h, color};

    // 2 triangles (6 indices)
    u32 base = vert_count_;
    u32* idx = &indices_[idx_count_];
    idx[0] = base; idx[1] = base + 1; idx[2] = base + 2;
    idx[3] = base + 1; idx[4] = base + 3; idx[5] = base + 2;

    vert_count_ += 4;
    idx_count_ += 6;
}

void DebugUI::draw_rect(f32 x, f32 y, f32 w, f32 h, u32 color) {
    if (vert_count_ + 4 > MAX_VERTS) return;

    OverlayVert* v = &verts_[vert_count_];
    v[0] = {x, y, color};
    v[1] = {x + w, y, color};
    v[2] = {x, y + h, color};
    v[3] = {x + w, y + h, color};

    u32 base = vert_count_;
    u32* idx = &indices_[idx_count_];
    idx[0] = base; idx[1] = base + 1; idx[2] = base + 2;
    idx[3] = base + 1; idx[4] = base + 3; idx[5] = base + 2;

    vert_count_ += 4;
    idx_count_ += 6;
}

void DebugUI::flush(Renderer& renderer) {
    if (idx_count_ == 0) return;

    // Map vertex buffer and copy data
    void* vb_data = renderer.map_buffer(vb_);
    if (!vb_data) return;
    memcpy(vb_data, verts_, vert_count_ * sizeof(OverlayVert));
    renderer.unmap_buffer(vb_);

    renderer.draw_indexed(vb_, ib_, overlay_shader_, idx_count_);
}

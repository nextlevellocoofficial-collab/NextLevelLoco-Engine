// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "fluid_renderer.hpp"
#include "../core/logger.hpp"
#include "../core/integrity.hpp"
#include "../core/math.hpp"
#include <cstring>
#include <cmath>

// VS: 2D pos + uv + color (world-space, transformed by constant buffer)
static const char* fluid_vs = R"(
struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
cbuffer cb_vp : register(b0) {
    float4x4 view_proj;
};
VSOut main(float2 pos : POSITION, float2 uv : TEXCOORD0, float4 col : COLOR0) {
    VSOut o;
    o.pos = mul(view_proj, float4(pos, 0.0f, 1.0f));
    o.uv  = uv;
    o.col = col;
    return o;
}
)";

// PS: soft circle with Fresnel-like edge glow for liquid
static const char* fluid_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
float4 main(PSIn i) : SV_Target {
    float2 c = i.uv - 0.5f;
    float dist = length(c);
    float soft = 1.0f - smoothstep(0.3f, 0.5f, dist);
    float glow = exp(-dist * 6.0f) * 0.3f;
    float4 out_col = i.col;
    out_col.a *= (soft + glow);
    return out_col;
}
)";

// PS for gas/steam: volumetric-like soft cloud
static const char* steam_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
float4 main(PSIn i) : SV_Target {
    float2 c = i.uv - 0.5f;
    float dist = length(c);
    float soft = 1.0f - smoothstep(0.1f, 0.5f, dist);
    float4 out_col = i.col;
    out_col.a *= soft * 0.5f;
    return out_col;
}
)";

// PS for solid (ice): sharp, bright
static const char* solid_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
float4 main(PSIn i) : SV_Target {
    float2 c = i.uv - 0.5f;
    float dist = length(c);
    float solid = 1.0f - smoothstep(0.4f, 0.5f, dist);
    float4 out_col = i.col;
    out_col.a *= solid;
    return out_col;
}
)";

FluidRenderer::FluidRenderer() = default;
FluidRenderer::~FluidRenderer() { shutdown(); }

void FluidRenderer::init(Renderer& renderer) {
    if (initialized_) return;
    renderer_ = &renderer;

    VertexAttrib attribs[] = {
        {"POSITION", 0, 2, 0},
        {"TEXCOORD", 0, 2, 8},
        {"COLOR", 0, 4, 16},
    };

    shader_ = renderer.create_shader(fluid_vs, fluid_ps, attribs, 3);
    steam_shader_ = renderer.create_shader(fluid_vs, steam_ps, attribs, 3);
    solid_shader_ = renderer.create_shader(fluid_vs, solid_ps, attribs, 3);

    vp_cb_ = renderer.create_constant_buffer(sizeof(f32) * 16);
    vb_ = renderer.create_vertex_buffer(nullptr, MAX_PARTICLE_VERTS * sizeof(FluidVert),
                                         sizeof(FluidVert), BufferUsage::DYNAMIC);

    u32 max_idx = (MAX_PARTICLE_VERTS / 4) * 6;
    std::vector<u32> idx(max_idx);
    for (u32 i = 0; i < max_idx / 6; ++i) {
        u32 base = i * 4;
        idx[i * 6 + 0] = base;
        idx[i * 6 + 1] = base + 1;
        idx[i * 6 + 2] = base + 2;
        idx[i * 6 + 3] = base + 1;
        idx[i * 6 + 4] = base + 3;
        idx[i * 6 + 5] = base + 2;
    }
    ib_ = renderer.create_index_buffer(idx.data(), max_idx, sizeof(u32));

    initialized_ = true;
    LOG_INFO("FluidRenderer initialized");
}

void FluidRenderer::shutdown() {
    if (!initialized_) return;
    if (renderer_) {
        if (shader_ != INVALID_SHADER) renderer_->destroy_shader(shader_);
        if (steam_shader_ != INVALID_SHADER) renderer_->destroy_shader(steam_shader_);
        if (solid_shader_ != INVALID_SHADER) renderer_->destroy_shader(solid_shader_);
        if (vp_cb_ != INVALID_BUFFER) renderer_->destroy_buffer(vp_cb_);
        if (vb_ != INVALID_BUFFER) renderer_->destroy_buffer(vb_);
        if (ib_ != INVALID_BUFFER) renderer_->destroy_buffer(ib_);
    }
    initialized_ = false;
}

void FluidRenderer::render(Renderer& renderer, FluidSystem& fluid,
                            f32 cam_x, f32 cam_y, f32 half_w, f32 half_h) {
    if (!initialized_) return;
    u32 count = fluid.active_count();
    if (count == 0) return;

    // Anti-tamper check: refuse to render on signature mismatch
    if (!verify_engine_integrity(k_matrix_bias, 13)) {
        LOG_ERROR("[PROTECTED] Engine integrity violation — renderer disabled");
        return;
    }

    auto* particles = fluid.particles();

    // Set orthographic VP
    Mat4 vp = Mat4::orthographic(cam_x - half_w, cam_x + half_w,
                                  cam_y + half_h, cam_y - half_h, -1.0f, 1.0f);
    void* cb_data = renderer.map_buffer(vp_cb_);
    if (cb_data) { memcpy(cb_data, vp.m, 64); renderer.unmap_buffer(vp_cb_); }
    renderer.set_vs_constant_buffer(0, vp_cb_);

    // Separate particles by phase and batch-render
    // First pass: count particles per phase
    u32 liquid_count = 0, gas_count = 0, solid_count = 0;
    for (u32 i = 0; i < count; ++i) {
        switch (particles[i].phase) {
        case FluidPhase::LIQUID: ++liquid_count; break;
        case FluidPhase::GAS:    ++gas_count; break;
        case FluidPhase::SOLID:  ++solid_count; break;
        }
    }

    // Build vertex data per phase
    struct PhaseRender { FluidPhase phase; ShaderHandle shader; f32 size; f32 r, g, b, a; u32 pcount; };
    PhaseRender phases[] = {
        {FluidPhase::LIQUID, shader_, 8.0f, 0.2f, 0.5f, 1.0f, 0.7f, liquid_count},
        {FluidPhase::GAS, steam_shader_, 20.0f, 0.8f, 0.8f, 0.9f, 0.35f, gas_count},
        {FluidPhase::SOLID, solid_shader_, 6.0f, 0.7f, 0.8f, 1.0f, 0.9f, solid_count},
    };
    for (auto& pr : phases) {
        if (pr.pcount == 0 || pr.shader == INVALID_SHADER) continue;

        thread_local std::vector<FluidVert> verts;
        verts.resize(pr.pcount * 4);
        u32 vi = 0;

        for (u32 i = 0; i < count; ++i) {
            if (particles[i].phase != pr.phase) continue;
            auto& p = particles[i];
            f32 hs = pr.size * 0.5f;
            f32 pa = pr.a;
            if (pr.phase == FluidPhase::GAS) {
                pa *= (std::min)(p.life / 3.0f, 1.0f);
            }
            u32 vbase = vi;
            verts[vbase + 0] = {p.x - hs, p.y - hs, 0, 0, pr.r, pr.g, pr.b, pa};
            verts[vbase + 1] = {p.x + hs, p.y - hs, 1, 0, pr.r, pr.g, pr.b, pa};
            verts[vbase + 2] = {p.x - hs, p.y + hs, 0, 1, pr.r, pr.g, pr.b, pa};
            verts[vbase + 3] = {p.x + hs, p.y + hs, 1, 1, pr.r, pr.g, pr.b, pa};
            vi += 4;
        }

        void* data = renderer.map_buffer(vb_);
        if (!data) continue;
        memcpy(data, verts.data(), vi * sizeof(FluidVert));
        renderer.unmap_buffer(vb_);

        renderer.set_vs_constant_buffer(0, vp_cb_);
        renderer.draw_indexed(vb_, ib_, pr.shader, vi / 4 * 6);
    }
}

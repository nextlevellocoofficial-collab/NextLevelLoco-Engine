// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "particle.hpp"
#include "../core/logger.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>

static const char* particle_vs = R"(
struct VSOut {
    float4 pos : SV_Position;
    float4 col : COLOR0;
};
VSOut main(float2 pos : POSITION, float2 uv : TEXCOORD0, float4 col : COLOR0) {
    VSOut o;
    o.pos = float4(pos.x, pos.y, 0.0f, 1.0f);
    o.col = col;
    return o;
}
)";

static const char* particle_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float4 col : COLOR0;
};
float4 main(PSIn i) : SV_Target {
    return i.col;
}
)";

ParticleSystem::ParticleSystem() = default;
ParticleSystem::~ParticleSystem() { shutdown(); }

void ParticleSystem::init(Renderer& renderer, u32 max_particles) {
    if (initialized_) return;
    renderer_ = &renderer;
    max_particles_ = max_particles;
    particles_.resize(max_particles);

    VertexAttrib attribs[] = {
        {"POSITION", 0, 2, 0},
        {"TEXCOORD", 0, 2, 8},
        {"COLOR", 0, 4, 16},
    };

    shader_ = renderer.create_shader(particle_vs, particle_ps, attribs, 3);
    if (shader_ == INVALID_SHADER) {
        LOG_ERROR("ParticleSystem: shader creation failed");
        return;
    }

    vb_ = renderer.create_vertex_buffer(nullptr, max_particles * 4 * sizeof(ParticleVert),
                                         sizeof(ParticleVert), BufferUsage::DYNAMIC);

    // Pre-fill index buffer for quads (immutable)
    u32 max_idx = max_particles * 6;
    std::vector<u32> idx(max_idx);
    for (u32 i = 0; i < max_particles; ++i) {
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
    LOG_INFO("ParticleSystem initialized (%u max)", max_particles);
}

void ParticleSystem::shutdown() {
    if (!initialized_) return;
    if (renderer_) {
        if (shader_ != INVALID_SHADER) renderer_->destroy_shader(shader_);
        if (vb_ != INVALID_BUFFER) renderer_->destroy_buffer(vb_);
        if (ib_ != INVALID_BUFFER) renderer_->destroy_buffer(ib_);
    }
    initialized_ = false;
}

void ParticleSystem::emit(f32 x, f32 y, f32 spread, f32 speed, f32 life,
                           f32 size, u8 r, u8 g, u8 b, u8 a, u32 count) {
    for (u32 i = 0; i < count && alive_ < max_particles_; ++i) {
        f32 angle = ((f32)rand() / (f32)RAND_MAX) * 6.283185f;
        f32 spd = ((f32)rand() / (f32)RAND_MAX) * speed;
        particles_[alive_].x = x + ((f32)rand() / (f32)RAND_MAX - 0.5f) * spread;
        particles_[alive_].y = y + ((f32)rand() / (f32)RAND_MAX - 0.5f) * spread;
        particles_[alive_].vx = cosf(angle) * spd;
        particles_[alive_].vy = sinf(angle) * spd;
        particles_[alive_].life = life;
        particles_[alive_].max_life = life;
        particles_[alive_].size = size;
        particles_[alive_].r = r;
        particles_[alive_].g = g;
        particles_[alive_].b = b;
        particles_[alive_].a = a;
        ++alive_;
    }
}

void ParticleSystem::update(f32 dt) {
    u32 write = 0;
    for (u32 i = 0; i < alive_; ++i) {
        particles_[i].life -= dt;
        if (particles_[i].life <= 0.0f) continue;

        particles_[i].x += particles_[i].vx * dt;
        particles_[i].y += particles_[i].vy * dt;
        particles_[i].vy += -200.0f * dt; // gravity
        particles_[i].a = (u8)(255.0f * (particles_[i].life / particles_[i].max_life));

        if (write != i) particles_[write] = particles_[i];
        ++write;
    }
    alive_ = write;
}

void ParticleSystem::clear() {
    alive_ = 0;
}

void ParticleSystem::render(Renderer& renderer) {
    if (!initialized_ || alive_ == 0) return;

    // Build vertex buffer
    std::vector<ParticleVert> verts(alive_ * 4);
    for (u32 i = 0; i < alive_; ++i) {
        auto& p = particles_[i];
        f32 hs = p.size * 0.5f;
        u32 col = ((u32)p.a << 24) | ((u32)p.b << 16) | ((u32)p.g << 8) | (u32)p.r;
        u32 bi = i * 4;
        verts[bi + 0] = {p.x - hs, p.y - hs, 0, 0, col};
        verts[bi + 1] = {p.x + hs, p.y - hs, 1, 0, col};
        verts[bi + 2] = {p.x - hs, p.y + hs, 0, 1, col};
        verts[bi + 3] = {p.x + hs, p.y + hs, 1, 1, col};
    }

    void* vb_data = renderer.map_buffer(vb_);
    if (!vb_data) return;
    memcpy(vb_data, verts.data(), verts.size() * sizeof(ParticleVert));
    renderer.unmap_buffer(vb_);

    renderer.draw_indexed(vb_, ib_, shader_, alive_ * 6);
}

// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../core/math.hpp"
#include "renderer.hpp"
#include <vector>

// ---------------------------------------------------------------------------
// CPU-driven particle system
// ---------------------------------------------------------------------------
struct Particle {
    f32 x, y;
    f32 vx, vy;
    f32 life, max_life;
    f32 size;
    u8 r, g, b, a;
};

class ParticleSystem {
public:
    ParticleSystem();
    ~ParticleSystem();

    void init(Renderer& renderer, u32 max_particles = 10000);
    void shutdown();

    void emit(f32 x, f32 y, f32 spread, f32 speed, f32 life,
              f32 size = 4.0f, u8 r = 255, u8 g = 255, u8 b = 255, u8 a = 255,
              u32 count = 1);

    void update(f32 dt);
    void render(Renderer& renderer);

    void clear();

    u32 alive_count() const { return alive_; }

private:
    struct ParticleVert { f32 x, y; f32 u, v; u32 col; };

    std::vector<Particle> particles_;
    u32 max_particles_;
    u32 alive_{0};

    Renderer* renderer_{nullptr};
    ShaderHandle shader_{INVALID_SHADER};
    BufferHandle vb_{INVALID_BUFFER};
    BufferHandle ib_{INVALID_BUFFER};
    bool initialized_{false};
};

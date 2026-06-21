// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "renderer.hpp"
#include "../physics/fluid.hpp"
#include <vector>

// ---------------------------------------------------------------------------
// Screen-space fluid visualizer
// ---------------------------------------------------------------------------
class FluidRenderer {
public:
    FluidRenderer();
    ~FluidRenderer();

    void init(Renderer& renderer);
    void shutdown();

    void render(Renderer& renderer, FluidSystem& fluid,
                f32 cam_x, f32 cam_y, f32 half_w, f32 half_h);

private:
    struct FluidVert { f32 x, y; f32 u, v; f32 r, g, b, a; };

    Renderer* renderer_{nullptr};
    ShaderHandle shader_{INVALID_SHADER};
    ShaderHandle steam_shader_{INVALID_SHADER};
    ShaderHandle solid_shader_{INVALID_SHADER};
    BufferHandle vp_cb_{INVALID_BUFFER};
    BufferHandle vb_{INVALID_BUFFER};
    BufferHandle ib_{INVALID_BUFFER};
    bool initialized_{false};

    static constexpr u32 MAX_PARTICLE_VERTS = 65536 * 4;
};

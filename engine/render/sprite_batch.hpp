// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../core/math.hpp"
#include "renderer.hpp"

constexpr u32 MAX_SPRITES = 5000;
constexpr u32 SPRITE_VERTS = 4;
constexpr u32 SPRITE_INDICES = 6;

class SpriteBatch {
public:
    SpriteBatch();
    ~SpriteBatch();

    SpriteBatch(const SpriteBatch&) = delete;
    SpriteBatch& operator=(const SpriteBatch&) = delete;

    bool init(Renderer& renderer);
    void shutdown();

    void begin(ShaderHandle shader, const Mat4& view_proj);
    void draw_sprite(f32 x, f32 y, f32 w, f32 h,
                     f32 r = 1.0f, f32 g = 1.0f, f32 b = 1.0f, f32 a = 1.0f,
                     f32 u0 = 0.0f, f32 v0 = 0.0f,
                     f32 u1 = 1.0f, f32 v1 = 1.0f,
                     TextureHandle tex = INVALID_TEXTURE);
    void end();
    void flush();

    u32 sprite_count() const;
    u32 draw_call_count() const;

    static ShaderHandle create_default_shader(Renderer& renderer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

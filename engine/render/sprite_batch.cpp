// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "sprite_batch.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <d3d11.h>

#include <cstdio>
#include <cstring>
#include <vector>

// ---------------------------------------------------------------------------
// Vertex
// ---------------------------------------------------------------------------
struct SpriteVertex {
    f32 x, y, z;
    f32 u, v;
    f32 r, g, b, a;
};

static constexpr u32 VERTEX_STRIDE = sizeof(SpriteVertex);
static constexpr u32 MAX_VERTICES = MAX_SPRITES * SPRITE_VERTS;

// ---------------------------------------------------------------------------
// Default sprite shader with column-major matrix
// ---------------------------------------------------------------------------
static const char sprite_vs_src[] =
    "cbuffer ViewProj : register(b0) {\n"
    "  column_major float4x4 viewProj;\n"
    "}\n"
    "struct VSIn {\n"
    "  float3 pos : POSITION;\n"
    "  float2 uv  : TEXCOORD;\n"
    "  float4 col : COLOR;\n"
    "};\n"
    "struct PSIn {\n"
    "  float4 pos : SV_POSITION;\n"
    "  float2 uv  : TEXCOORD;\n"
    "  float4 col : COLOR;\n"
    "};\n"
    "PSIn main(VSIn inp) {\n"
    "  PSIn o;\n"
    "  o.pos = mul(viewProj, float4(inp.pos, 1.0));\n"
    "  o.uv  = inp.uv;\n"
    "  o.col = inp.col;\n"
    "  return o;\n"
    "}\n";

static const char sprite_ps_src[] =
    "Texture2D    tex  : register(t0);\n"
    "SamplerState samp : register(s0);\n"
    "struct PSIn {\n"
    "  float4 pos : SV_POSITION;\n"
    "  float2 uv  : TEXCOORD;\n"
    "  float4 col : COLOR;\n"
    "};\n"
    "float4 main(PSIn inp) : SV_TARGET {\n"
    "  return tex.Sample(samp, inp.uv) * inp.col;\n"
    "}\n";

// ---------------------------------------------------------------------------
// SpriteBatch::Impl
// ---------------------------------------------------------------------------
struct SpriteBatch::Impl {
    Renderer* renderer_{nullptr};
    BufferHandle vb_{INVALID_BUFFER};
    BufferHandle ib_{INVALID_BUFFER};
    ShaderHandle shader_{INVALID_SHADER};
    BufferHandle cb_{INVALID_BUFFER};

    TextureHandle current_tex_{INVALID_TEXTURE};
    TextureHandle fallback_tex_{INVALID_TEXTURE};

    std::vector<SpriteVertex> vertices_;
    u32 pending_{0};
    u32 draw_calls_{0};
    bool inside_{false};
    bool initialized_{false};
};

// ---------------------------------------------------------------------------
// SpriteBatch
// ---------------------------------------------------------------------------
SpriteBatch::SpriteBatch() = default;
SpriteBatch::~SpriteBatch() { shutdown(); }

bool SpriteBatch::init(Renderer& renderer) {
    auto i = std::make_unique<Impl>();
    i->renderer_ = &renderer;

    // Dynamic vertex buffer
    i->vb_ = renderer.create_vertex_buffer(
        nullptr, MAX_VERTICES * VERTEX_STRIDE, VERTEX_STRIDE,
        BufferUsage::DYNAMIC);
    if (i->vb_ == INVALID_BUFFER) {
        fprintf(stderr, "SpriteBatch: failed to create dynamic VB\n");
        return false;
    }

    // Pre-filled index buffer (16-bit)
    std::vector<u16> indices(MAX_SPRITES * SPRITE_INDICES);
    for (u32 q = 0; q < MAX_SPRITES; ++q) {
        u32 base = q * SPRITE_VERTS;
        u32 idx  = q * SPRITE_INDICES;
        indices[idx + 0] = static_cast<u16>(base + 0);
        indices[idx + 1] = static_cast<u16>(base + 1);
        indices[idx + 2] = static_cast<u16>(base + 2);
        indices[idx + 3] = static_cast<u16>(base + 0);
        indices[idx + 4] = static_cast<u16>(base + 2);
        indices[idx + 5] = static_cast<u16>(base + 3);
    }

    i->ib_ = renderer.create_index_buffer(
        indices.data(), static_cast<u32>(indices.size()), sizeof(u16));
    if (i->ib_ == INVALID_BUFFER) {
        fprintf(stderr, "SpriteBatch: failed to create IB\n");
        renderer.destroy_buffer(i->vb_);
        return false;
    }

    i->vertices_.reserve(MAX_VERTICES);

    // Create 1x1 white fallback texture
    u32 white_pixel = 0xFFFFFFFF;
    i->fallback_tex_ = renderer.create_texture(1, 1, &white_pixel);
    if (i->fallback_tex_ == INVALID_TEXTURE) {
        fprintf(stderr, "SpriteBatch: failed to create fallback white texture\n");
        renderer.destroy_buffer(i->vb_);
        renderer.destroy_buffer(i->ib_);
        return false;
    }

    impl_ = std::move(i);
    impl_->initialized_ = true;
    return true;
}

void SpriteBatch::shutdown() {
    if (!impl_ || !impl_->initialized_) return;
    if (impl_->renderer_) {
        if (impl_->vb_ != INVALID_BUFFER)
            impl_->renderer_->destroy_buffer(impl_->vb_);
        if (impl_->ib_ != INVALID_BUFFER)
            impl_->renderer_->destroy_buffer(impl_->ib_);
        if (impl_->cb_ != INVALID_BUFFER)
            impl_->renderer_->destroy_buffer(impl_->cb_);
        if (impl_->shader_ != INVALID_SHADER)
            impl_->renderer_->destroy_shader(impl_->shader_);
        if (impl_->fallback_tex_ != INVALID_TEXTURE)
            impl_->renderer_->destroy_texture(impl_->fallback_tex_);
    }
    impl_.reset();
}

void SpriteBatch::begin(ShaderHandle shader, const Mat4& view_proj) {
    if (!impl_) return;
    impl_->shader_ = shader;
    impl_->pending_ = 0;
    impl_->draw_calls_ = 0;
    impl_->vertices_.clear();
    impl_->current_tex_ = INVALID_TEXTURE;
    impl_->inside_ = true;

    // Upload view-proj matrix to constant buffer
    if (impl_->cb_ != INVALID_BUFFER) {
        void* mapped = impl_->renderer_->map_buffer(impl_->cb_);
        if (mapped) {
            memcpy(mapped, &view_proj, sizeof(Mat4));
            impl_->renderer_->unmap_buffer(impl_->cb_);
        }
    }
}

void SpriteBatch::draw_sprite(f32 x, f32 y, f32 w, f32 h,
                               f32 r, f32 g, f32 b, f32 a,
                               f32 u0, f32 v0, f32 u1, f32 v1,
                               TextureHandle tex) {
    if (!impl_ || !impl_->inside_) return;

    // Auto-flush on texture change
    TextureHandle actual_tex = (tex != INVALID_TEXTURE) ? tex : impl_->fallback_tex_;
    if (actual_tex != impl_->current_tex_) {
        flush();
        impl_->current_tex_ = actual_tex;
    }

    if (impl_->pending_ >= MAX_SPRITES) flush();

    f32 x1 = x, y1 = y;
    f32 x2 = x + w, y2 = y + h;

    impl_->vertices_.push_back({x2, y1, 0.0f, u1, v0, r, g, b, a});
    impl_->vertices_.push_back({x1, y1, 0.0f, u0, v0, r, g, b, a});
    impl_->vertices_.push_back({x1, y2, 0.0f, u0, v1, r, g, b, a});
    impl_->vertices_.push_back({x2, y2, 0.0f, u1, v1, r, g, b, a});
    impl_->pending_++;
}

void SpriteBatch::end() {
    if (!impl_ || !impl_->inside_) return;
    flush();
    impl_->inside_ = false;
}

void SpriteBatch::flush() {
    if (!impl_ || impl_->pending_ == 0) return;

    u32 vertex_count = impl_->pending_ * SPRITE_VERTS;

    void* mapped = impl_->renderer_->map_buffer(impl_->vb_);
    if (!mapped) {
        fprintf(stderr, "SpriteBatch: map VB failed\n");
        impl_->pending_ = 0;
        impl_->vertices_.clear();
        return;
    }
    memcpy(mapped, impl_->vertices_.data(), vertex_count * VERTEX_STRIDE);
    impl_->renderer_->unmap_buffer(impl_->vb_);

    if (impl_->cb_ == INVALID_BUFFER) {
        impl_->cb_ = impl_->renderer_->create_constant_buffer(sizeof(Mat4));
        if (impl_->cb_ == INVALID_BUFFER) {
            fprintf(stderr, "SpriteBatch: failed to create cbuffer\n");
            impl_->pending_ = 0;
            impl_->vertices_.clear();
            return;
        }
        Mat4 identity = Mat4::identity();
        void* cb_map = impl_->renderer_->map_buffer(impl_->cb_);
        if (cb_map) {
            memcpy(cb_map, &identity, sizeof(Mat4));
            impl_->renderer_->unmap_buffer(impl_->cb_);
        }
    }

    impl_->renderer_->set_vs_constant_buffer(0, impl_->cb_);

    // Bind current texture before drawing
    TextureHandle bind_tex = (impl_->current_tex_ != INVALID_TEXTURE)
                               ? impl_->current_tex_
                               : impl_->fallback_tex_;
    impl_->renderer_->set_ps_texture(0, bind_tex);

    impl_->renderer_->draw_indexed(
        impl_->vb_, impl_->ib_, impl_->shader_,
        impl_->pending_ * SPRITE_INDICES);

    impl_->draw_calls_++;
    impl_->pending_ = 0;
    impl_->vertices_.clear();
}

u32 SpriteBatch::sprite_count() const { return impl_ ? impl_->pending_ : 0; }
u32 SpriteBatch::draw_call_count() const { return impl_ ? impl_->draw_calls_ : 0; }

// ---------------------------------------------------------------------------
// Default shader factory
// ---------------------------------------------------------------------------
ShaderHandle SpriteBatch::create_default_shader(Renderer& renderer) {
    VertexAttrib attribs[] = {
        {"POSITION", 0, 3, 0},
        {"TEXCOORD", 0, 2, 12},
        {"COLOR",    0, 4, 20},
    };
    return renderer.create_shader(sprite_vs_src, sprite_ps_src, attribs, 3);
}

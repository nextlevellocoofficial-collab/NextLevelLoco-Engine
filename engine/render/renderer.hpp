// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include <memory>

struct VertexAttrib {
    const char* name;
    u32 index;
    u8 components;
    u32 offset;
};

using BufferHandle = u32;
using ShaderHandle = u32;
using TextureHandle = u32;

struct MeshData {
    BufferHandle vertex_buffer;
    BufferHandle index_buffer;
    u32 index_count;
    u32 vertex_count;
};

enum class BufferUsage : u8 {
    STATIC,
    DYNAMIC
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(u32 width, u32 height, const char* title);
    void shutdown();

    void pump_events();
    void begin_frame(f32 r, f32 g, f32 b, f32 a);
    void end_frame();

    bool should_close() const;
    u32 width() const;
    u32 height() const;

    BufferHandle create_vertex_buffer(const void* data, u32 size, u32 stride,
                                       BufferUsage usage = BufferUsage::STATIC);
    BufferHandle create_index_buffer(const void* data, u32 count, u32 stride);
    void destroy_buffer(BufferHandle buf);

    void* map_buffer(BufferHandle buf);
    void unmap_buffer(BufferHandle buf);

    BufferHandle create_constant_buffer(u32 size);
    void set_vs_constant_buffer(u32 slot, BufferHandle buf);
    void set_ps_constant_buffer(u32 slot, BufferHandle buf);

    ShaderHandle create_shader(const char* vs_src, const char* ps_src,
                               const VertexAttrib* attribs, u32 num_attribs);
    void destroy_shader(ShaderHandle sh);

    void draw(BufferHandle vb, ShaderHandle sh, u32 vertex_count);
    void draw_indexed(BufferHandle vb, BufferHandle ib, ShaderHandle sh,
                      u32 index_count);

    TextureHandle create_texture_from_dds(const char* filepath);
    TextureHandle create_texture(u32 width, u32 height, const void* pixels);
    void destroy_texture(TextureHandle tex);
    void set_ps_texture(u32 slot, TextureHandle tex);

    MeshData load_obj_mesh(const char* filepath);
    MeshData create_mesh(const Vertex3D* vertices, u32 vertex_count,
                         const u32* indices, u32 index_count);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    u32 width_{1280};
    u32 height_{720};
    bool initialized_{false};
    bool close_requested_{false};
};

static constexpr BufferHandle INVALID_BUFFER = 0xFFFFFFFF;
static constexpr ShaderHandle INVALID_SHADER = 0xFFFFFFFF;
static constexpr TextureHandle INVALID_TEXTURE = 0xFFFFFFFF;

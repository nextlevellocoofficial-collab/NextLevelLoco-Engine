// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "engine/engine.hpp"

#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <cstring>

static const char* sprite_vs = R"(
struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
cbuffer cb_vs : register(b0) {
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

static const char* sprite_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};
Texture2D    tex : register(t0);
SamplerState sam : register(s0);
float4 main(PSIn i) : SV_Target {
    return tex.Sample(sam, i.uv) * i.col;
}
)";

static const char* mesh_vs = R"(
struct VSOut {
    float4 pos : SV_Position;
    float3 norm : NORMAL;
};
cbuffer cb_mvp : register(b0) {
    float4x4 mvp;
};
VSOut main(float3 pos : POSITION, float3 norm : NORMAL, float2 uv : TEXCOORD0) {
    VSOut o;
    o.pos = mul(mvp, float4(pos, 1.0f));
    o.norm = norm;
    return o;
}
)";

static const char* mesh_ps = R"(
struct PSIn {
    float4 pos : SV_Position;
    float3 norm : NORMAL;
};
cbuffer cb_light : register(b1) {
    float4 light_dir;
    float4 light_color;
    float4 ambient;
};
struct PSOut {
    float4 col : SV_Target;
};
PSOut main(PSIn i) : SV_Target {
    float3 n = normalize(i.norm);
    float3 l = normalize(light_dir.xyz);
    float diff = max(dot(n, -l), 0.0f);
    float3 c = ambient.xyz + light_color.xyz * diff;
    PSOut o;
    o.col = float4(c, 1.0f);
    return o;
}
)";

struct GameState {
    Entity player;
    std::vector<Entity> boxes;
    AudioHandle music, hit_sfx;
    ShaderHandle sprite_shader, mesh_shader;
    BufferHandle vp_cbuffer, mvp_cbuffer, light_cbuffer;
    TextureHandle white_tex;
    u32 cube_vb, cube_ib;
    f32 cube_angle;
    int last_vel_x, last_vel_y;

    FluidEmitter rain_emitter, magma_emitter;
    f32 time_since_stats;
};

static ShaderHandle make_sprite_shader(Renderer& r) {
    VertexAttrib a[] = {
        {"POSITION", 0, 2, 0},
        {"TEXCOORD", 0, 2, 8},
        {"COLOR", 0, 4, 16},
    };
    return r.create_shader(sprite_vs, sprite_ps, a, 3);
}

static ShaderHandle make_mesh_shader(Renderer& r) {
    VertexAttrib a[] = {
        {"POSITION", 0, 3, 0},
        {"NORMAL", 0, 3, 12},
        {"TEXCOORD", 0, 2, 24},
    };
    return r.create_shader(mesh_vs, mesh_ps, a, 3);
}

static void build_cube_mesh(Renderer& r, u32& vb, u32& ib) {
    struct Face { f32 nx, ny, nz; f32 px, py, pz; f32 ux, uy, uz; f32 vx, vy, vz; };
    Face faces[6] = {
        { 0, 0, 1,   1,0,0,   0,1,0,   0,0,0.5f },
        { 0, 0,-1,  -1,0,0,   0,1,0,   0,0,-0.5f },
        { 1, 0, 0,   0,0,1,   0,1,0,   0.5f,0,0 },
        {-1, 0, 0,   0,0,-1,  0,1,0,  -0.5f,0,0 },
        { 0, 1, 0,   1,0,0,   0,0,1,   0,0.5f,0 },
        { 0,-1, 0,   1,0,0,   0,0,-1,  0,-0.5f,0 },
    };

    std::vector<Vertex3D> verts;
    std::vector<u32> idx;
    for (auto& f : faces) {
        u32 base = (u32)verts.size();
        f32 ux = f.ux, uy = f.uy, uz = f.uz;
        f32 vx = f.vx, vy = f.vy, vz = f.vz;
        f32 px = f.px, py = f.py, pz = f.pz;

        verts.push_back({ px - ux + vx, py - uy + vy, pz - uz + vz, f.nx, f.ny, f.nz, 0,1, 1,1,1,1 });
        verts.push_back({ px + ux + vx, py + uy + vy, pz + uz + vz, f.nx, f.ny, f.nz, 1,1, 1,1,1,1 });
        verts.push_back({ px + ux - vx, py + uy - vy, pz + uz - vz, f.nx, f.ny, f.nz, 1,0, 1,1,1,1 });
        verts.push_back({ px - ux - vx, py - uy - vy, pz - uz - vz, f.nx, f.ny, f.nz, 0,0, 1,1,1,1 });

        idx.push_back(base+0); idx.push_back(base+1); idx.push_back(base+2);
        idx.push_back(base+0); idx.push_back(base+2); idx.push_back(base+3);
    }

    u32 vs = (u32)verts.size();
    u32 is = (u32)idx.size();
    vb = r.create_vertex_buffer(verts.data(), vs * sizeof(Vertex3D), sizeof(Vertex3D), BufferUsage::STATIC);
    ib = r.create_index_buffer(idx.data(), is, sizeof(u32));
}

int main() {
    srand((u32)time(nullptr));

    GameState gs{};

    Engine engine;
    if (!engine.init(1280, 720, "Nature Cycle — Fluid Simulation")) {
        fprintf(stderr, "Engine init failed\n");
        return 1;
    }

    auto& r = engine.renderer();
    auto& ecs = engine.ecs();
    auto& input = engine.input();
    auto& audio = engine.audio();
    auto& dbg = engine.debug_ui();
    auto& particles_sys = engine.particles();
    auto& fluid = engine.fluid();
    auto& net = engine.network();

    // Shaders
    gs.sprite_shader = make_sprite_shader(r);
    gs.mesh_shader = make_mesh_shader(r);
    gs.vp_cbuffer = r.create_constant_buffer(sizeof(f32) * 16);
    gs.mvp_cbuffer = r.create_constant_buffer(sizeof(f32) * 16);

    // Light cb: dir (xyz + w), color (xyz + w), ambient (xyz + w)
    gs.light_cbuffer = r.create_constant_buffer(sizeof(f32) * 4 * 3);

    // White texture
    u32 white_pixel = 0xFFFFFFFF;
    gs.white_tex = r.create_texture(1, 1, &white_pixel);

    // 3D cube
    build_cube_mesh(r, gs.cube_vb, gs.cube_ib);

    // Audio
    gs.music = audio.create_tone(440.0f, 0.5f, 0.15f);
    gs.hit_sfx = audio.create_tone(220.0f, 0.1f, 0.3f);
    audio.play_sound(gs.music, true);
    (void)gs.hit_sfx;

    // Player
    gs.player = ecs.create();
    ecs.add_component<Position>(gs.player, 0.0f, 0.0f);
    ecs.add_component<RigidBody>(gs.player, 1.0f, 0.3f);
    ecs.add_component<BoxCollider>(gs.player, 14.0f, 14.0f);

    // Physics towers (two platforms of boxes for fluid to interact with)
    {
        f32 x = -120.0f;
        for (u32 t = 0; t < 2; ++t) {
            for (u32 i = 0; i < 10; ++i) {
                Entity e = ecs.create();
                ecs.add_component<Position>(e, x, 840.0f + i * 30.0f);
                ecs.add_component<RigidBody>(e, 1.0f, 0.3f);
                ecs.add_component<BoxCollider>(e, 14.0f, 14.0f);
                gs.boxes.push_back(e);
            }
            x += 240.0f;
        }
    }

    // ---------- Fluid Setup ----------
    // Fluid domain
    fluid.bound_x1 = -700.0f;
    fluid.bound_x2 = 700.0f;
    fluid.bound_y1 = -800.0f;
    fluid.bound_y2 = 800.0f;

    // SPH parameters
    fluid.kernel_h = 24.0f;
    fluid.rest_density = 1.0f;
    fluid.gas_constant = 5.0f;
    fluid.viscosity = 0.3f;
    fluid.surface_tension = 0.1f;

    // Thermodynamics
    fluid.evaporation_temp = 90.0f;
    fluid.freezing_temp = 5.0f;
    fluid.ambient_temp = 25.0f;

    // Rain emitter (cold water from top)
    gs.rain_emitter = {};
    gs.rain_emitter.x = 0.0f;
    gs.rain_emitter.y = 750.0f;
    gs.rain_emitter.rate = 6.0f;
    gs.rain_emitter.speed = 80.0f;
    gs.rain_emitter.spread = 0.8f;
    gs.rain_emitter.temperature = 15.0f;
    gs.rain_emitter.mass = 0.5f;
    gs.rain_emitter.phase = FluidPhase::LIQUID;

    // Magma emitter (hot source at bottom-right)
    gs.magma_emitter = {};
    gs.magma_emitter.x = 300.0f;
    gs.magma_emitter.y = -750.0f;
    gs.magma_emitter.rate = 4.0f;
    gs.magma_emitter.speed = 60.0f;
    gs.magma_emitter.spread = 0.5f;
    gs.magma_emitter.temperature = 200.0f;
    gs.magma_emitter.mass = 0.8f;
    gs.magma_emitter.phase = FluidPhase::LIQUID;

    // Cold plate (freezing zone at top-left)
    // Emit cold particles from top-left to simulate cold air
    gs.time_since_stats = 0.0f;

    // Network socket example
    SocketHandle sock = net.create_socket(0);
    (void)sock;

    // Light data
    {
        struct LightData { f32 dir[4]; f32 color[4]; f32 ambient[4]; };
        LightData ld;
        ld.dir[0] = 0.5f; ld.dir[1] = -1.0f; ld.dir[2] = 0.3f; ld.dir[3] = 0.0f;
        ld.color[0] = 1.0f; ld.color[1] = 0.95f; ld.color[2] = 0.9f; ld.color[3] = 1.0f;
        ld.ambient[0] = 0.3f; ld.ambient[1] = 0.3f; ld.ambient[2] = 0.35f; ld.ambient[3] = 1.0f;
        void* data = r.map_buffer(gs.light_cbuffer);
        if (data) { memcpy(data, &ld, sizeof(ld)); r.unmap_buffer(gs.light_cbuffer); }
    }

    engine.set_frame_callback([&](Renderer& r, ECS& ecs, Input& input, f32 dt) {
        (void)dt;
        auto& e = engine;

        // --- Fluid emission ---
        fluid.emit(gs.rain_emitter, dt);
        fluid.emit(gs.magma_emitter, dt);

        // --- Player control ---
        auto* rb = ecs.get_component<RigidBody>(gs.player);
        auto* pos = ecs.get_component<Position>(gs.player);
        f32 move_speed = 400.0f;
        int mvx = 0, mvy = 0;

        if (input.is_key_down(Key::LEFT))  mvx = -1;
        if (input.is_key_down(Key::RIGHT)) mvx = 1;
        if (input.is_key_down(Key::UP))    mvy = -1;
        if (input.is_key_down(Key::DOWN))  mvy = 1;

        if (input.is_gamepad_connected()) {
            f32 lx = input.gamepad_left_x();
            f32 ly = input.gamepad_left_y();
            if (lx > 0.3f) mvx = 1; else if (lx < -0.3f) mvx = -1;
            if (ly > 0.3f) mvy = 1; else if (ly < -0.3f) mvy = -1;
        }

        if (rb) {
            rb->vx += (f32)mvx * move_speed * 0.016f;
            rb->vy += (f32)mvy * move_speed * 0.016f;
            i32 vel_change = abs((int)rb->vx - gs.last_vel_x) + abs((int)rb->vy - gs.last_vel_y);
            if (vel_change > 50 && !audio.is_playing(gs.hit_sfx)) {
                audio.play_sound(gs.hit_sfx, false);
                if (pos) particles_sys.emit(pos->x, pos->y, 20.0f, 200.0f, 0.5f, 4.0f, 255, 200, 100, 255, 20);
            }
            gs.last_vel_x = (int)rb->vx;
            gs.last_vel_y = (int)rb->vy;
        }

        // --- Camera ---
        f32 cam_x = pos ? pos->x : 0.0f;
        f32 cam_y = pos ? pos->y : 0.0f;
        f32 half_w = (f32)r.width() * 0.5f;
        f32 half_h = (f32)r.height() * 0.5f;
        Mat4 vp = Mat4::orthographic(cam_x - half_w, cam_x + half_w,
                                      cam_y + half_h, cam_y - half_h, -1.0f, 1.0f);

        // --- Render boxes ---
        void* vp_data = r.map_buffer(gs.vp_cbuffer);
        if (vp_data) { memcpy(vp_data, vp.m, 64); r.unmap_buffer(gs.vp_cbuffer); }

        r.set_vs_constant_buffer(0, gs.vp_cbuffer);
        r.set_ps_texture(0, gs.white_tex);

        ecs.view<RigidBody, BoxCollider, Position>().each([&](Entity entity) {
            auto* p = ecs.get_component<Position>(entity);
            auto* box = ecs.get_component<BoxCollider>(entity);
            auto* rb = ecs.get_component<RigidBody>(entity);
            if (!p || !box) return;

            f32 x = p->x, y = p->y;
            f32 hw = box->hw, hh = box->hh;
            f32 r2, g2, b2;
            if (rb && rb->is_sleeping) {
                r2 = 0.35f; g2 = 0.35f; b2 = 0.35f;
            } else {
                r2 = 0.6f; g2 = 0.5f; b2 = 0.2f;
            }

            Vertex2D verts[4] = {
                {x - hw, y - hh, 0,0, r2, g2, b2, 1},
                {x + hw, y - hh, 1,0, r2, g2, b2, 1},
                {x - hw, y + hh, 0,1, r2, g2, b2, 1},
                {x + hw, y + hh, 1,1, r2, g2, b2, 1},
            };
            if (entity == gs.player) {
                for (auto& v : verts) { v.r = 0.2f; v.g = 0.7f; v.b = 1.0f; }
            }

            u32 idx[6] = {0,1,2, 1,3,2};
            auto vb = r.create_vertex_buffer(verts, sizeof(verts), sizeof(Vertex2D), BufferUsage::DYNAMIC);
            auto ib = r.create_index_buffer(idx, 6, sizeof(u32));
            r.draw_indexed(vb, ib, gs.sprite_shader, 6);
            r.destroy_buffer(vb);
            r.destroy_buffer(ib);
        });
        r.set_ps_texture(0, INVALID_TEXTURE);

        // --- 3D rotating cube ---
        {
            gs.cube_angle += 0.02f;
            f32 cube_size = 80.0f;
            Mat4 model = Mat4::identity();
            model = model * Mat4::translation(cam_x, cam_y - 80.0f, 0.0f);
            model = model * Mat4::rotation_x(gs.cube_angle * 0.7f);
            model = model * Mat4::rotation_y(gs.cube_angle);
            model = model * Mat4::scale(cube_size, cube_size, cube_size);

            f32 aspect = (f32)r.width() / (f32)r.height();
            Mat4 proj = Mat4::perspective(1.047f, aspect, 1.0f, 2000.0f);
            Vec3 eye = {cam_x, cam_y, 800.0f};
            Vec3 target = {cam_x, cam_y, 0.0f};
            Vec3 up = {0.0f, 1.0f, 0.0f};
            Mat4 view = Mat4::look_at(eye, target, up);
            Mat4 mvp = proj * view * model;

            void* mvp_data = r.map_buffer(gs.mvp_cbuffer);
            if (mvp_data) { memcpy(mvp_data, mvp.m, 64); r.unmap_buffer(gs.mvp_cbuffer); }

            r.set_vs_constant_buffer(0, gs.mvp_cbuffer);
            r.set_ps_constant_buffer(1, gs.light_cbuffer);
            r.draw_indexed({gs.cube_vb}, {gs.cube_ib}, gs.mesh_shader, 36);
        }

        // --- Particles near player ---
        if (pos) {
            particles_sys.emit(pos->x, pos->y, 5.0f, 30.0f, 0.8f, 2.0f, 100, 150, 255, 80, 1);
        }

        // --- Debug UI: Nature Cycle overlay ---
        {
            u32 liq = fluid.particle_count(FluidPhase::LIQUID);
            u32 gas = fluid.particle_count(FluidPhase::GAS);
            u32 sol = fluid.particle_count(FluidPhase::SOLID);

            dbg.text("Nature Cycle", "v0.3.0 — SPH + Thermodynamics");
            dbg.text("FPS", "%.1f", 1.0f / (dt + 0.0001f));
            dbg.text("Fluid", "Liquid:%u  Steam:%u  Ice:%u  Total:%u",
                     liq, gas, sol, liq + gas + sol);
            dbg.text("Boxes", "%zu alive", gs.boxes.size() + 1);
            dbg.text("Particles", "%u", particles_sys.alive_count());
            dbg.text("Pos", "%.0f, %.0f", pos ? pos->x : 0, pos ? pos->y : 0);

            dbg.text("Emit", "Rain:%.0f/s  Magma:%.0f/s",
                     gs.rain_emitter.rate, gs.magma_emitter.rate);

            // Legend
            dbg.text("Legend", "[~] Water  [~] Steam  [~] Ice");
            dbg.text("Controls", "Arrows/WASD: Move, ESC: Exit");

            // Cold zone indicator at top-left
            dbg.text("Freeze", "Top-left: 5°C ice zone");

            // Mini compass: show where key features are relative to player
            f32 rain_x = gs.rain_emitter.x - (pos ? pos->x : 0);
            f32 rain_y = gs.rain_emitter.y - (pos ? pos->y : 0);
            f32 mag_x = gs.magma_emitter.x - (pos ? pos->x : 0);
            f32 mag_y = gs.magma_emitter.y - (pos ? pos->y : 0);
            dbg.text("Rain", "%.0f %.0f away", rain_x, rain_y);
            dbg.text("Magma", "%.0f %.0f away", mag_x, mag_y);

            dbg.add_timing("Frame", dt * 1000.0f);
        }
    });

    engine.run();
    return 0;
}

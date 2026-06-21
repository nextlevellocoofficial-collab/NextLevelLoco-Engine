// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include <cstdint>
#include <chrono>

using u8   = uint8_t;
using u16  = uint16_t;
using u32  = uint32_t;
using u64  = uint64_t;
using i8   = int8_t;
using i16  = int16_t;
using i32  = int32_t;
using i64  = int64_t;
using f32  = float;
using f64  = double;
using usize = size_t;

struct Vec2 { f32 x, y; };
struct alignas(16) Vec4 { f32 x, y, z, w; };

struct Vec3 {
    f32 x, y, z;
    Vec3() = default;
    Vec3(f32 x_, f32 y_, f32 z_) : x(x_), y(y_), z(z_) {}
};

struct Position {
    f32 x, y;
    Position() = default;
    Position(f32 x_, f32 y_) : x(x_), y(y_) {}
};

struct Vertex2D {
    f32 x, y;
    f32 u, v;
    f32 r, g, b, a;
};

struct Vertex3D {
    f32 px, py, pz;
    f32 nx, ny, nz;
    f32 u, v;
    f32 r, g, b, a;
};

struct Transform3D {
    f32 x, y, z;
    f32 rx, ry, rz;
    f32 sx, sy, sz;
    Transform3D() : x(0), y(0), z(0), rx(0), ry(0), rz(0), sx(1), sy(1), sz(1) {}
};

using Timestep = std::chrono::duration<f32, std::chrono::seconds::period>;

constexpr usize MAX_ENTITIES = 65535;
constexpr usize MAX_COMPONENTS = 64;

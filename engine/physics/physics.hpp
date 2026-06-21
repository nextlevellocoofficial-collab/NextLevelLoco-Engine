// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../ecs/ecs.hpp"

struct RigidBody {
    f32 mass;
    f32 inv_mass;
    f32 vx, vy;
    f32 gravity_scale;
    f32 friction;
    f32 restitution;

    // sleep
    bool is_sleeping;
    f32 sleep_timer;
    static constexpr f32 SLEEP_LINEAR_THRESHOLD = 0.1f;
    static constexpr f32 SLEEP_TIME_THRESHOLD = 0.5f;

    RigidBody()
        : mass(1.0f), inv_mass(1.0f), vx(0.0f), vy(0.0f)
        , gravity_scale(1.0f), friction(0.5f), restitution(0.1f)
        , is_sleeping(false), sleep_timer(0.0f) {}
    RigidBody(f32 mass_, f32 gs)
        : mass(mass_)
        , inv_mass(mass_ > 0.0f ? 1.0f / mass_ : 0.0f)
        , vx(0.0f), vy(0.0f)
        , gravity_scale(gs), friction(0.5f), restitution(0.1f)
        , is_sleeping(false), sleep_timer(0.0f) {}
    RigidBody(f32 mass_, f32 vx_, f32 vy_, f32 gs)
        : mass(mass_)
        , inv_mass(mass_ > 0.0f ? 1.0f / mass_ : 0.0f)
        , vx(vx_), vy(vy_)
        , gravity_scale(gs), friction(0.5f), restitution(0.1f)
        , is_sleeping(false), sleep_timer(0.0f) {}

    void wake_up() {
        is_sleeping = false;
        sleep_timer = 0.0f;
    }
};

struct BoxCollider {
    f32 hw, hh;

    BoxCollider() : hw(16.0f), hh(16.0f) {}
    BoxCollider(f32 half_w, f32 half_h) : hw(half_w), hh(half_h) {}
};

struct Contact {
    f32 nx, ny;
    f32 penetration;
};

struct Manifold {
    Entity a;
    Entity b;
    Contact contact;
};

class Physics {
public:
    Physics();
    ~Physics() = default;

    Physics(const Physics&) = delete;
    Physics& operator=(const Physics&) = delete;

    bool init();
    void shutdown();
    void update(f32 dt, ECS& ecs);

    f32 gravity_x{0.0f};
    f32 gravity_y{-981.0f};
    u32 solver_iterations{6};
    f32 baumgarte{0.3f};
    f32 penetration_slop{0.02f};
    f32 sleep_time_threshold{RigidBody::SLEEP_TIME_THRESHOLD};
    f32 sleep_linear_threshold{RigidBody::SLEEP_LINEAR_THRESHOLD};

private:
    bool initialized_{false};
};

struct AABB {
    f32 min_x, min_y;
    f32 max_x, max_y;
};

inline AABB aabb_from_box(const Position& pos, const BoxCollider& box) {
    return {pos.x - box.hw, pos.y - box.hh,
            pos.x + box.hw, pos.y + box.hh};
}

inline bool aabb_overlap(const AABB& a, const AABB& b) {
    return a.min_x < b.max_x && a.max_x > b.min_x &&
           a.min_y < b.max_y && a.max_y > b.min_y;
}

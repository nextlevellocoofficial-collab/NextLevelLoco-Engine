// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "physics.hpp"
#include "grid.hpp"

#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>

static thread_local std::vector<Entity> s_bodies;
static thread_local std::vector<AABB> s_aabbs;
static thread_local UniformGrid s_grid(2.0f, 64, 64);
static thread_local std::vector<Entity> s_candidates;
static thread_local std::vector<Manifold> s_manifolds;

Physics::Physics() = default;

bool Physics::init() {
    initialized_ = true;
    return true;
}

void Physics::shutdown() {
    initialized_ = false;
}

void Physics::update(f32 dt, ECS& ecs) {
    if (!initialized_) return;
    if (dt > 1.0f / 30.0f) dt = 1.0f / 30.0f;

    s_bodies.clear();
    s_aabbs.clear();
    s_candidates.clear();

    ecs.view<RigidBody, BoxCollider, Position>().each([&](Entity e) {
        s_bodies.push_back(e);
        auto* pos = ecs.get_component<Position>(e);
        auto* box = ecs.get_component<BoxCollider>(e);
        s_aabbs.push_back(aabb_from_box(*pos, *box));
    });

    u32 count = (u32)s_bodies.size();
    if (count == 0) return;

    f32 sub_dt = dt / 4.0f;

    for (u32 substep = 0; substep < 4; ++substep) {
        // --- Integration ---
        for (u32 i = 0; i < count; ++i) {
            auto* rb = ecs.get_component<RigidBody>(s_bodies[i]);
            if (rb->inv_mass == 0.0f || rb->is_sleeping) continue;

            rb->vy += gravity_y * rb->gravity_scale * sub_dt;
            rb->vx += gravity_x * rb->gravity_scale * sub_dt;

            rb->vx *= 0.999f;
            rb->vy *= 0.999f;

            auto* pos = ecs.get_component<Position>(s_bodies[i]);
            pos->x += rb->vx * sub_dt;
            pos->y += rb->vy * sub_dt;

            auto* box = ecs.get_component<BoxCollider>(s_bodies[i]);
            s_aabbs[i] = aabb_from_box(*pos, *box);
        }

        // --- Build spatial grid (skip sleeping) ---
        s_grid.clear();
        for (u32 i = 0; i < count; ++i) {
            auto* rb = ecs.get_component<RigidBody>(s_bodies[i]);
            if (rb->is_sleeping) continue;
            s_grid.insert(s_bodies[i], s_aabbs[i]);
        }

        // --- Build manifolds via grid ---
        s_manifolds.clear();
        for (u32 i = 0; i < count; ++i) {
            auto* rba = ecs.get_component<RigidBody>(s_bodies[i]);
            if (rba->is_sleeping) continue;

            s_candidates.clear();
            s_grid.query(s_bodies[i], s_aabbs[i], s_candidates);

            for (auto& ce : s_candidates) {
                for (u32 j = 0; j < count; ++j) {
                    if (s_bodies[j].index != ce.index) continue;
                    if (j <= i) break;

                    auto* rbb = ecs.get_component<RigidBody>(s_bodies[j]);
                    if (rba->is_sleeping && rbb->is_sleeping) continue;

                    AABB& a = s_aabbs[i];
                    AABB& b = s_aabbs[j];

                    if (!aabb_overlap(a, b)) break;

                    f32 ox = (std::min)(a.max_x - b.min_x, b.max_x - a.min_x);
                    f32 oy = (std::min)(a.max_y - b.min_y, b.max_y - a.min_y);

                    Manifold mf;
                    mf.a = s_bodies[i];
                    mf.b = s_bodies[j];

                    if (ox < oy) {
                        f32 sign = (a.max_x - b.min_x < b.max_x - a.min_x) ? 1.0f : -1.0f;
                        mf.contact.nx = sign;
                        mf.contact.ny = 0.0f;
                        mf.contact.penetration = ox;
                    } else {
                        f32 sign = (a.max_y - b.min_y < b.max_y - a.min_y) ? 1.0f : -1.0f;
                        mf.contact.nx = 0.0f;
                        mf.contact.ny = sign;
                        mf.contact.penetration = oy;
                    }
                    s_manifolds.push_back(mf);
                    break;
                }
            }
        }

        // --- Sequential impulse solver ---
        for (u32 iter = 0; iter < solver_iterations; ++iter) {
            for (auto& mf : s_manifolds) {
                auto* rba = ecs.get_component<RigidBody>(mf.a);
                auto* rbb = ecs.get_component<RigidBody>(mf.b);
                auto* pa = ecs.get_component<Position>(mf.a);
                auto* pb = ecs.get_component<Position>(mf.b);
                if (!rba || !rbb || !pa || !pb) continue;

                f32 inv_mA = rba->inv_mass;
                f32 inv_mB = rbb->inv_mass;
                f32 total_inv_mass = inv_mA + inv_mB;
                if (total_inv_mass == 0.0f) continue;

                rba->wake_up();
                rbb->wake_up();

                f32 nx = mf.contact.nx;
                f32 ny = mf.contact.ny;

                f32 rel_vn = (rba->vx - rbb->vx) * nx + (rba->vy - rbb->vy) * ny;

                f32 restitution = (std::min)(rba->restitution, rbb->restitution);
                if (rel_vn > 0.0f) restitution = 0.0f;

                f32 jn = -(1.0f + restitution) * rel_vn / total_inv_mass;

                rba->vx += inv_mA * jn * nx;
                rba->vy += inv_mA * jn * ny;
                rbb->vx -= inv_mB * jn * nx;
                rbb->vy -= inv_mB * jn * ny;

                f32 tx = -ny;
                f32 ty = nx;
                f32 rel_vt = (rba->vx - rbb->vx) * tx + (rba->vy - rbb->vy) * ty;

                f32 jt = -rel_vt / total_inv_mass;

                f32 mu = (std::sqrt)(rba->friction * rbb->friction);
                f32 max_friction = mu * jn;

                if (jt > max_friction) jt = max_friction;
                else if (jt < -max_friction) jt = -max_friction;

                rba->vx += inv_mA * jt * tx;
                rba->vy += inv_mA * jt * ty;
                rbb->vx -= inv_mB * jt * tx;
                rbb->vy -= inv_mB * jt * ty;

                f32 pen = mf.contact.penetration;
                if (pen > penetration_slop) {
                    f32 correction = (pen - penetration_slop) * baumgarte / total_inv_mass;
                    pa->x += inv_mA * correction * nx;
                    pa->y += inv_mA * correction * ny;
                    pb->x -= inv_mB * correction * nx;
                    pb->y -= inv_mB * correction * ny;
                }
            }
        }
    }

    // --- Ground plane + walls ---
    for (u32 i = 0; i < count; ++i) {
        auto* rb = ecs.get_component<RigidBody>(s_bodies[i]);
        auto* pos = ecs.get_component<Position>(s_bodies[i]);
        auto* box = ecs.get_component<BoxCollider>(s_bodies[i]);

        if (pos->y - box->hh < -900.0f) {
            pos->y = -900.0f + box->hh;
            if (rb->vy < 0.0f) rb->vy = -rb->vy * rb->restitution;
            rb->wake_up();
        }
        if (pos->x - box->hw < -1000.0f) {
            pos->x = -1000.0f + box->hw;
            if (rb->vx < 0.0f) rb->vx = -rb->vx * rb->restitution;
            rb->wake_up();
        }
        if (pos->x + box->hw > 1000.0f) {
            pos->x = 1000.0f - box->hw;
            if (rb->vx > 0.0f) rb->vx = -rb->vx * rb->restitution;
            rb->wake_up();
        }
    }

    // --- Sleep update ---
    for (u32 i = 0; i < count; ++i) {
        auto* rb = ecs.get_component<RigidBody>(s_bodies[i]);
        if (rb->inv_mass == 0.0f || rb->is_sleeping) continue;

        f32 speed = (std::sqrt)(rb->vx * rb->vx + rb->vy * rb->vy);
        if (speed < sleep_linear_threshold) {
            rb->sleep_timer += dt;
            if (rb->sleep_timer >= sleep_time_threshold) {
                rb->is_sleeping = true;
                rb->vx = 0.0f;
                rb->vy = 0.0f;
                rb->sleep_timer = 0.0f;
            }
        } else {
            rb->sleep_timer = 0.0f;
        }
    }
}

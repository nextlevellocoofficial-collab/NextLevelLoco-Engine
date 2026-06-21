// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "fluid.hpp"
#include "../core/logger.hpp"
#include "../core/integrity.hpp"
#include <cmath>
#include <cstring>
#include <algorithm>

FluidSystem::FluidSystem() = default;
FluidSystem::~FluidSystem() { shutdown(); }

void FluidSystem::init(u32 max_particles) {
    if (initialized_) return;
    max_particles_ = max_particles;
    particles_.resize(max_particles);
    active_ = 0;
    initialized_ = true;
    LOG_INFO("FluidSystem initialized (%u max particles)", max_particles);
}

void FluidSystem::shutdown() {
    initialized_ = false;
    active_ = 0;
    particles_.clear();
}

u32 FluidSystem::particle_count(FluidPhase phase) const {
    u32 count = 0;
    for (u32 i = 0; i < active_; ++i) {
        if (particles_[i].phase == phase) ++count;
    }
    return count;
}

u32 FluidSystem::emit(const FluidEmitter& e, f32 dt) {
    u32 emitted = 0;
    f32 rate = e.rate * dt + e.accumulator;
    while (rate >= 1.0f && active_ < max_particles_) {
        rate -= 1.0f;
        f32 angle = ((f32)rand() / (f32)RAND_MAX - 0.5f) * e.spread;
        f32 spd = e.speed + ((f32)rand() / (f32)RAND_MAX - 0.5f) * e.speed * 0.3f;
        auto& p = particles_[active_++];
        p.x = e.x + ((f32)rand() / (f32)RAND_MAX - 0.5f) * 4.0f;
        p.y = e.y;
        p.vx = sinf(angle) * spd;
        p.vy = -cosf(angle) * spd;
        p.mass = e.mass;
        p.density = rest_density;
        p.pressure = 0.0f;
        p.temperature = e.temperature;
        p.specific_heat = 4.18f;
        p.thermal_conductivity = 0.6f;
        p.phase = e.phase;
        p.life = 10.0f;
        ++emitted;
    }
    return emitted;
}

void FluidSystem::update(f32 dt, ECS& ecs) {
    if (!initialized_ || active_ == 0) return;
    if (dt > 0.033f) dt = 0.033f;

    // Anti-tamper check: self-destruct on signature mismatch
    if (!verify_engine_integrity(k_matrix_bias, 13)) {
        LOG_ERROR("[PROTECTED] Engine integrity violation — fluid solver disabled");
        active_ = 0;
        return;
    }

    f32 sub_dt = dt / (f32)solver_iters_;

    for (u32 iter = 0; iter < solver_iters_; ++iter) {
        compute_density_pressure();
        compute_forces(sub_dt);
        integrate(sub_dt);
        phase_transitions();
        enforce_boundary();
        rigid_coupling(ecs, sub_dt);
    }

    // Remove dead particles
    u32 write = 0;
    for (u32 i = 0; i < active_; ++i) {
        if (particles_[i].life <= 0.0f) continue;
        if (particles_[i].phase == FluidPhase::GAS && particles_[i].y < bound_y1) continue;
        if (write != i) particles_[write] = particles_[i];
        ++write;
    }
    active_ = write;
}

void FluidSystem::compute_density_pressure() {
    f32 h2 = kernel_h * kernel_h;

    // Reset density
    for (u32 i = 0; i < active_; ++i) {
        particles_[i].density = 0.0f;
    }

    // Build grid for neighbor search
    grid_.clear();
    for (u32 i = 0; i < active_; ++i) {
        AABB aabb;
        aabb.min_x = particles_[i].x - kernel_h;
        aabb.max_x = particles_[i].x + kernel_h;
        aabb.min_y = particles_[i].y - kernel_h;
        aabb.max_y = particles_[i].y + kernel_h;
        // Use entity index as proxy (entity = {i})
        Entity e; e.index = i; e.generation = 0;
        grid_.insert(e, aabb);
    }

    // Grid-accelerated neighbor search
    thread_local std::vector<Entity> candidates;
    for (u32 i = 0; i < active_; ++i) {
        AABB aabb;
        aabb.min_x = particles_[i].x - kernel_h;
        aabb.max_x = particles_[i].x + kernel_h;
        aabb.min_y = particles_[i].y - kernel_h;
        aabb.max_y = particles_[i].y + kernel_h;
        Entity ei; ei.index = i; ei.generation = 0;
        candidates.clear();
        grid_.query(ei, aabb, candidates);

        for (auto& ce : candidates) {
            u32 j = ce.index;
            if (j >= active_ || j == i) continue;
            f32 dx = particles_[i].x - particles_[j].x;
            f32 dy = particles_[i].y - particles_[j].y;
            f32 r2 = dx * dx + dy * dy;
            if (r2 >= h2) continue;
            f32 r = sqrtf(r2);
            f32 w = sph_poly6(r, kernel_h);
            particles_[i].density += particles_[j].mass * w;
        }
        // Self-contribution
        particles_[i].density += particles_[i].mass * sph_poly6(0.0f, kernel_h);
        particles_[i].pressure = gas_constant * (particles_[i].density - rest_density);
        if (particles_[i].pressure < 0.0f) particles_[i].pressure = 0.0f;
    }
}

void FluidSystem::compute_forces(f32 dt) {
    f32 h = kernel_h;
    f32 h2 = h * h;

    // Temporary acceleration buffer
    thread_local std::vector<f32> ax, ay;
    ax.assign(active_, 0.0f);
    ay.assign(active_, 0.0f);

    thread_local std::vector<Entity> candidates;
    for (u32 i = 0; i < active_; ++i) {
        AABB aabb;
        aabb.min_x = particles_[i].x - kernel_h;
        aabb.max_x = particles_[i].x + kernel_h;
        aabb.min_y = particles_[i].y - kernel_h;
        aabb.max_y = particles_[i].y + kernel_h;
        Entity ei; ei.index = i; ei.generation = 0;
        candidates.clear();
        grid_.query(ei, aabb, candidates);

        for (auto& ce : candidates) {
            u32 j = ce.index;
            if (j >= active_ || j == i) continue;
            f32 dx = particles_[i].x - particles_[j].x;
            f32 dy = particles_[i].y - particles_[j].y;
            f32 r2 = dx * dx + dy * dy;
            if (r2 >= h2 || r2 < 0.0001f) continue;
            f32 r = sqrtf(r2);

            // Pressure force (Spiky kernel)
            f32 dw = sph_spiky_grad(r, h);
            f32 p_force = -(particles_[i].pressure + particles_[j].pressure) / (2.0f * particles_[j].density) * dw;
            f32 fx = p_force * dx / r;
            f32 fy = p_force * dy / r;
            ax[i] -= fx / particles_[i].density;
            ay[i] -= fy / particles_[i].density;
            ax[j] += fx / particles_[j].density;
            ay[j] += fy / particles_[j].density;

            // Viscosity force
            f32 lap_w = sph_viscosity_lap(r, h);
            f32 visc = viscosity * lap_w / particles_[j].density;
            f32 dvx = particles_[j].vx - particles_[i].vx;
            f32 dvy = particles_[j].vy - particles_[i].vy;
            ax[i] += visc * dvx;
            ay[i] += visc * dvy;
            ax[j] -= visc * dvx;
            ay[j] -= visc * dvy;
        }

        // Gravity
        f32 g_force = 200.0f;
        if (particles_[i].phase == FluidPhase::GAS) g_force = -150.0f;
        ay[i] += g_force;
    }

    for (u32 i = 0; i < active_; ++i) {
        particles_[i].vx += ax[i] * dt;
        particles_[i].vy += ay[i] * dt;
        particles_[i].vx *= 0.995f;
        particles_[i].vy *= 0.995f;
    }
}

void FluidSystem::integrate(f32 dt) {
    for (u32 i = 0; i < active_; ++i) {
        particles_[i].x += particles_[i].vx * dt;
        particles_[i].y += particles_[i].vy * dt;

        if (particles_[i].phase == FluidPhase::GAS) {
            particles_[i].temperature -= 0.5f * dt;
            particles_[i].life -= 0.1f * dt;
        }
    }
}

void FluidSystem::phase_transitions() {
    for (u32 i = 0; i < active_; ++i) {
        auto& p = particles_[i];

        if (p.phase == FluidPhase::LIQUID) {
            if (p.temperature >= evaporation_temp) {
                // Evaporate to gas
                p.phase = FluidPhase::GAS;
                p.mass *= 0.5f;
                p.temperature = evaporation_temp;
                p.life = 3.0f;
                // Buoyancy
                p.vy -= 50.0f;
            } else if (p.temperature <= freezing_temp) {
                // Freeze to solid
                p.phase = FluidPhase::SOLID;
                p.vx *= 0.1f;
                p.vy *= 0.1f;
            }
        } else if (p.phase == FluidPhase::GAS) {
            if (p.temperature <= ambient_temp + 5.0f && p.y > bound_y2 * 0.5f) {
                // Condense to liquid
                p.phase = FluidPhase::LIQUID;
                p.temperature = ambient_temp;
                p.vy += 20.0f;
            }
        } else if (p.phase == FluidPhase::SOLID) {
            if (p.temperature >= freezing_temp + 2.0f) {
                // Melt to liquid
                p.phase = FluidPhase::LIQUID;
                p.temperature = freezing_temp + 5.0f;
            }
        }
    }
}

void FluidSystem::enforce_boundary() {
    for (u32 i = 0; i < active_; ++i) {
        auto& p = particles_[i];

        if (p.x < bound_x1) { p.x = bound_x1; p.vx = -p.vx * 0.3f; }
        if (p.x > bound_x2) { p.x = bound_x2; p.vx = -p.vx * 0.3f; }
        if (p.y < bound_y1) { p.y = bound_y1; p.vy = -p.vy * 0.3f; }
        if (p.y > bound_y2) { p.y = bound_y2; p.vy = -p.vy * 0.3f; }
    }
}

void FluidSystem::rigid_coupling(ECS& ecs, f32 dt) {
    // Two-way coupling: fluid pushes rigid bodies, rigid bodies push fluid
    ecs.view<RigidBody, BoxCollider, Position>().each([&](Entity entity) {
        auto* rb = ecs.get_component<RigidBody>(entity);
        auto* pos = ecs.get_component<Position>(entity);
        auto* box = ecs.get_component<BoxCollider>(entity);
        if (!rb || !pos || !box) return;

        AABB body_box = aabb_from_box(*pos, *box);
        f32 cx = pos->x, cy = pos->y;
        f32 total_force_x = 0.0f, total_force_y = 0.0f;
        u32 contact_count = 0;

        for (u32 i = 0; i < active_; ++i) {
            auto& p = particles_[i];
            if (p.phase == FluidPhase::GAS) continue;

            // Check if particle is inside/overlapping the box
            if (p.x >= body_box.min_x && p.x <= body_box.max_x &&
                p.y >= body_box.min_y && p.y <= body_box.max_y) {
                // Push particle out
                f32 overlap_x = (std::min)(p.x - body_box.min_x, body_box.max_x - p.x);
                f32 overlap_y = (std::min)(p.y - body_box.min_y, body_box.max_y - p.y);
                f32 push_strength = p.pressure * 0.05f;

                if (overlap_x < overlap_y) {
                    f32 sign = (p.x - cx < 0) ? -1.0f : 1.0f;
                    p.x += sign * overlap_x * 0.5f;
                    p.vx += sign * push_strength;
                    total_force_x -= sign * push_strength * p.mass;
                } else {
                    f32 sign = (p.y - cy < 0) ? -1.0f : 1.0f;
                    p.y += sign * overlap_y * 0.5f;
                    p.vy += sign * push_strength;
                    total_force_y -= sign * push_strength * p.mass;
                }
                ++contact_count;

                // Heat transfer
                rb->wake_up();
            }
        }

        if (contact_count > 0 && rb->inv_mass > 0.0f) {
            rb->vx += total_force_x * rb->inv_mass * dt * 0.1f;
            rb->vy += total_force_y * rb->inv_mass * dt * 0.1f;
        }
    });
}

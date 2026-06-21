// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../core/math.hpp"
#include "../ecs/ecs.hpp"
#include "physics.hpp"
#include "grid.hpp"
#include <vector>

// ---------------------------------------------------------------------------
// SPH Fluid System with Thermodynamics & Phase Transitions
// ---------------------------------------------------------------------------

enum class FluidPhase : u8 {
    LIQUID,
    GAS,
    SOLID
};

struct FluidParticle {
    f32 x, y;
    f32 vx, vy;
    f32 mass;
    f32 density;
    f32 pressure;
    f32 temperature;
    f32 specific_heat;
    f32 thermal_conductivity;
    FluidPhase phase;
    f32 life;
};

struct FluidEmitter {
    f32 x, y;
    f32 rate;
    f32 speed;
    f32 spread;
    f32 temperature;
    f32 mass;
    FluidPhase phase;
    f32 accumulator;
};

class FluidSystem {
public:
    FluidSystem();
    ~FluidSystem();

    void init(u32 max_particles = 65536);
    void shutdown();

    void set_solver_iterations(u32 iters) { solver_iters_ = iters; }

    u32 emit(const FluidEmitter& e, f32 dt);
    void update(f32 dt, ECS& ecs);

    u32 active_count() const { return active_; }
    u32 particle_count(FluidPhase phase) const;

    FluidParticle* particles() { return particles_.data(); }
    u32 max_particles() const { return max_particles_; }

    // SPH parameters
    f32 kernel_h{16.0f};
    f32 rest_density{1.0f};
    f32 gas_constant{3.0f};
    f32 viscosity{0.2f};
    f32 surface_tension{0.1f};

    // Thermodynamics
    f32 evaporation_temp{100.0f};
    f32 freezing_temp{0.0f};
    f32 ambient_temp{20.0f};
    f32 boiling_energy{2260.0f};
    f32 fusion_energy{334.0f};

    // Boundary
    f32 bound_x1{-1000.0f}, bound_x2{1000.0f};
    f32 bound_y1{-900.0f}, bound_y2{900.0f};

private:
    void compute_density_pressure();
    void compute_forces(f32 dt);
    void integrate(f32 dt);
    void phase_transitions();
    void enforce_boundary();
    void rigid_coupling(ECS& ecs, f32 dt);

    std::vector<FluidParticle> particles_;
    u32 max_particles_;
    u32 active_{0};
    UniformGrid grid_{kernel_h * 2.0f, 128, 128};
    u32 solver_iters_{3};

    bool initialized_{false};
};

// ---------------------------------------------------------------------------
// SPH Kernels (inline for performance)
// ---------------------------------------------------------------------------
inline f32 sph_poly6(f32 r, f32 h) {
    if (r >= h) return 0.0f;
    f32 h2 = h * h, h9 = h2 * h2 * h2 * h2 * h;
    f32 q = (h2 - r * r);
    return (315.0f / (64.0f * 3.14159f * h9)) * q * q * q;
}

inline f32 sph_spiky_grad(f32 r, f32 h) {
    if (r >= h || r < 0.001f) return 0.0f;
    f32 h6 = h * h * h * h * h * h;
    f32 q = (h - r);
    return (-45.0f / (3.14159f * h6)) * q * q / r;
}

inline f32 sph_viscosity_lap(f32 r, f32 h) {
    if (r >= h) return 0.0f;
    f32 h6 = h * h * h * h * h * h;
    return (45.0f / (3.14159f * h6)) * (h - r);
}

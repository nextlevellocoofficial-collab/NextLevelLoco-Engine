// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include "hash.hpp"
#include "logger.hpp"
#include "memory.hpp"
#include "config.hpp"
#include "math.hpp"
#include "integrity.hpp"
#include "task_system.hpp"

#include "../ecs/ecs.hpp"
#include "../render/renderer.hpp"
#include "../render/sprite_batch.hpp"
#include "../render/debug_ui.hpp"
#include "../render/particle.hpp"
#include "../physics/physics.hpp"
#include "../physics/grid.hpp"
#include "../physics/fluid.hpp"
#include "../render/fluid_renderer.hpp"
#include "../input/input.hpp"
#include "../audio/audio.hpp"
#include "../resource/resource.hpp"
#include "../resource/serializer.hpp"
#include "../net/network.hpp"

#include <memory>
#include <functional>

using FrameCallback = std::function<void(Renderer&, ECS&, Input&, f32)>;

enum class EngineState : u8 {
    UNINITIALIZED,
    INITIALIZED,
    RUNNING,
    PAUSED,
    SHUTDOWN
};

class Engine {
public:
    Engine();
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool init(u32 width = 1280, u32 height = 720, const char* title = "Engine");
    void run();
    void shutdown();

    void set_frame_callback(FrameCallback cb);

    EngineState state() const { return state_; }
    TaskSystem& task_system() { return *task_system_; }
    ECS& ecs() { return *ecs_; }
    Renderer& renderer() { return *renderer_; }
    Physics& physics() { return *physics_; }
    Input& input() { return *input_; }
    Audio& audio() { return *audio_; }
    ResourceManager& resources() { return *resources_; }
    Config& config() { return *config_; }
    DebugUI& debug_ui() { return *debug_ui_; }
    ParticleSystem& particles() { return *particles_; }
    FluidSystem& fluid() { return *fluid_; }
    FluidRenderer& fluid_renderer() { return *fluid_renderer_; }
    Network& network() { return *network_; }

    f32 delta_time() const { return delta_time_; }
    f32 total_time() const { return total_time_; }

    void time_scale(f32 s) { time_scale_ = s; }
    f32 time_scale() const { return time_scale_; }

private:
    void fixed_update(f32 dt);
    void variable_update(f32 dt);

    EngineState state_{EngineState::UNINITIALIZED};

    std::unique_ptr<TaskSystem> task_system_;
    std::unique_ptr<ECS> ecs_;
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<Physics> physics_;
    std::unique_ptr<Input> input_;
    std::unique_ptr<Audio> audio_;
    std::unique_ptr<ResourceManager> resources_;
    std::unique_ptr<Config> config_;
    std::unique_ptr<DebugUI> debug_ui_;
    std::unique_ptr<ParticleSystem> particles_;
    std::unique_ptr<FluidSystem> fluid_;
    std::unique_ptr<FluidRenderer> fluid_renderer_;
    std::unique_ptr<Network> network_;

    f32 delta_time_{0.0f};
    f32 total_time_{0.0f};
    f32 accumulator_{0.0f};
    f32 time_scale_{1.0f};

    FrameCallback frame_cb_;

    static constexpr f32 FIXED_TIMESTEP = 1.0f / 60.0f;
    static constexpr f32 MAX_FRAME_TIME = 0.25f;
};

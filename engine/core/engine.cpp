// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "engine.hpp"
#include "integrity.hpp"
#include "math.hpp"
#include <chrono>
#include <thread>

Engine::Engine()
    : task_system_(std::make_unique<TaskSystem>())
    , ecs_(std::make_unique<ECS>())
    , renderer_(std::make_unique<Renderer>())
    , physics_(std::make_unique<Physics>())
    , input_(std::make_unique<Input>())
    , audio_(std::make_unique<Audio>())
    , resources_(nullptr)
    , config_(std::make_unique<Config>())
    , debug_ui_(std::make_unique<DebugUI>())
    , particles_(std::make_unique<ParticleSystem>())
    , fluid_(std::make_unique<FluidSystem>())
    , fluid_renderer_(std::make_unique<FluidRenderer>())
    , network_(std::make_unique<Network>()) {
}

Engine::~Engine() {
    shutdown();
}

bool Engine::init(u32 width, u32 height, const char* title) {
    if (state_ != EngineState::UNINITIALIZED) return false;

    // Anti-tamper: verify engine integrity before initialization
    if (!verify_engine_integrity(k_matrix_bias, 13)) {
        LOG_ERROR("[PROTECTED] Engine integrity check FAILED — initialization aborted");
        return false;
    }

    LOG_INFO("Engine initializing (%ux%u)...", width, height);

    if (!renderer_->init(width, height, title)) {
        LOG_ERROR("Renderer init failed");
        return false;
    }
    if (!physics_->init()) {
        LOG_ERROR("Physics init failed");
        return false;
    }
    if (!input_->init()) {
        LOG_ERROR("Input init failed");
        return false;
    }
    if (!audio_->init()) {
        LOG_ERROR("Audio init failed");
        return false;
    }
    if (!network_->init()) {
        LOG_WARN("Network init failed (non-fatal)");
    }

    resources_ = std::make_unique<ResourceManager>(*renderer_, *audio_);
    debug_ui_->init(*renderer_);
    particles_->init(*renderer_, 10000);
    fluid_->init(65536);
    fluid_renderer_->init(*renderer_);

    config_->load("engine.ini");

    // Register engine-level systems
    ecs_->add_system([](ECS& e, f32) {
        e.view<RigidBody, Position>().each([&](Entity entity) {
            (void)entity;
        });
    });

    state_ = EngineState::INITIALIZED;
    LOG_INFO("Engine initialized successfully");
    return true;
}

void Engine::set_frame_callback(FrameCallback cb) {
    frame_cb_ = std::move(cb);
}

void Engine::run() {
    if (state_ != EngineState::INITIALIZED) return;

    // Anti-tamper: verify before entering the main loop
    if (!verify_engine_integrity(k_matrix_bias, 13)) {
        LOG_ERROR("[PROTECTED] Engine integrity check FAILED — refusing to run");
        shutdown();
        return;
    }

    state_ = EngineState::RUNNING;

    using Clock = std::chrono::high_resolution_clock;
    auto previous_time = Clock::now();

    LOG_INFO("Engine entering main loop");

    u32 integrity_check_counter = 0;

    while (state_ == EngineState::RUNNING) {
        renderer_->pump_events();
        if (renderer_->should_close()) {
            break;
        }

        auto current_time = Clock::now();
        f32 frame_time = std::chrono::duration<f32>(current_time - previous_time).count();
        previous_time = current_time;

        if (frame_time > MAX_FRAME_TIME) frame_time = MAX_FRAME_TIME;

        accumulator_ += frame_time * time_scale_;

        // Periodic anti-tamper check (every 60 frames)
        if (++integrity_check_counter >= 60) {
            integrity_check_counter = 0;
            if (!verify_engine_integrity(k_matrix_bias, 13)) {
                LOG_FATAL("[PROTECTED] Engine integrity violation — shutting down");
                break;
            }
        }

        input_->poll();
        resources_->pump_async();
        network_->update();

        debug_ui_->begin_frame();

        while (accumulator_ >= FIXED_TIMESTEP) {
            fixed_update(FIXED_TIMESTEP);
            accumulator_ -= FIXED_TIMESTEP;
            total_time_ += FIXED_TIMESTEP;
        }

        delta_time_ = frame_time;
        variable_update(delta_time_);

        renderer_->begin_frame(0.05f, 0.05f, 0.10f, 1.0f);
        if (frame_cb_) {
            frame_cb_(*renderer_, *ecs_, *input_, delta_time_);
        }
        // Particles overlay
        particles_->render(*renderer_);
        // Fluid overlay (world-space soft quads)
        fluid_renderer_->render(*renderer_, *fluid_, 0.0f, 0.0f,
                                 (f32)renderer_->width() * 0.5f,
                                 (f32)renderer_->height() * 0.5f);
        debug_ui_->end_frame(*renderer_);
        renderer_->end_frame();

        if (renderer_->should_close()) {
            break;
        }
    }

    shutdown();
}

void Engine::shutdown() {
    if (state_ == EngineState::SHUTDOWN) return;
    state_ = EngineState::SHUTDOWN;

    LOG_INFO("Engine shutting down...");

    audio_->shutdown();
    input_->shutdown();
    physics_->shutdown();
    network_->shutdown();
    debug_ui_->shutdown();
    renderer_->shutdown();
    config_->save("engine.ini");

    LOG_INFO("Engine shut down complete");
}

void Engine::fixed_update(f32 dt) {
    audio_->update();
    physics_->update(dt, *ecs_);
    fluid_->update(dt, *ecs_);
    ecs_->update_systems(dt);
}

void Engine::variable_update(f32 dt) {
    particles_->update(dt);
}

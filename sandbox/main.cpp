// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
// Sandbox — standalone project consuming the Engine SDK
// Build: cmake -S sandbox -B sandbox/build && cmake --build sandbox/build

#include "engine/engine.hpp"

int main() {
    Engine engine;
    if (!engine.init(1280, 720, "Sandbox — Engine SDK")) {
        return 1;
    }

    engine.set_frame_callback([](Renderer& r, ECS& ecs, Input& input, f32 dt) {
        (void)r; (void)dt;

        // Player entity
        static Entity player = Entity::invalid();
        if (!player.valid()) {
            player = ecs.create();
            ecs.add_component<Position>(player, 0.0f, 0.0f);
            ecs.add_component<RigidBody>(player, 1.0f, 0.5f);
            ecs.add_component<BoxCollider>(player, 14.0f, 14.0f);
        }

        // WASD movement
        auto* rb = ecs.get_component<RigidBody>(player);
        if (rb) {
            f32 speed = 400.0f;
            if (input.is_key_down(Key::LEFT) || input.is_key_down(Key::A)) rb->vx -= speed * 0.016f;
            if (input.is_key_down(Key::RIGHT) || input.is_key_down(Key::D)) rb->vx += speed * 0.016f;
            if (input.is_key_down(Key::UP) || input.is_key_down(Key::W)) rb->vy -= speed * 0.016f;
            if (input.is_key_down(Key::DOWN) || input.is_key_down(Key::S)) rb->vy += speed * 0.016f;
        }
    });

    engine.run();
    return 0;
}

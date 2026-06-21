// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#define _CRT_SECURE_NO_WARNINGS

#include "serializer.hpp"
#include "../core/logger.hpp"
#include "../physics/physics.hpp"
#include "../render/renderer.hpp"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>

// ---------------------------------------------------------------------------
// Save entire ECS world to .scene
// ---------------------------------------------------------------------------
bool save_scene(const char* path, ECS& ecs) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "w") != 0 || !f) {
        LOG_ERROR("save_scene: cannot open %s", path);
        return false;
    }

    fprintf(f, "scene 1.0\n");
    fprintf(f, "entities {\n");

    ecs.view<Position>().each([&](Entity entity) {
        auto* pos = ecs.get_component<Position>(entity);
        if (!pos) return;
        fprintf(f, "  entity %u {\n", entity.index);
        fprintf(f, "    position = %g %g\n", pos->x, pos->y);

        auto* rb = ecs.get_component<RigidBody>(entity);
        if (rb) {
            fprintf(f, "    rigidbody = %g %g %g %g %g %g\n",
                    rb->mass, rb->inv_mass, rb->vx, rb->vy,
                    rb->gravity_scale, rb->friction);
        }

        auto* box = ecs.get_component<BoxCollider>(entity);
        if (box) {
            fprintf(f, "    boxcollider = %g %g\n", box->hw, box->hh);
        }

        fprintf(f, "  }\n");
    });

    fprintf(f, "}\n");
    fclose(f);
    LOG_INFO("Scene saved: %s", path);
    return true;
}

// ---------------------------------------------------------------------------
// Load entire ECS world from .scene
// ---------------------------------------------------------------------------
bool load_scene(const char* path, ECS& ecs) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") != 0 || !f) {
        LOG_ERROR("load_scene: cannot open %s", path);
        return false;
    }

    char line[512];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return false; }

    Entity current = Entity::invalid();
    while (fgets(line, sizeof(line), f)) {
        // Entity opening
        if (strstr(line, "entity")) {
            u32 idx = 0;
            sscanf(line, "  entity %u {", &idx);
            current = ecs.create();
            continue;
        }
        if (strstr(line, "  }") || strstr(line, "entities}")) {
            current = Entity::invalid();
            continue;
        }

        if (!current.valid()) continue;

        f32 v1 = 0, v2 = 0, v3 = 0, v4 = 0, v5 = 0, v6 = 0;
        if (strstr(line, "position")) {
            if (sscanf(line, " position = %f %f", &v1, &v2) >= 2) {
                ecs.add_component<Position>(current, v1, v2);
            }
        } else if (strstr(line, "rigidbody")) {
            if (sscanf(line, " rigidbody = %f %f %f %f %f %f",
                       &v1, &v2, &v3, &v4, &v5, &v6) >= 6) {
                ecs.add_component<RigidBody>(current, v1, v6);
                auto* rb = ecs.get_component<RigidBody>(current);
                if (rb) { rb->vx = v3; rb->vy = v4; rb->inv_mass = v2; }
            }
        } else if (strstr(line, "boxcollider")) {
            if (sscanf(line, " boxcollider = %f %f", &v1, &v2) == 2) {
                ecs.add_component<BoxCollider>(current, v1, v2);
            }
        }
    }

    fclose(f);
    LOG_INFO("Scene loaded: %s", path);
    return true;
}

// ---------------------------------------------------------------------------
// Save/load single entity prefab
// ---------------------------------------------------------------------------
bool save_prefab(const char* path, ECS& ecs, Entity entity) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "w") != 0 || !f) {
        LOG_ERROR("save_prefab: cannot open %s", path);
        return false;
    }

    fprintf(f, "prefab 1.0\n");
    auto* pos = ecs.get_component<Position>(entity);
    if (pos) fprintf(f, "position = %g %g\n", pos->x, pos->y);

    auto* rb = ecs.get_component<RigidBody>(entity);
    if (rb) fprintf(f, "rigidbody = %g %g %g %g %g %g\n",
                    rb->mass, rb->inv_mass, rb->vx, rb->vy,
                    rb->gravity_scale, rb->friction);

    auto* box = ecs.get_component<BoxCollider>(entity);
    if (box) fprintf(f, "boxcollider = %g %g\n", box->hw, box->hh);

    fclose(f);
    return true;
}

Entity load_prefab(const char* path, ECS& ecs) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") != 0 || !f) return Entity::invalid();

    Entity entity = ecs.create();
    char line[256];
    f32 v1 = 0, v2 = 0, v3 = 0, v4 = 0, v5 = 0, v6 = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "position") &&
            sscanf(line, " position = %f %f", &v1, &v2) == 2) {
            ecs.add_component<Position>(entity, v1, v2);
        } else if (strstr(line, "rigidbody") &&
                   sscanf(line, " rigidbody = %f %f %f %f %f %f",
                          &v1, &v2, &v3, &v4, &v5, &v6) >= 6) {
            ecs.add_component<RigidBody>(entity, v1, v6);
            auto* rb = ecs.get_component<RigidBody>(entity);
            if (rb) { rb->vx = v3; rb->vy = v4; rb->inv_mass = v2; }
        } else if (strstr(line, "boxcollider") &&
                   sscanf(line, " boxcollider = %f %f", &v1, &v2) == 2) {
            ecs.add_component<BoxCollider>(entity, v1, v2);
        }
    }
    fclose(f);
    return entity;
}

// ---------------------------------------------------------------------------
// Asset manifest loader
// ---------------------------------------------------------------------------
bool load_manifest(const char* path, std::vector<AssetEntry>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") != 0 || !f) {
        LOG_ERROR("load_manifest: cannot open %s", path);
        return false;
    }

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        // Skip comments and empty lines
        char* s = line;
        while (*s == ' ' || *s == '\t') ++s;
        if (*s == '#' || *s == '\n' || *s == '\r' || *s == '\0') continue;

        char type[64] = {0}, asset_path[256] = {0};
        if (sscanf(s, "%63s %255s", type, asset_path) >= 1) {
            AssetEntry e;
            e.type = type;
            e.path = asset_path;
            out.push_back(e);
        }
    }

    fclose(f);
    LOG_INFO("Manifest loaded: %s (%zu entries)", path, out.size());
    return true;
}

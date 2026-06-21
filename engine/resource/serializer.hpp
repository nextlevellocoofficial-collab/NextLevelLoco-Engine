// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../ecs/ecs.hpp"
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Scene & Prefab serialization — lightweight text format
// ---------------------------------------------------------------------------

struct SerializerContext {
    ECS* ecs{nullptr};
    std::string out_dir;
};

// Save/load entire ECS world to a .scene file
bool save_scene(const char* path, ECS& ecs);
bool load_scene(const char* path, ECS& ecs);

// Save/load a single entity as a .prefab template
bool save_prefab(const char* path, ECS& ecs, Entity entity);
Entity load_prefab(const char* path, ECS& ecs);

// Asset manifest: list of resources to pre-load
struct AssetEntry {
    std::string type; // "texture", "mesh", "sound"
    std::string path;
};
bool load_manifest(const char* path, std::vector<AssetEntry>& out);

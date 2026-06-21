// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "resource.hpp"
#include "../core/logger.hpp"
#include "../core/task_system.hpp"

#include <cstdio>
#include <cstring>
#include <sstream>
#include <fstream>

ResourceManager::ResourceManager(Renderer& renderer, Audio& audio)
    : renderer_(renderer), audio_(audio) {
}

ResourceManager::~ResourceManager() {
    for (auto& entry : entries_) {
        if (entry.loaded && entry.ref_count.load() > 0) {
            LOG_WARN("Resource %u '%s' still has %u references on shutdown",
                     entry.id, entry.path.c_str(), entry.ref_count.load());
        }
    }
}

ResourceId ResourceManager::allocate_id() {
    return next_id_++;
}

ResourceId ResourceManager::store_entry(ResourceEntry entry) {
    entry.id = allocate_id();
    path_map_[entry.path] = entry.id;
    entries_.push_back(entry);
    return entry.id;
}

ResourceEntry* ResourceManager::get(ResourceId id) {
    for (auto& e : entries_) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

ResourceEntry* ResourceManager::find(const char* filepath) {
    auto it = path_map_.find(filepath);
    if (it != path_map_.end()) {
        return &entries_[it->second - 1];
    }
    return nullptr;
}

void ResourceManager::add_ref(ResourceId id) {
    auto* entry = get(id);
    if (entry) entry->ref_count.fetch_add(1, std::memory_order_relaxed);
}

void ResourceManager::release(ResourceId id) {
    auto* entry = get(id);
    if (!entry) return;
    u32 prev = entry->ref_count.fetch_sub(1, std::memory_order_acq_rel);
    if (prev == 1) {
        // Last reference — destroy
        switch (entry->type) {
        case ResourceType::TEXTURE:
            renderer_.destroy_texture(entry->texture);
            break;
        case ResourceType::MESH:
            renderer_.destroy_buffer(entry->mesh.vertex_buffer);
            renderer_.destroy_buffer(entry->mesh.index_buffer);
            break;
        case ResourceType::SOUND:
            audio_.stop_sound(entry->sound);
            audio_.destroy_sound(entry->sound);
            entry->sound = INVALID_AUDIO;
            break;
        default: break;
        }
        entry->loaded = false;
        entry->loading = false;
        LOG_INFO("Resource %u '%s' destroyed", entry->id, entry->path.c_str());
    }
}

// Synchronous loads
ResourceId ResourceManager::load_texture(const char* filepath) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); return existing->id; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::TEXTURE;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.texture = renderer_.create_texture_from_dds(filepath);
    entry.loaded = entry.texture != INVALID_TEXTURE;
    if (entry.loaded) {
        LOG_INFO("Loaded texture '%s' (id=%u)", filepath, next_id_);
    } else {
        LOG_ERROR("Failed to load texture '%s'", filepath);
    }
    return store_entry(entry);
}

ResourceId ResourceManager::load_mesh(const char* filepath) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); return existing->id; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::MESH;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.mesh = renderer_.load_obj_mesh(filepath);
    entry.loaded = entry.mesh.vertex_buffer != INVALID_BUFFER;
    if (entry.loaded) {
        LOG_INFO("Loaded mesh '%s' (id=%u, %u verts)", filepath, next_id_, entry.mesh.vertex_count);
    } else {
        LOG_ERROR("Failed to load mesh '%s'", filepath);
    }
    return store_entry(entry);
}

ResourceId ResourceManager::load_sound(const char* filepath) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); return existing->id; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::SOUND;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.sound = audio_.load_wav(filepath);
    entry.loaded = entry.sound != INVALID_AUDIO;
    if (entry.loaded) {
        LOG_INFO("Loaded sound '%s' (id=%u)", filepath, next_id_);
    } else {
        LOG_ERROR("Failed to load sound '%s'", filepath);
    }
    return store_entry(entry);
}

// Async loads
void ResourceManager::load_texture_async(const char* filepath, std::function<void(ResourceId)> callback) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); if (callback) callback(existing->id); return; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::TEXTURE;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.loading = true;
    ResourceId id = store_entry(entry);

    std::string path_copy = filepath;
    enqueue_async_load([this, id, path_copy, callback]() {
        auto* e = get(id);
        if (!e) return;
        e->texture = renderer_.create_texture_from_dds(path_copy.c_str());
        e->loaded = e->texture != INVALID_TEXTURE;
        e->loading = false;
        if (callback) callback(id);
    });
}

void ResourceManager::load_mesh_async(const char* filepath, std::function<void(ResourceId)> callback) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); if (callback) callback(existing->id); return; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::MESH;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.loading = true;
    ResourceId id = store_entry(entry);

    std::string path_copy = filepath;
    enqueue_async_load([this, id, path_copy, callback]() {
        auto* e = get(id);
        if (!e) return;
        e->mesh = renderer_.load_obj_mesh(path_copy.c_str());
        e->loaded = e->mesh.vertex_buffer != INVALID_BUFFER;
        e->loading = false;
        if (callback) callback(id);
    });
}

void ResourceManager::load_sound_async(const char* filepath, std::function<void(ResourceId)> callback) {
    auto* existing = find(filepath);
    if (existing) { add_ref(existing->id); if (callback) callback(existing->id); return; }

    ResourceEntry entry;
    entry.path = filepath;
    entry.type = ResourceType::SOUND;
    entry.ref_count.store(1, std::memory_order_relaxed);
    entry.loading = true;
    ResourceId id = store_entry(entry);

    std::string path_copy = filepath;
    enqueue_async_load([this, id, path_copy, callback]() {
        auto* e = get(id);
        if (!e) return;
        e->sound = audio_.load_wav(path_copy.c_str());
        e->loaded = e->sound != INVALID_AUDIO;
        e->loading = false;
        if (callback) callback(id);
    });
}

void ResourceManager::pump_async() {
    std::vector<std::function<void()>> pending;
    {
        std::lock_guard lock(async_mutex_);
        pending.swap(async_queue_);
    }
    for (auto& task : pending) {
        task();
    }
}

// ---------------------------------------------------------------------------
// Serialization (simple text-based .scene/.prefab)
// ---------------------------------------------------------------------------
bool ResourceManager::save_scene(const char* filepath, const SceneData& scene) {
    FILE* f = nullptr;
    fopen_s(&f, filepath, "w");
    if (!f) { LOG_ERROR("save_scene: cannot write '%s'", filepath); return false; }

    fprintf(f, "scene \"%s\"\n", scene.name.c_str());
    fprintf(f, "entities %zu\n", scene.entities.size());
    for (auto& e : scene.entities) {
        fprintf(f, "  entity %u\n", e.id);
        fprintf(f, "    pos %f %f %f\n", e.pos_x, e.pos_y, e.pos_z);
        fprintf(f, "    rot %f %f %f %f\n", e.rot_x, e.rot_y, e.rot_z, e.rot_w);
        fprintf(f, "    scl %f %f %f\n", e.scale_x, e.scale_y, e.scale_z);
        if (e.mesh_id != INVALID_RESOURCE) fprintf(f, "    mesh %u\n", e.mesh_id);
        if (e.texture_id != INVALID_RESOURCE) fprintf(f, "    tex %u\n", e.texture_id);
    }
    fclose(f);
    LOG_INFO("Scene saved to '%s'", filepath);
    return true;
}

SceneData ResourceManager::load_scene(const char* filepath) {
    SceneData scene;
    FILE* f = nullptr;
    fopen_s(&f, filepath, "r");
    if (!f) { LOG_ERROR("load_scene: cannot open '%s'", filepath); return scene; }

    char line[512];
    SceneEntity current{};
    bool in_entity = false;

    while (fgets(line, sizeof(line), f)) {
        char name[256]; u32 id; f32 a, b, c, d;
        if (sscanf_s(line, "scene \"%255[^\"]\"", name, (u32)sizeof(name)) == 1) {
            scene.name = name;
        } else if (sscanf_s(line, " entity %u", &id) == 1) {
            if (in_entity) scene.entities.push_back(current);
            current = SceneEntity{};
            current.id = id;
            in_entity = true;
        } else if (sscanf_s(line, " pos %f %f %f", &a, &b, &c) == 3) {
            current.pos_x = a; current.pos_y = b; current.pos_z = c;
        } else if (sscanf_s(line, " rot %f %f %f %f", &a, &b, &c, &d) == 4) {
            current.rot_x = a; current.rot_y = b; current.rot_z = c; current.rot_w = d;
        } else if (sscanf_s(line, " scl %f %f %f", &a, &b, &c) == 3) {
            current.scale_x = a; current.scale_y = b; current.scale_z = c;
        } else if (sscanf_s(line, " mesh %u", &id) == 1) {
            current.mesh_id = id;
        } else if (sscanf_s(line, " tex %u", &id) == 1) {
            current.texture_id = id;
        }
    }
    if (in_entity) scene.entities.push_back(current);
    fclose(f);
    LOG_INFO("Scene loaded from '%s' (%zu entities)", filepath, scene.entities.size());
    return scene;
}

bool ResourceManager::save_prefab(const char* filepath, const SceneEntity& entity) {
    SceneData scene;
    scene.name = "prefab";
    scene.entities.push_back(entity);
    return save_scene(filepath, scene);
}

SceneEntity ResourceManager::load_prefab(const char* filepath) {
    SceneData scene = load_scene(filepath);
    if (!scene.entities.empty()) return scene.entities[0];
    return SceneEntity{};
}

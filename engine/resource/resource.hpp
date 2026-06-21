// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../core/hash.hpp"
#include "../render/renderer.hpp"
#include "../audio/audio.hpp"

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <atomic>
#include <mutex>

// ---------------------------------------------------------------------------
// Resource ID / Handle
// ---------------------------------------------------------------------------
using ResourceId = u32;

static constexpr ResourceId INVALID_RESOURCE = 0xFFFFFFFF;

enum class ResourceType : u8 {
    TEXTURE,
    MESH,
    SOUND,
    SHADER,
    SCENE,
    PREFAB
};

struct ResourceEntry {
    ResourceId id{INVALID_RESOURCE};
    ResourceType type{};
    std::string path;
    std::atomic<u32> ref_count{0};
    bool loaded{false};
    bool loading{false};

    union {
        TextureHandle texture{INVALID_TEXTURE};
        MeshData mesh;
        AudioHandle sound;
    };

    ResourceEntry() = default;
    ResourceEntry(const ResourceEntry& o)
        : id(o.id), type(o.type), path(o.path)
        , loaded(o.loaded), loading(o.loading), texture(o.texture) {
        ref_count.store(o.ref_count.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }
    ResourceEntry& operator=(const ResourceEntry& o) {
        id = o.id; type = o.type; path = o.path;
        loaded = o.loaded; loading = o.loading;
        texture = o.texture;
        ref_count.store(o.ref_count.load(std::memory_order_relaxed), std::memory_order_relaxed);
        return *this;
    }
};

// ---------------------------------------------------------------------------
// Scene / Prefab serialization (flat buffer)
// ---------------------------------------------------------------------------
struct SceneEntity {
    u32 id;
    f32 pos_x, pos_y, pos_z;
    f32 rot_x, rot_y, rot_z, rot_w;
    f32 scale_x, scale_y, scale_z;
    ResourceId mesh_id{INVALID_RESOURCE};
    ResourceId texture_id{INVALID_RESOURCE};
};

struct SceneData {
    std::string name;
    std::vector<SceneEntity> entities;
};

// ---------------------------------------------------------------------------
// Resource Manager
// ---------------------------------------------------------------------------
class ResourceManager {
public:
    ResourceManager(Renderer& renderer, Audio& audio);
    ~ResourceManager();

    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    // Synchronous load
    ResourceId load_texture(const char* filepath);
    ResourceId load_mesh(const char* filepath);
    ResourceId load_sound(const char* filepath);

    // Async load (uses task system — call later with pump_async())
    void load_texture_async(const char* filepath, std::function<void(ResourceId)> callback = nullptr);
    void load_mesh_async(const char* filepath, std::function<void(ResourceId)> callback = nullptr);
    void load_sound_async(const char* filepath, std::function<void(ResourceId)> callback = nullptr);

    void pump_async(); // process completed async loads on main thread (D3D11 requires this)

    // Ref-counting
    void add_ref(ResourceId id);
    void release(ResourceId id);

    // Accessors
    ResourceEntry* get(ResourceId id);
    ResourceEntry* find(const char* filepath);

    template<typename F>
    void enqueue_async_load(F&& loader) {
        {
            std::lock_guard lock(async_mutex_);
            async_queue_.emplace_back(std::forward<F>(loader));
        }
    }

    // Serialization
    bool save_scene(const char* filepath, const SceneData& scene);
    SceneData load_scene(const char* filepath);

    bool save_prefab(const char* filepath, const SceneEntity& entity);
    SceneEntity load_prefab(const char* filepath);

private:
    ResourceId allocate_id();
    ResourceId store_entry(ResourceEntry entry);

    Renderer& renderer_;
    Audio& audio_;
    std::vector<ResourceEntry> entries_;
    std::unordered_map<std::string, ResourceId> path_map_;
    std::mutex async_mutex_;
    std::vector<std::function<void()>> async_queue_;
    u32 next_id_{1};
};

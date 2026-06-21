// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"

#include <vector>
#include <array>
#include <cstring>
#include <cassert>
#include <functional>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <algorithm>
#include <tuple>

struct Entity {
    u32 index;
    u32 generation;

    bool operator==(Entity other) const { return index == other.index && generation == other.generation; }
    bool operator!=(Entity other) const { return !(*this == other); }
    bool valid() const { return index != u32(-1); }

    static constexpr Entity invalid() { return Entity{u32(-1), 0}; }
};

struct EntitySlot {
    u32 generation;
    bool alive;
};

class ComponentPoolBase {
public:
    virtual ~ComponentPoolBase() = default;
    virtual void remove_entity(Entity entity) = 0;
    virtual void destroy() = 0;
    virtual usize size() const = 0;
    virtual Entity entity_at(usize idx) const = 0;
};

template<typename T>
class ComponentPool final : public ComponentPoolBase {
public:
    T* get(Entity entity) {
        auto idx = entity.index;
        if (idx >= sparse_.size()) return nullptr;
        auto dense_idx = sparse_[idx];
        if (dense_idx >= dense_.size()) return nullptr;
        if (entities_[dense_idx] != entity) return nullptr;
        return &dense_[dense_idx];
    }

    T& add(Entity entity) {
        auto idx = entity.index;
        if (idx >= sparse_.size()) {
            sparse_.resize(idx + 1, u32(-1));
        }
        if (sparse_[idx] != u32(-1) && sparse_[idx] < dense_.size() && entities_[sparse_[idx]] == entity) {
            return dense_[sparse_[idx]];
        }
        sparse_[idx] = static_cast<u32>(dense_.size());
        entities_.push_back(entity);
        dense_.emplace_back();
        return dense_.back();
    }

    void remove_entity(Entity entity) override {
        auto idx = entity.index;
        if (idx >= sparse_.size()) return;
        auto dense_idx = sparse_[idx];
        if (dense_idx >= dense_.size()) return;
        if (entities_[dense_idx] != entity) return;

        auto last_idx = dense_.size() - 1;
        if (dense_idx < last_idx) {
            dense_[dense_idx] = std::move(dense_[last_idx]);
            entities_[dense_idx] = entities_[last_idx];
            sparse_[entities_[last_idx].index] = dense_idx;
        }
        dense_.pop_back();
        entities_.pop_back();
        sparse_[idx] = u32(-1);
    }

    void destroy() override {
        dense_.clear();
        dense_.shrink_to_fit();
        entities_.clear();
        entities_.shrink_to_fit();
        sparse_.clear();
        sparse_.shrink_to_fit();
    }

    usize size() const override { return dense_.size(); }
    Entity entity_at(usize idx) const override { return entities_[idx]; }
    bool empty() const { return dense_.empty(); }

    const T* data() const { return dense_.data(); }
    T* data() { return dense_.data(); }
    const Entity* entity_data() const { return entities_.data(); }

    const T& operator[](usize i) const { return dense_[i]; }
    T& operator[](usize i) { return dense_[i]; }

private:
    std::vector<T> dense_;
    std::vector<Entity> entities_;
    std::vector<u32> sparse_;
};

class ECS;

template<typename... Components>
class View;

class ECS {
public:
    ECS() {
        slots_.reserve(MAX_ENTITIES);
        for (u32 i = 0; i < MAX_ENTITIES; ++i) {
            free_list_.push_back(i);
        }
    }

    Entity create() {
        assert(!free_list_.empty() && "Entity limit reached!");
        u32 idx = free_list_.back();
        free_list_.pop_back();
        slots_[idx] = EntitySlot{0, true};
        return Entity{idx, 0};
    }

    void destroy(Entity entity) {
        auto idx = entity.index;
        if (idx >= slots_.size() || !slots_[idx].alive) return;
        if (slots_[idx].generation != entity.generation) return;

        for (auto& [type, pool] : pools_) {
            pool->remove_entity(entity);
        }

        slots_[idx].alive = false;
        slots_[idx].generation++;
        free_list_.push_back(idx);
    }

    bool alive(Entity entity) const {
        if (entity.index >= slots_.size()) return false;
        return slots_[entity.index].alive && slots_[entity.index].generation == entity.generation;
    }

    template<typename T, typename... Args>
    T& add_component(Entity entity, Args&&... args) {
        auto& pool = get_pool<T>();
        auto& comp = pool.add(entity);
        comp = T(std::forward<Args>(args)...);
        return comp;
    }

    template<typename T>
    void remove_component(Entity entity) {
        auto& pool = get_pool<T>();
        pool.remove_entity(entity);
    }

    template<typename T>
    T* get_component(Entity entity) {
        auto& pool = get_pool<T>();
        return pool.get(entity);
    }

    template<typename T>
    const T* get_component(Entity entity) const {
        auto& pool = const_cast<ECS*>(this)->get_pool<T>();
        return pool.get(entity);
    }

    template<typename T>
    ComponentPool<T>& get_pool() {
        auto type_idx = std::type_index(typeid(T));
        auto it = pools_.find(type_idx);
        if (it == pools_.end()) {
            auto pool = new ComponentPool<T>();
            pools_[type_idx] = pool;
            return *pool;
        }
        return *static_cast<ComponentPool<T>*>(it->second);
    }

    template<typename... Components>
    View<Components...> view() {
        return View<Components...>(*this);
    }

    template<typename F>
    void add_system(F&& system) {
        systems_.emplace_back(std::forward<F>(system));
    }

    void update_systems(f32 dt) {
        for (auto& system : systems_) {
            system(*this, dt);
        }
    }

    usize entity_count() const {
        return MAX_ENTITIES - free_list_.size();
    }

    ~ECS() {
        for (auto& [type, pool] : pools_) {
            delete pool;
        }
        pools_.clear();
    }

private:
    std::vector<EntitySlot> slots_;
    std::vector<u32> free_list_;
    std::unordered_map<std::type_index, ComponentPoolBase*> pools_;
    std::vector<std::function<void(ECS&, f32)>> systems_;
};

template<typename... Components>
class View {
public:
    View(ECS& ecs) : ecs_(&ecs) {
        pools_ = {&ecs.template get_pool<Components>()...};
        usize min_size = usize(-1);
        for (usize i = 0; i < sizeof...(Components); ++i) {
            auto sz = pools_[i]->size();
            if (sz < min_size) {
                min_size = sz;
                iteration_pool_idx_ = i;
            }
        }
    }

    usize size() const {
        return pools_.empty() ? 0 : pools_[iteration_pool_idx_]->size();
    }

    template<typename F>
    void each(F&& callback) {
        if (pools_.empty()) return;
        auto primary = pools_[iteration_pool_idx_];
        auto count = primary->size();
        for (usize i = 0; i < count; ++i) {
            callback(primary->entity_at(i));
        }
    }

private:
    ECS* ecs_;
    usize iteration_pool_idx_{0};
    std::array<ComponentPoolBase*, sizeof...(Components)> pools_{};
};



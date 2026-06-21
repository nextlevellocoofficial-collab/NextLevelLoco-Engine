// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "grid.hpp"
#include <cstring>
#include <algorithm>

UniformGrid::UniformGrid(f32 cell_size, u32 width, u32 height)
    : cell_size_(cell_size), width_(width), height_(height) {
    cells_.resize(width * height);
    refs_.resize(4096);
}

void UniformGrid::clear() {
    for (auto& c : cells_) c.head = nullptr;
    ref_count_ = 0;
}

u32 UniformGrid::cell_x(f32 world_x) const {
    i32 cx = (i32)(world_x / cell_size_);
    if (cx < 0) cx = 0;
    if (cx >= (i32)width_) cx = (i32)width_ - 1;
    return (u32)cx;
}

u32 UniformGrid::cell_y(f32 world_y) const {
    i32 cy = (i32)(world_y / cell_size_);
    if (cy < 0) cy = 0;
    if (cy >= (i32)height_) cy = (i32)height_ - 1;
    return (u32)cy;
}

void UniformGrid::insert(Entity entity, const AABB& box) {
    u32 x0 = cell_x(box.min_x), y0 = cell_y(box.min_y);
    u32 x1 = cell_x(box.max_x), y1 = cell_y(box.max_y);
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);

    for (u32 y = y0; y <= y1; ++y) {
        for (u32 x = x0; x <= x1; ++x) {
            u32 idx = y * width_ + x;
            if (idx >= cells_.size()) continue;

            if (ref_count_ >= (u32)refs_.size()) {
                refs_.resize(refs_.size() * 2);
            }
            auto& ref = refs_[ref_count_++];
            ref.entity_index = entity.index;
            ref.next = cells_[idx].head;
            cells_[idx].head = &ref;
        }
    }
}

void UniformGrid::query(Entity entity, const AABB& box, std::vector<Entity>& out) const {
    u32 x0 = cell_x(box.min_x), y0 = cell_y(box.min_y);
    u32 x1 = cell_x(box.max_x), y1 = cell_y(box.max_y);
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);

    for (u32 y = y0; y <= y1; ++y) {
        for (u32 x = x0; x <= x1; ++x) {
            u32 idx = y * width_ + x;
            if (idx >= cells_.size()) continue;
            auto* ref = cells_[idx].head;
            while (ref) {
                Entity e{ref->entity_index, 0};
                if (e.index != entity.index) {
                    // avoid duplicates
                    bool dup = false;
                    for (auto& o : out) { if (o.index == e.index) { dup = true; break; } }
                    if (!dup) out.push_back(e);
                }
                ref = ref->next;
            }
        }
    }
}



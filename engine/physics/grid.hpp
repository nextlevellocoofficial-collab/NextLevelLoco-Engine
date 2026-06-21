// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include "../ecs/ecs.hpp"
#include "physics.hpp"
#include <vector>

// ---------------------------------------------------------------------------
// Uniform Grid for broad-phase collision culling
// ---------------------------------------------------------------------------
struct CellRef {
    u32 entity_index;
    CellRef* next{nullptr};
};

struct GridCell {
    CellRef* head{nullptr};
};

class UniformGrid {
public:
    UniformGrid(f32 cell_size = 2.0f, u32 width = 64, u32 height = 64);

    void clear();
    void insert(Entity entity, const AABB& box);
    void query(Entity entity, const AABB& box, std::vector<Entity>& out) const;

    u32 cell_x(f32 world_x) const;
    u32 cell_y(f32 world_y) const;

private:
    f32 cell_size_;
    u32 width_, height_;
    std::vector<GridCell> cells_;
    std::vector<CellRef> refs_;
    u32 ref_count_{0};
};

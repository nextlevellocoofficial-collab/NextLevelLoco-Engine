// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <cstdlib>
#include <cassert>
#include <new>

// ---------------------------------------------------------------------------
// Arena (Linear) Allocator — O(1) alloc, bulk reset
// ---------------------------------------------------------------------------
class ArenaAllocator {
public:
    ArenaAllocator() = default;
    explicit ArenaAllocator(usize capacity);
    ~ArenaAllocator();

    ArenaAllocator(const ArenaAllocator&) = delete;
    ArenaAllocator& operator=(const ArenaAllocator&) = delete;
    ArenaAllocator(ArenaAllocator&& other) noexcept;
    ArenaAllocator& operator=(ArenaAllocator&& other) noexcept;

    void init(usize capacity);

    void* alloc(usize size, usize align = alignof(max_align_t));
    void reset();

    usize used() const { return current_ - buffer_; }
    usize capacity() const { return buffer_ ? capacity_ : 0; }

    template<typename T, typename... Args>
    T* make(Args&&... args) {
        T* ptr = static_cast<T*>(alloc(sizeof(T), alignof(T)));
        if (ptr) new (ptr) T(std::forward<Args>(args)...);
        return ptr;
    }

private:
    u8* buffer_{nullptr};
    u8* current_{nullptr};
    usize capacity_{0};
};

// ---------------------------------------------------------------------------
// Pool Allocator — fixed-size blocks, O(1) free-list
// ---------------------------------------------------------------------------
class PoolAllocator {
public:
    PoolAllocator() = default;
    PoolAllocator(usize block_size, u32 count);
    ~PoolAllocator();

    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;
    PoolAllocator(PoolAllocator&& other) noexcept;
    PoolAllocator& operator=(PoolAllocator&& other) noexcept;

    void init(usize block_size, u32 count);

    void* alloc();
    void free(void* ptr);

    u32 available() const { return free_count_; }
    u32 total() const { return total_count_; }

private:
    u8* buffer_{nullptr};
    void* free_head_{nullptr};
    u32 free_count_{0};
    u32 total_count_{0};
    usize block_size_{0};
};

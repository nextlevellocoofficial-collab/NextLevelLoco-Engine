// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "memory.hpp"
#include <cstdlib>
#include <cstring>
#include <malloc.h>

// ---------------------------------------------------------------------------
// Arena
// ---------------------------------------------------------------------------
ArenaAllocator::ArenaAllocator(usize capacity) {
    init(capacity);
}

ArenaAllocator::~ArenaAllocator() {
    _aligned_free(buffer_);
}

ArenaAllocator::ArenaAllocator(ArenaAllocator&& other) noexcept
    : buffer_(other.buffer_), current_(other.current_), capacity_(other.capacity_) {
    other.buffer_ = nullptr;
    other.current_ = nullptr;
    other.capacity_ = 0;
}

ArenaAllocator& ArenaAllocator::operator=(ArenaAllocator&& other) noexcept {
    if (this != &other) {
        _aligned_free(buffer_);
        buffer_ = other.buffer_;
        current_ = other.current_;
        capacity_ = other.capacity_;
        other.buffer_ = nullptr;
        other.current_ = nullptr;
        other.capacity_ = 0;
    }
    return *this;
}

void ArenaAllocator::init(usize capacity) {
    buffer_ = static_cast<u8*>(_aligned_malloc(capacity, alignof(max_align_t)));
    current_ = buffer_;
    capacity_ = buffer_ ? capacity : 0;
}

void* ArenaAllocator::alloc(usize size, usize align) {
    if (!buffer_) return nullptr;

    usize current_addr = reinterpret_cast<usize>(current_);
    usize aligned = (current_addr + align - 1) & ~(align - 1);
    usize offset = aligned - current_addr;

    if ((current_ - buffer_) + offset + size > capacity_) return nullptr;

    current_ += offset;
    void* ptr = current_;
    current_ += size;
    return ptr;
}

void ArenaAllocator::reset() {
    current_ = buffer_;
}

// ---------------------------------------------------------------------------
// Pool
// ---------------------------------------------------------------------------
PoolAllocator::PoolAllocator(usize block_size, u32 count) {
    init(block_size, count);
}

PoolAllocator::~PoolAllocator() {
    _aligned_free(buffer_);
}

PoolAllocator::PoolAllocator(PoolAllocator&& other) noexcept
    : buffer_(other.buffer_), free_head_(other.free_head_),
      free_count_(other.free_count_), total_count_(other.total_count_),
      block_size_(other.block_size_) {
    other.buffer_ = nullptr;
    other.free_head_ = nullptr;
    other.free_count_ = 0;
    other.total_count_ = 0;
    other.block_size_ = 0;
}

PoolAllocator& PoolAllocator::operator=(PoolAllocator&& other) noexcept {
    if (this != &other) {
        _aligned_free(buffer_);
        buffer_ = other.buffer_;
        free_head_ = other.free_head_;
        free_count_ = other.free_count_;
        total_count_ = other.total_count_;
        block_size_ = other.block_size_;
        other.buffer_ = nullptr;
        other.free_head_ = nullptr;
        other.free_count_ = 0;
        other.total_count_ = 0;
        other.block_size_ = 0;
    }
    return *this;
}

void PoolAllocator::init(usize block_size, u32 count) {
    block_size_ = block_size < sizeof(void*) ? sizeof(void*) : block_size;
    total_count_ = count;
    free_count_ = count;

    buffer_ = static_cast<u8*>(_aligned_malloc(block_size_ * count, alignof(max_align_t)));

    free_head_ = buffer_;
    void** current = static_cast<void**>(free_head_);
    for (u32 i = 0; i < count - 1; ++i) {
        *current = buffer_ + (i + 1) * block_size_;
        current = static_cast<void**>(*current);
    }
    *current = nullptr;
}

void* PoolAllocator::alloc() {
    if (!free_head_) return nullptr;
    void* ptr = free_head_;
    free_head_ = *static_cast<void**>(free_head_);
    --free_count_;
    return ptr;
}

void PoolAllocator::free(void* ptr) {
    if (!ptr) return;
    *static_cast<void**>(ptr) = free_head_;
    free_head_ = ptr;
    ++free_count_;
}

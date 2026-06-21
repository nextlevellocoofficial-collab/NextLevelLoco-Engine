// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <cstddef>

inline u32 hash_fnv1a(const void* data, usize len) {
    u32 h = 2166136261u;
    const u8* p = static_cast<const u8*>(data);
    for (usize i = 0; i < len; ++i) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

inline u32 hash_str(const char* str) {
    return hash_fnv1a(str, strlen(str));
}

template<typename T>
inline u32 hash_bytes(const T& val) {
    return hash_fnv1a(&val, sizeof(T));
}

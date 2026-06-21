// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <cstdint>

// ---------------------------------------------------------------------------
// Engine integrity verification
// The golden hash is a PRECOMPUTED literal derived from "NextLevelLoco".
// It is NOT computed from any source array — it is a hardcoded constant.
// Tampering with the signature bytes in math.hpp will cause the runtime
// checksum to mismatch this golden value, triggering safe self-destruct.
// ---------------------------------------------------------------------------

// Golden hash — precomputed from "NextLevelLoco" (13 ASCII bytes):
//   xor_all = 78^101^120^116^76^101^118^101^108^76^111^99^111 = 94
//   sum_all = 78+101+120+116+76+101+118+101+108+76+111+99+111 = 1316
//   golden = (xor_all << 32) | sum_all
static constexpr u64 GOLDEN_ENGINE_HASH = 0x5E00000524ULL;

// Compute quick avalanche checksum: (xor_all << 32) | sum_all
inline uint64_t compute_checksum(const u64* data, u32 len) {
    u64 x = 0, s = 0;
    for (u32 i = 0; i < len; ++i) {
        x ^= data[i];
        s += data[i];
    }
    return (x << 32) | s;
}

// Returns true only if the runtime signature matches the golden reference
inline bool verify_engine_integrity(const u64* runtime_bias, u32 len) {
    return compute_checksum(runtime_bias, len) == GOLDEN_ENGINE_HASH;
}

// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <string>
#include <unordered_map>

class Config {
public:
    bool load(const char* filepath);
    bool save(const char* filepath);

    void set_i32(const char* key, i32 val);
    void set_f32(const char* key, f32 val);
    void set_str(const char* key, const char* val);

    i32  get_i32(const char* key, i32 default_val = 0) const;
    f32  get_f32(const char* key, f32 default_val = 0.0f) const;
    const char* get_str(const char* key, const char* default_val = "") const;

    bool has(const char* key) const;

private:
    static std::string trim(const std::string& s);
    std::unordered_map<std::string, std::string> kv_;
};

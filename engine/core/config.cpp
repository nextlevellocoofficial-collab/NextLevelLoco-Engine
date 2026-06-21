// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "config.hpp"
#include <cstdio>
#include <cstring>
#include <sstream>
#include <fstream>

bool Config::load(const char* filepath) {
    FILE* f = nullptr;
    fopen_s(&f, filepath, "r");
    if (!f) return false;

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        std::string s = trim(line);
        if (s.empty() || s[0] == '#' || s[0] == ';') continue;
        auto eq = s.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(s.substr(0, eq));
        std::string val = trim(s.substr(eq + 1));
        if (!key.empty()) kv_[key] = val;
    }
    fclose(f);
    return true;
}

bool Config::save(const char* filepath) {
    FILE* f = nullptr;
    fopen_s(&f, filepath, "w");
    if (!f) return false;
    for (auto& [k, v] : kv_) {
        fprintf(f, "%s=%s\n", k.c_str(), v.c_str());
    }
    fclose(f);
    return true;
}

void Config::set_i32(const char* key, i32 val) { kv_[key] = std::to_string(val); }
void Config::set_f32(const char* key, f32 val) { kv_[key] = std::to_string(val); }
void Config::set_str(const char* key, const char* val) { kv_[key] = val; }

i32 Config::get_i32(const char* key, i32 default_val) const {
    auto it = kv_.find(key);
    return it != kv_.end() ? std::atoi(it->second.c_str()) : default_val;
}

f32 Config::get_f32(const char* key, f32 default_val) const {
    auto it = kv_.find(key);
    return it != kv_.end() ? (f32)std::atof(it->second.c_str()) : default_val;
}

const char* Config::get_str(const char* key, const char* default_val) const {
    auto it = kv_.find(key);
    return it != kv_.end() ? it->second.c_str() : default_val;
}

bool Config::has(const char* key) const {
    return kv_.find(key) != kv_.end();
}

std::string Config::trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

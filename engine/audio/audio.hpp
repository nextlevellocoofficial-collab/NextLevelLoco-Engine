// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"

using AudioHandle = u32;
static constexpr AudioHandle INVALID_AUDIO = 0xFFFFFFFF;

class Audio {
public:
    Audio();
    ~Audio();

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();
    void shutdown();
    void update();

    AudioHandle load_wav(const char* filepath);
    AudioHandle create_tone(f32 frequency, f32 duration_sec, f32 volume = 0.5f);
    void play_sound(AudioHandle handle, bool loop = false);
    void stop_sound(AudioHandle handle);
    bool is_playing(AudioHandle handle) const;
    void destroy_sound(AudioHandle handle);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool initialized_{false};
};

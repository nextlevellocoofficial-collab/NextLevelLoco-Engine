// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "audio.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <xaudio2.h>

#pragma comment(lib, "XAudio2.lib")

#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <memory>

struct WavData {
    std::vector<u8> samples;
    u32 sample_rate;
    u16 bits_per_sample;
    u16 num_channels;
};

struct SoundEntry {
    IXAudio2SourceVoice* voice{nullptr};
    WavData wav;
    bool alive{false};
    bool loop{false};

    void destroy() {
        if (voice) {
            voice->Stop();
            voice->FlushSourceBuffers();
            voice->DestroyVoice();
            voice = nullptr;
        }
    }
};

struct Audio::Impl {
    IXAudio2* xaudio{nullptr};
    IXAudio2MasteringVoice* mastering{nullptr};
    std::vector<SoundEntry> sounds;
};

Audio::Audio() = default;
Audio::~Audio() { shutdown(); }

bool Audio::init() {
    auto i = std::make_unique<Impl>();

    HRESULT hr = XAudio2Create(&i->xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR);
    if (FAILED(hr)) {
        fprintf(stderr, "Audio: XAudio2Create failed 0x%08X\n", hr);
        return false;
    }

    hr = i->xaudio->CreateMasteringVoice(&i->mastering);
    if (FAILED(hr)) {
        fprintf(stderr, "Audio: CreateMasteringVoice failed 0x%08X\n", hr);
        i->xaudio->Release();
        return false;
    }

    impl_ = std::move(i);
    initialized_ = true;
    printf("[Audio] XAudio2 initialized\n");
    return true;
}

void Audio::shutdown() {
    if (!initialized_) return;
    initialized_ = false;
    if (impl_) {
        for (auto& s : impl_->sounds) s.destroy();
        impl_->sounds.clear();
        if (impl_->mastering) { impl_->mastering->DestroyVoice(); impl_->mastering = nullptr; }
        if (impl_->xaudio) { impl_->xaudio->Release(); impl_->xaudio = nullptr; }
    }
    impl_.reset();
}

void Audio::update() {
    if (!initialized_ || !impl_) return;
    for (auto& s : impl_->sounds) {
        if (s.alive && s.loop && s.voice) {
            XAUDIO2_VOICE_STATE vs;
            s.voice->GetState(&vs);
            if (vs.BuffersQueued == 0) {
                XAUDIO2_BUFFER buf{};
                buf.AudioBytes = (UINT32)s.wav.samples.size();
                buf.pAudioData = s.wav.samples.data();
                buf.LoopCount = XAUDIO2_LOOP_INFINITE;
                s.voice->SubmitSourceBuffer(&buf);
            }
        }
    }
}

static SoundEntry create_source_voice(IXAudio2* xa, const WavData& wav, bool loop) {
    SoundEntry entry;
    entry.wav = wav;
    entry.loop = loop;

    WAVEFORMATEX wfx{};
    wfx.wFormatTag      = WAVE_FORMAT_PCM;
    wfx.nChannels       = wav.num_channels;
    wfx.nSamplesPerSec  = wav.sample_rate;
    wfx.wBitsPerSample  = wav.bits_per_sample;
    wfx.nBlockAlign     = wfx.nChannels * wfx.wBitsPerSample / 8;
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
    wfx.cbSize          = 0;

    HRESULT hr = xa->CreateSourceVoice(&entry.voice, &wfx);
    if (FAILED(hr)) {
        fprintf(stderr, "Audio: CreateSourceVoice failed 0x%08X\n", hr);
        return entry;
    }

    XAUDIO2_BUFFER buf{};
    buf.AudioBytes = (UINT32)wav.samples.size();
    buf.pAudioData = wav.samples.data();
    buf.Flags = XAUDIO2_END_OF_STREAM;
    if (loop) buf.LoopCount = XAUDIO2_LOOP_INFINITE;

    hr = entry.voice->SubmitSourceBuffer(&buf);
    if (FAILED(hr)) {
        fprintf(stderr, "Audio: SubmitSourceBuffer failed 0x%08X\n", hr);
        entry.voice->DestroyVoice();
        entry.voice = nullptr;
        return entry;
    }

    return entry;
}

// --- WAV file loader (RIFF) ---
AudioHandle Audio::load_wav(const char* filepath) {
    if (!initialized_ || !impl_) return INVALID_AUDIO;

    FILE* f = nullptr;
    fopen_s(&f, filepath, "rb");
    if (!f) { fprintf(stderr, "load_wav: cannot open '%s'\n", filepath); return INVALID_AUDIO; }

    fseek(f, 0, SEEK_END);
    u32 file_size = (u32)ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<u8> buf(file_size);
    fread(buf.data(), 1, file_size, f);
    fclose(f);

    if (file_size < 44 || buf[0] != 'R' || buf[1] != 'I' || buf[2] != 'F' || buf[3] != 'F') {
        fprintf(stderr, "load_wav: not a valid WAV file\n");
        return INVALID_AUDIO;
    }

    u16 channels     = *(u16*)(buf.data() + 22);
    u32 sample_rate  = *(u32*)(buf.data() + 24);
    u16 bits_per_samp = *(u16*)(buf.data() + 34);

    u32 data_start = 44;
    for (u32 i = 36; i + 8 <= file_size; ++i) {
        if (buf[i] == 'd' && buf[i+1] == 'a' && buf[i+2] == 't' && buf[i+3] == 'a') {
            data_start = i + 8;
            break;
        }
    }

    if (data_start >= file_size) {
        fprintf(stderr, "load_wav: no data chunk found\n");
        return INVALID_AUDIO;
    }

    WavData wav;
    wav.samples.assign(buf.begin() + data_start, buf.end());
    wav.sample_rate = sample_rate;
    wav.bits_per_sample = bits_per_samp;
    wav.num_channels = channels;

    SoundEntry entry = create_source_voice(impl_->xaudio, wav, false);
    if (!entry.voice) return INVALID_AUDIO;

    for (u32 i = 0; i < impl_->sounds.size(); ++i) {
        if (!impl_->sounds[i].alive) {
            impl_->sounds[i] = std::move(entry);
            impl_->sounds[i].alive = true;
            return i;
        }
    }

    impl_->sounds.push_back(std::move(entry));
    impl_->sounds.back().alive = true;
    return (AudioHandle)(impl_->sounds.size() - 1);
}

// --- Generate a sine wave tone ---
AudioHandle Audio::create_tone(f32 frequency, f32 duration_sec, f32 volume) {
    if (!initialized_ || !impl_) return INVALID_AUDIO;

    u32 sample_rate = 44100;
    u32 num_samples = (u32)(sample_rate * duration_sec);
    u16 bits = 16;
    u16 channels = 1;

    WavData wav;
    wav.samples.resize(num_samples * channels * (bits / 8));
    wav.sample_rate = sample_rate;
    wav.bits_per_sample = bits;
    wav.num_channels = channels;

    i16* samples = (i16*)wav.samples.data();
    for (u32 i = 0; i < num_samples; ++i) {
        f32 t = (f32)i / (f32)sample_rate;
        f32 value = std::sin(6.2831853f * frequency * t);
        samples[i] = (i16)(value * volume * 32767.0f);
    }

    // Fade out last 0.01s to avoid click
    u32 fade_samples = (u32)(0.01f * sample_rate);
    if (fade_samples > num_samples) fade_samples = num_samples;
    for (u32 i = num_samples - fade_samples; i < num_samples; ++i) {
        f32 fade = (f32)(num_samples - i) / (f32)fade_samples;
        samples[i] = (i16)(samples[i] * fade);
    }

    SoundEntry entry = create_source_voice(impl_->xaudio, wav, false);
    if (!entry.voice) return INVALID_AUDIO;

    for (u32 i = 0; i < impl_->sounds.size(); ++i) {
        if (!impl_->sounds[i].alive) {
            impl_->sounds[i] = std::move(entry);
            impl_->sounds[i].alive = true;
            return i;
        }
    }

    impl_->sounds.push_back(std::move(entry));
    impl_->sounds.back().alive = true;
    return (AudioHandle)(impl_->sounds.size() - 1);
}

void Audio::play_sound(AudioHandle handle, bool loop) {
    if (!initialized_ || !impl_ || handle >= impl_->sounds.size()) return;
    auto& s = impl_->sounds[handle];
    if (!s.alive || !s.voice) return;
    s.loop = loop;
    s.voice->Start(0);
}

void Audio::stop_sound(AudioHandle handle) {
    if (!initialized_ || !impl_ || handle >= impl_->sounds.size()) return;
    auto& s = impl_->sounds[handle];
    if (!s.alive || !s.voice) return;
    s.voice->Stop();
    s.voice->FlushSourceBuffers();

    // Re-submit for future plays
    XAUDIO2_BUFFER buf{};
    buf.AudioBytes = (UINT32)s.wav.samples.size();
    buf.pAudioData = s.wav.samples.data();
    buf.Flags = XAUDIO2_END_OF_STREAM;
    s.voice->SubmitSourceBuffer(&buf);
}

bool Audio::is_playing(AudioHandle handle) const {
    if (!initialized_ || !impl_ || handle >= impl_->sounds.size()) return false;
    auto& s = impl_->sounds[handle];
    if (!s.alive || !s.voice) return false;
    XAUDIO2_VOICE_STATE vs;
    s.voice->GetState(&vs);
    return vs.BuffersQueued > 0 || vs.pCurrentBufferContext != nullptr;
}

void Audio::destroy_sound(AudioHandle handle) {
    if (!initialized_ || !impl_ || handle >= impl_->sounds.size()) return;
    auto& s = impl_->sounds[handle];
    if (!s.alive) return;
    s.destroy();
    s.wav.samples.clear();
    s.alive = false;
}

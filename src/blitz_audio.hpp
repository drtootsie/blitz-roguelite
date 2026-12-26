#pragma once

#include "blitz_core.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

#if defined(BLITZ_HAS_SDL_MIXER)
#if __has_include(<SDL2/SDL_mixer.h>)
#include <SDL2/SDL_mixer.h>
#elif __has_include(<SDL_mixer.h>)
#include <SDL_mixer.h>
#endif
#endif

namespace blitz {

class AudioEngine {
public:
    static constexpr int kSampleRate = 44100;
    static constexpr int kMaxVoices = 8;

    ~AudioEngine() { shutdown(); }

    bool init(int initialVolumePct = 80) {
        setVolume(initialVolumePct);
        buildAllSounds();

#if defined(BLITZ_HAS_SDL_MIXER)
        if (Mix_OpenAudio(kSampleRate, AUDIO_S16SYS, 1, 1024) == 0) {
            Mix_AllocateChannels(kMaxVoices);
            for (size_t i = 0; i < static_cast<size_t>(SfxId::Count); ++i) {
                auto* raw = reinterpret_cast<Uint8*>(sounds_[i].data());
                const Uint32 len = static_cast<Uint32>(sounds_[i].size() * sizeof(int16_t));
                mixChunks_[i] = Mix_QuickLoad_RAW(raw, len);
            }
            useMixer_ = true;
            initialized_ = true;
            applyVolume();
            return true;
        }
#endif

        SDL_AudioSpec want{};
        want.freq = kSampleRate;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 1024;
        want.callback = &AudioEngine::audioCallback;
        want.userdata = this;

        deviceId_ = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
        if (deviceId_ == 0) {
            initialized_ = false;
            return false;
        }
        SDL_PauseAudioDevice(deviceId_, 0);
        initialized_ = true;
        return true;
    }

    void shutdown() {
#if defined(BLITZ_HAS_SDL_MIXER)
        if (useMixer_) {
            for (auto*& chunk : mixChunks_) {
                if (chunk) {
                    Mix_FreeChunk(chunk);
                    chunk = nullptr;
                }
            }
            Mix_CloseAudio();
            useMixer_ = false;
        }
#endif
        if (deviceId_ != 0) {
            SDL_LockAudioDevice(deviceId_);
            for (auto& v : voices_) v.active = false;
            SDL_UnlockAudioDevice(deviceId_);
            SDL_CloseAudioDevice(deviceId_);
            deviceId_ = 0;
        }
        initialized_ = false;
    }

    void setVolume(int volumePct) {
        volumePct_ = std::clamp(volumePct, 0, 100);
        applyVolume();
    }

    void play(SfxId id) {
        if (!initialized_ || volumePct_ <= 0) return;
        const auto idx = static_cast<size_t>(id);
        if (idx >= sounds_.size() || sounds_[idx].empty()) return;

#if defined(BLITZ_HAS_SDL_MIXER)
        if (useMixer_ && mixChunks_[idx]) {
            Mix_PlayChannel(-1, mixChunks_[idx], 0);
            return;
        }
#endif
        if (deviceId_ == 0) return;
        SDL_LockAudioDevice(deviceId_);
        // Find an inactive voice, or overwrite the oldest active voice
        size_t slot = 0;
        size_t maxCursor = 0;
        bool foundFree = false;
        for (size_t i = 0; i < voices_.size(); ++i) {
            if (!voices_[i].active) {
                slot = i;
                foundFree = true;
                break;
            }
            if (voices_[i].cursor >= maxCursor) {
                maxCursor = voices_[i].cursor;
                slot = i;
            }
        }
        (void)foundFree;
        voices_[slot].sfxIndex = idx;
        voices_[slot].cursor = 0;
        voices_[slot].active = true;
        SDL_UnlockAudioDevice(deviceId_);
    }

    void playMask(uint32_t mask) {
        if (mask == 0) return;
        for (uint8_t i = 0; i < static_cast<uint8_t>(SfxId::Count); ++i) {
            if ((mask & (1u << i)) != 0u) {
                play(static_cast<SfxId>(i));
            }
        }
    }

private:
    struct Voice {
        size_t sfxIndex = 0;
        size_t cursor = 0;
        bool active = false;
    };

    std::array<std::vector<int16_t>, static_cast<size_t>(SfxId::Count)> sounds_{};
    std::array<Voice, kMaxVoices> voices_{};
    SDL_AudioDeviceID deviceId_ = 0;
    int volumePct_ = 80;
    bool initialized_ = false;

#if defined(BLITZ_HAS_SDL_MIXER)
    std::array<Mix_Chunk*, static_cast<size_t>(SfxId::Count)> mixChunks_{};
    bool useMixer_ = false;
#endif

    void applyVolume() {
#if defined(BLITZ_HAS_SDL_MIXER)
        if (useMixer_) {
            const int mixVol = (volumePct_ * MIX_MAX_VOLUME) / 100;
            Mix_Volume(-1, mixVol);
        }
#endif
    }

    static void SDLCALL audioCallback(void* userdata, Uint8* stream, int len) {
        auto* self = static_cast<AudioEngine*>(userdata);
        auto* out = reinterpret_cast<int16_t*>(stream);
        const int sampleCount = len / static_cast<int>(sizeof(int16_t));
        std::fill(out, out + sampleCount, int16_t{0});

        const float gain = static_cast<float>(self->volumePct_) / 100.0f;
        for (int s = 0; s < sampleCount; ++s) {
            int32_t mixed = 0;
            for (auto& v : self->voices_) {
                if (!v.active) continue;
                const auto& buf = self->sounds_[v.sfxIndex];
                if (v.cursor < buf.size()) {
                    mixed += buf[v.cursor++];
                } else {
                    v.active = false;
                }
            }
            const int32_t scaled = static_cast<int32_t>(static_cast<float>(mixed) * gain);
            out[s] = static_cast<int16_t>(std::clamp(scaled, -32767, 32767));
        }
    }

    static float nextNoise(uint32_t& rng) {
        rng = rng * 1664525u + 1013904223u;
        return (static_cast<float>(rng >> 16) / 32767.5f) - 1.0f;
    }

    void buildAllSounds() {
        constexpr float kTwoPi = 6.28318530718f;
        uint32_t rng = 0xB1721337u;

        // 0: MenuMove - crisp short UI blip
        {
            const int n = kSampleRate * 55 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::MenuMove)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float env = 1.0f - static_cast<float>(i) / static_cast<float>(n);
                const float freq = 520.0f + 220.0f * (static_cast<float>(i) / static_cast<float>(n));
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::sin(kTwoPi * freq * t) * env * 7500.0f);
            }
        }

        // 1: MenuConfirm - two-note arcade chime
        {
            const int n = kSampleRate * 140 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::MenuConfirm)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float env = 1.0f - static_cast<float>(i) / static_cast<float>(n);
                const float freq = (i < n / 2) ? 660.0f : 990.0f;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::sin(kTwoPi * freq * t) * env * 9000.0f);
            }
        }

        // 2: Whistle - dual-tone pea whistle trill
        {
            const int n = kSampleRate * 260 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::Whistle)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 12.0f) * std::min(1.0f, (1.0f - p) * 6.0f);
                const float trill = 0.75f + 0.25f * std::sin(kTwoPi * 36.0f * t);
                const float tone = 0.65f * std::sin(kTwoPi * 2850.0f * t) +
                                   0.35f * std::sin(kTwoPi * 3120.0f * t);
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(tone * trill * env * 10500.0f);
            }
        }

        // 3: Hit - punchy low-end tackle thud + filtered crunch
        {
            const int n = kSampleRate * 190 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::Hit)];
            buf.resize(static_cast<size_t>(n));
            float lp = 0.0f;
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::exp(-p * 6.0f);
                const float boom = std::sin(kTwoPi * (145.0f - 95.0f * p) * t);
                lp = lp * 0.7f + nextNoise(rng) * 0.3f;
                const float sample = (boom * 0.72f + lp * 0.55f) * env;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample * 16500.0f, -32000.0f, 32000.0f));
            }
        }

        // 4: CrowdCheer - stadium crowd roar swell
        {
            const int n = kSampleRate * 750 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::CrowdCheer)];
            buf.resize(static_cast<size_t>(n));
            float lp1 = 0.0f;
            float lp2 = 0.0f;
            for (int i = 0; i < n; ++i) {
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::sin(3.14159265f * p);
                const float raw = nextNoise(rng);
                lp1 = lp1 * 0.85f + raw * 0.15f;
                lp2 = lp2 * 0.94f + lp1 * 0.06f;
                const float cheer = (lp1 - lp2 * 0.5f) * env;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(cheer * 22000.0f, -30000.0f, 30000.0f));
            }
        }

        // 5: PassThrow - quick air whoosh
        {
            const int n = kSampleRate * 140 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::PassThrow)];
            buf.resize(static_cast<size_t>(n));
            float lp = 0.0f;
            for (int i = 0; i < n; ++i) {
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::sin(3.14159265f * p);
                lp = lp * 0.78f + nextNoise(rng) * 0.22f;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(lp * env * 13000.0f, -28000.0f, 28000.0f));
            }
        }

        // 6: Catch - crisp leather pop
        {
            const int n = kSampleRate * 75 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::Catch)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::exp(-p * 7.5f);
                const float pop = std::sin(kTwoPi * (280.0f - 120.0f * p) * t) + 0.3f * nextNoise(rng);
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(pop * env * 11500.0f, -30000.0f, 30000.0f));
            }
        }

        // 7: TouchdownHorn - arcade brass fanfare chord
        {
            const int n = kSampleRate * 550 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::TouchdownHorn)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 15.0f) * (1.0f - 0.35f * p);
                const float f1 = std::sin(kTwoPi * 261.63f * t);
                const float f2 = std::sin(kTwoPi * 329.63f * t);
                const float f3 = std::sin(kTwoPi * 392.00f * t);
                const float horn = std::tanh((f1 + f2 + f3) * 0.7f);
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(horn * env * 12500.0f);
            }
        }

        // 8: LateralPitch - snappy rising pitch chirp
        {
            const int n = kSampleRate * 110 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::LateralPitch)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::sin(3.14159265f * p);
                const float freq = 440.0f + 420.0f * p;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::sin(kTwoPi * freq * t) * env * 10500.0f);
            }
        }

        // 9: GamebreakerChime - power-chord arpeggio + sub drop
        {
            const int n = kSampleRate * 480 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::GamebreakerChime)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 18.0f) * (1.0f - 0.45f * p);
                const float root = (p < 0.33f) ? 220.0f : ((p < 0.66f) ? 277.18f : 329.63f);
                const float sig = std::tanh(0.8f * (std::sin(kTwoPi * root * t) + std::sin(kTwoPi * root * 1.5f * t)));
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(sig * env * 13500.0f);
            }
        }

        // 10: FirstDownStinger - crisp rising 3-note brass fanfare (C5 -> E5 -> G5)
        {
            const int n = kSampleRate * 320 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::FirstDownStinger)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 20.0f) * (1.0f - 0.30f * p);
                const float freq = (p < 0.30f) ? 523.25f : ((p < 0.60f) ? 659.25f : 783.99f);
                const float tone = std::tanh(0.9f * (std::sin(kTwoPi * freq * t) + 0.45f * std::sin(kTwoPi * freq * 2.0f * t)));
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(tone * env * 12000.0f);
            }
        }

        // 11: FourthDownStinger - heavy defensive stop slam (G3+D4 -> C4)
        {
            const int n = kSampleRate * 360 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::FourthDownStinger)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 18.0f) * std::exp(-p * 2.8f);
                const float f1 = (p < 0.45f) ? 196.00f : 130.81f;
                const float f2 = (p < 0.45f) ? 293.66f : 196.00f;
                const float tone = std::tanh(0.85f * (std::sin(kTwoPi * f1 * t) + std::sin(kTwoPi * f2 * t)));
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(tone * env * 13500.0f);
            }
        }

        // 12: TurnoverStinger - dramatic descending siren horn (G4 -> Eb4 -> C4)
        {
            const int n = kSampleRate * 420 / 1000;
            auto& buf = sounds_[static_cast<size_t>(SfxId::TurnoverStinger)];
            buf.resize(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / kSampleRate;
                const float p = static_cast<float>(i) / static_cast<float>(n);
                const float env = std::min(1.0f, p * 16.0f) * (1.0f - 0.35f * p);
                const float freq = (p < 0.33f) ? 392.00f : ((p < 0.66f) ? 311.13f : 261.63f);
                const float tone = std::tanh(0.9f * (std::sin(kTwoPi * freq * t) + 0.5f * std::sin(kTwoPi * freq * 1.5f * t)));
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(tone * env * 13000.0f);
            }
        }
    }
};

} // namespace blitz

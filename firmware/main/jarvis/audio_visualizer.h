/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace jarvis {

constexpr size_t kAudioBandCount = 8;

struct AudioMetrics {
    float rms          = 0.0f;  // 0.0..1.0 normalized
    float peak         = 0.0f;  // 0.0..1.0
    float envelope     = 0.0f;  // smoothed energy for avatar pulse
    bool voiceActive   = false;
    std::array<float, kAudioBandCount> bands{};
};

class AudioVisualizer {
public:
    static AudioVisualizer& instance();

    // Thread-safe, lock-free sample ingestion from I2S / AudioCodec tasks
    void feedOutputSamples(const int16_t* samples, size_t count);
    void feedInputSamples(const int16_t* samples, size_t count);

    // Call once per display frame to decay envelopes smoothly
    void tick(float dtSec, bool simulateIfSilent, float timeSec, bool isSpeaking);

    AudioMetrics getMetrics() const;
    void setManualLevel(float level);  // For simulator/API testing

private:
    AudioVisualizer() = default;
    void analyzeChunk(const int16_t* samples, size_t count, bool isOutput);

    std::atomic<float> _raw_rms{0.0f};
    std::atomic<float> _raw_peak{0.0f};
    std::atomic<bool> _vad{false};
    std::atomic<uint32_t> _last_feed_seq{0};
    std::array<std::atomic<float>, kAudioBandCount> _raw_bands{};

    float _smoothed_env{0.0f};
    std::array<float, kAudioBandCount> _smoothed_bands{};
    float _manual_level{0.0f};
    uint32_t _last_seen_seq{0};
    float _silence_timer{0.0f};
};

}  // namespace jarvis

/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "audio_visualizer.h"
#include <algorithm>
#include <cmath>

namespace jarvis {

AudioVisualizer& AudioVisualizer::instance()
{
    static AudioVisualizer inst;
    return inst;
}

void AudioVisualizer::analyzeChunk(const int16_t* samples, size_t count, bool isOutput)
{
    if (!samples || count == 0) {
        return;
    }

    double sumSq = 0.0;
    int32_t maxA = 0;

    // Stride to keep CPU cost negligible (< 0.1ms on ESP32-S3)
    const size_t stride = (count > 256) ? (count / 128) : 1;
    size_t n            = 0;

    // Lightweight 8-band zero-crossing / sub-block energy approximation
    std::array<float, kAudioBandCount> bandAcc{};
    const size_t bandSpan = std::max<size_t>(1, count / kAudioBandCount);

    for (size_t i = 0; i < count; i += stride) {
        const int32_t s = samples[i];
        const int32_t a = s < 0 ? -s : s;
        sumSq += static_cast<double>(s) * static_cast<double>(s);
        if (a > maxA) maxA = a;

        size_t b = std::min(kAudioBandCount - 1, i / bandSpan);
        // High-frequency emphasis on upper bands via first-order difference
        float diff = (i >= stride) ? std::fabs(static_cast<float>(s - samples[i - stride])) : static_cast<float>(a);
        float w    = (b < 3) ? static_cast<float>(a) : (0.5f * static_cast<float>(a) + 0.5f * diff);
        bandAcc[b] += w;
        ++n;
    }

    if (n == 0) return;

    const float rms  = std::clamp(static_cast<float>(std::sqrt(sumSq / static_cast<double>(n)) / 12000.0), 0.0f, 1.0f);
    const float peak = std::clamp(static_cast<float>(maxA) / 28000.0f, 0.0f, 1.0f);

    _raw_rms.store(rms, std::memory_order_relaxed);
    _raw_peak.store(peak, std::memory_order_relaxed);
    _vad.store(rms > (isOutput ? 0.03f : 0.05f), std::memory_order_relaxed);

    const float normDiv = std::max(1.0f, static_cast<float>(n) / static_cast<float>(kAudioBandCount)) * 11000.0f;
    for (size_t b = 0; b < kAudioBandCount; ++b) {
        float val = std::clamp(bandAcc[b] / normDiv, 0.0f, 1.0f);
        _raw_bands[b].store(val, std::memory_order_relaxed);
    }

    _last_feed_seq.fetch_add(1, std::memory_order_relaxed);
}

void AudioVisualizer::feedOutputSamples(const int16_t* samples, size_t count)
{
    analyzeChunk(samples, count, true);
}

void AudioVisualizer::feedInputSamples(const int16_t* samples, size_t count)
{
    analyzeChunk(samples, count, false);
}

void AudioVisualizer::setManualLevel(float level)
{
    _manual_level = std::clamp(level, 0.0f, 1.0f);
}

void AudioVisualizer::tick(float dtSec, bool simulateIfSilent, float timeSec, bool isSpeaking)
{
    dtSec = std::clamp(dtSec, 0.005f, 0.1f);
    uint32_t seq = _last_feed_seq.load(std::memory_order_relaxed);
    if (seq != _last_seen_seq) {
        _last_seen_seq = seq;
        _silence_timer = 0.0f;
    } else {
        _silence_timer += dtSec;
    }

    float targetRms = (_silence_timer < 0.25f) ? _raw_rms.load(std::memory_order_relaxed) : 0.0f;
    if (_manual_level > targetRms) {
        targetRms = _manual_level;
    }

    if (simulateIfSilent && _silence_timer >= 0.25f && isSpeaking && _manual_level <= 0.01f) {
        // Organic speech modulation fallback if codec hook isn't active
        targetRms = 0.28f + 0.22f * std::sin(timeSec * 11.0f) + 0.14f * std::sin(timeSec * 23.0f);
        targetRms = std::clamp(targetRms, 0.08f, 0.85f);
    }

    const float attack  = 1.0f - std::exp(-dtSec * 22.0f);
    const float release = 1.0f - std::exp(-dtSec * 7.5f);
    const float alpha   = (targetRms > _smoothed_env) ? attack : release;
    _smoothed_env += (targetRms - _smoothed_env) * alpha;

    for (size_t b = 0; b < kAudioBandCount; ++b) {
        float targetB = (_silence_timer < 0.25f) ? _raw_bands[b].load(std::memory_order_relaxed) : 0.0f;
        if (targetB < targetRms * 0.4f) {
            float wave = 0.55f + 0.45f * std::sin(timeSec * (5.0f + b * 1.9f) + b * 0.9f);
            targetB    = std::clamp(targetRms * wave, 0.0f, 1.0f);
        }
        const float ba = (targetB > _smoothed_bands[b]) ? attack : release;
        _smoothed_bands[b] += (targetB - _smoothed_bands[b]) * ba;
    }
}

AudioMetrics AudioVisualizer::getMetrics() const
{
    AudioMetrics m;
    m.rms         = _raw_rms.load(std::memory_order_relaxed);
    m.peak        = _raw_peak.load(std::memory_order_relaxed);
    m.envelope    = _smoothed_env;
    m.voiceActive = _vad.load(std::memory_order_relaxed) || (_smoothed_env > 0.06f);
    m.bands       = _smoothed_bands;
    return m;
}

}  // namespace jarvis

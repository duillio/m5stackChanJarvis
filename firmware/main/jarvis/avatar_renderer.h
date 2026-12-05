/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "audio_visualizer.h"
#include "jarvis_types.h"
#include "theme_engine.h"
#include <array>
#include <cstdint>

namespace jarvis {

constexpr int kScreenWidth   = 320;
constexpr int kScreenHeight  = 240;
constexpr int kMaxParticles  = 96;
constexpr int kNeuralNodes   = 24;

struct RenderContext {
    float timeSec        = 0.0f;
    float dtSec          = 0.033f;
    float bootProgress   = 1.0f;  // 0.0 -> 1.0 during BOOTING
    float updateProgress = 0.0f;  // 0.0 -> 1.0 during UPDATING
    JarvisState state    = JarvisState::Idle;
    uint8_t batteryPct   = 100;
    bool charging        = false;
    bool wifiConnected   = false;
    int wifiRssi         = -60;
    bool micActive       = false;
    uint8_t currentFps   = 25;
    AudioMetrics audio{};
};

class AvatarRenderer {
public:
    AvatarRenderer();

    // Renders the active procedural avatar into a 320x240 RGB565 framebuffer
    void render(uint16_t* fb, const JarvisConfig& cfg, const RenderContext& ctx);

    // Smoothly transitions palette between states
    const ThemePalette& currentPalette() const { return _smooth_palette; }

private:
    struct Particle {
        float angle;
        float radius;
        float speed;
        float tilt;
        float phase;
        uint8_t size;
    };

    struct NeuralNode {
        float x, y, vx, vy, phase;
    };

    // Precomputed 256-step trigonometric LUT
    std::array<float, 256> _sin_lut{};
    std::array<float, 256> _cos_lut{};
    std::array<Particle, kMaxParticles> _particles{};
    std::array<NeuralNode, kNeuralNodes> _nodes{};
    ThemePalette _smooth_palette{{0, 212, 255}, {0, 74, 173}, {120, 240, 255}, {235, 250, 255}, {0, 0, 0}};
    bool _palette_init = false;

    inline float fastSin(float rad) const;
    inline float fastCos(float rad) const;

    // Fast RGB565 drawing primitives
    static void clearFb(uint16_t* fb, uint16_t color);
    static void putPixel(uint16_t* fb, int x, int y, uint16_t color, bool additive = true);
    static void drawLine(uint16_t* fb, int x0, int y0, int x1, int y1, uint16_t color, bool additive = true);
    static void drawCircle(uint16_t* fb, int cx, int cy, int r, uint16_t color, bool additive = true);
    static void fillCircle(uint16_t* fb, int cx, int cy, int r, uint16_t color, bool additive = false);
    static void drawGlowCore(uint16_t* fb, int cx, int cy, int radius, const Rgb888& inner, const Rgb888& outer,
                             float glowGain);
    void drawArc(uint16_t* fb, int cx, int cy, int r, float startRad, float endRad, uint16_t color, int thickness = 1);
    void drawTiltedRing(uint16_t* fb, int cx, int cy, float rx, float ry, float rotRad, float dashPhase, bool dashed,
                        uint16_t color);

    // HUD & Avatar implementations
    void drawHudOverlay(uint16_t* fb, const ThemePalette& pal, const RenderContext& ctx);
    void renderJarvisOrb(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderJarvisReactor(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderNeuralNetwork(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderSmileyAi(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderCyberEye(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderAudioSpectrum(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
    void renderHalInterface(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal, const RenderContext& ctx);
};

}  // namespace jarvis

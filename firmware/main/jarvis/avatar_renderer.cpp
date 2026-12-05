/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "avatar_renderer.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace jarvis {

namespace {
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
}  // namespace

AvatarRenderer::AvatarRenderer()
{
    for (int i = 0; i < 256; ++i) {
        float a     = (static_cast<float>(i) / 256.0f) * kTwoPi;
        _sin_lut[i] = std::sin(a);
        _cos_lut[i] = std::cos(a);
    }

    // Deterministic pseudo-random particle field for holographic depth
    uint32_t seed = 0x57A8C11Au;
    auto nextRand = [&]() -> float {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
    };

    for (int i = 0; i < kMaxParticles; ++i) {
        _particles[i].angle  = nextRand() * kTwoPi;
        _particles[i].radius = 28.0f + nextRand() * 78.0f;
        _particles[i].speed  = (nextRand() > 0.5f ? 1.0f : -1.0f) * (0.35f + nextRand() * 1.15f);
        _particles[i].tilt   = 0.30f + nextRand() * 0.65f;
        _particles[i].phase  = nextRand() * kTwoPi;
        _particles[i].size   = (nextRand() > 0.72f) ? 2 : 1;
    }

    for (int i = 0; i < kNeuralNodes; ++i) {
        _nodes[i].x     = 48.0f + nextRand() * (kScreenWidth - 96.0f);
        _nodes[i].y     = 36.0f + nextRand() * (kScreenHeight - 72.0f);
        _nodes[i].vx    = (nextRand() - 0.5f) * 28.0f;
        _nodes[i].vy    = (nextRand() - 0.5f) * 22.0f;
        _nodes[i].phase = nextRand() * kTwoPi;
    }
}

inline float AvatarRenderer::fastSin(float rad) const
{
    int idx = static_cast<int>(rad * (256.0f / kTwoPi)) & 255;
    return _sin_lut[idx];
}

inline float AvatarRenderer::fastCos(float rad) const
{
    int idx = static_cast<int>(rad * (256.0f / kTwoPi)) & 255;
    return _cos_lut[idx];
}

void AvatarRenderer::clearFb(uint16_t* fb, uint16_t color)
{
    if (color == 0) {
        std::memset(fb, 0, sizeof(uint16_t) * kScreenWidth * kScreenHeight);
    } else {
        std::fill_n(fb, kScreenWidth * kScreenHeight, color);
    }
}

void AvatarRenderer::putPixel(uint16_t* fb, int x, int y, uint16_t color, bool additive)
{
    if (static_cast<unsigned>(x) >= static_cast<unsigned>(kScreenWidth) ||
        static_cast<unsigned>(y) >= static_cast<unsigned>(kScreenHeight)) {
        return;
    }
    uint16_t& dst = fb[y * kScreenWidth + x];
    dst           = additive ? ThemeEngine::addRgb565(dst, color) : color;
}

void AvatarRenderer::drawLine(uint16_t* fb, int x0, int y0, int x1, int y1, uint16_t color, bool additive)
{
    int dx  = std::abs(x1 - x0);
    int sx  = x0 < x1 ? 1 : -1;
    int dy  = -std::abs(y1 - y0);
    int sy  = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        putPixel(fb, x0, y0, color, additive);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void AvatarRenderer::drawCircle(uint16_t* fb, int cx, int cy, int r, uint16_t color, bool additive)
{
    if (r <= 0) return;
    int x = r;
    int y = 0;
    int d = 1 - r;
    while (x >= y) {
        putPixel(fb, cx + x, cy + y, color, additive);
        putPixel(fb, cx + y, cy + x, color, additive);
        putPixel(fb, cx - y, cy + x, color, additive);
        putPixel(fb, cx - x, cy + y, color, additive);
        putPixel(fb, cx - x, cy - y, color, additive);
        putPixel(fb, cx - y, cy - x, color, additive);
        putPixel(fb, cx + y, cy - x, color, additive);
        putPixel(fb, cx + x, cy - y, color, additive);
        ++y;
        if (d < 0) {
            d += 2 * y + 1;
        } else {
            --x;
            d += 2 * (y - x) + 1;
        }
    }
}

void AvatarRenderer::fillCircle(uint16_t* fb, int cx, int cy, int r, uint16_t color, bool additive)
{
    if (r <= 0) return;
    int r2 = r * r;
    for (int dy = -r; dy <= r; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= kScreenHeight) continue;
        int dxMax = static_cast<int>(std::sqrt(static_cast<float>(r2 - dy * dy)));
        int x0    = std::max(0, cx - dxMax);
        int x1    = std::min(kScreenWidth - 1, cx + dxMax);
        uint16_t* row = fb + y * kScreenWidth;
        if (additive) {
            for (int x = x0; x <= x1; ++x) {
                row[x] = ThemeEngine::addRgb565(row[x], color);
            }
        } else {
            for (int x = x0; x <= x1; ++x) {
                row[x] = color;
            }
        }
    }
}

void AvatarRenderer::drawGlowCore(uint16_t* fb, int cx, int cy, int radius, const Rgb888& inner, const Rgb888& outer,
                                  float glowGain)
{
    if (radius <= 2) return;
    const int r2 = radius * radius;
    const float invR = 1.0f / static_cast<float>(radius);

    for (int dy = -radius; dy <= radius; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= kScreenHeight) continue;
        int dxMax = static_cast<int>(std::sqrt(static_cast<float>(r2 - dy * dy)));
        int x0    = std::max(0, cx - dxMax);
        int x1    = std::min(kScreenWidth - 1, cx + dxMax);
        uint16_t* row = fb + y * kScreenWidth;

        for (int x = x0; x <= x1; ++x) {
            int dx   = x - cx;
            float d  = std::sqrt(static_cast<float>(dx * dx + dy * dy)) * invR;
            float f  = (1.0f - d);
            float f2 = f * f * glowGain;
            Rgb888 c = ThemeEngine::scale(ThemeEngine::lerp(outer, inner, f * f), f2);
            row[x]   = ThemeEngine::addRgb565(row[x], ThemeEngine::toRgb565(c));
        }
    }
}

void AvatarRenderer::drawArc(uint16_t* fb, int cx, int cy, int r, float startRad, float endRad, uint16_t color,
                             int thickness)
{
    if (r <= 1) return;
    int steps = std::max(12, static_cast<int>(std::fabs(endRad - startRad) * r * 0.7f));
    float dt  = (endRad - startRad) / static_cast<float>(steps);
    for (int i = 0; i <= steps; ++i) {
        float a = startRad + dt * i;
        float c = fastCos(a);
        float s = fastSin(a);
        for (int t = 0; t < thickness; ++t) {
            int x = cx + static_cast<int>((r + t) * c);
            int y = cy + static_cast<int>((r + t) * s);
            putPixel(fb, x, y, color, true);
        }
    }
}

void AvatarRenderer::drawTiltedRing(uint16_t* fb, int cx, int cy, float rx, float ry, float rotRad, float dashPhase,
                                    bool dashed, uint16_t color)
{
    constexpr int kSteps = 72;
    float cosR           = fastCos(rotRad);
    float sinR           = fastSin(rotRad);
    int prevX            = 0;
    int prevY            = 0;
    bool hasPrev         = false;

    for (int i = 0; i <= kSteps; ++i) {
        float a  = (static_cast<float>(i) / kSteps) * kTwoPi + dashPhase;
        float lx = rx * fastCos(a);
        float ly = ry * fastSin(a);
        int x    = cx + static_cast<int>(lx * cosR - ly * sinR);
        int y    = cy + static_cast<int>(lx * sinR + ly * cosR);

        bool drawSeg = !dashed || ((i / 3) % 2 == 0);
        if (hasPrev && drawSeg) {
            drawLine(fb, prevX, prevY, x, y, color, true);
        }
        prevX   = x;
        prevY   = y;
        hasPrev = true;
    }
}

void AvatarRenderer::drawHudOverlay(uint16_t* fb, const ThemePalette& pal, const RenderContext& ctx)
{
    uint16_t dimCol = ThemeEngine::toRgb565(ThemeEngine::scale(pal.primary, 0.35f));
    uint16_t hiCol  = ThemeEngine::toRgb565(ThemeEngine::scale(pal.accent, 0.85f));

    // Futuristic HUD corner brackets
    constexpr int m = 10;
    constexpr int L = 14;
    // Top-left
    drawLine(fb, m, m, m + L, m, dimCol);
    drawLine(fb, m, m, m, m + L, dimCol);
    // Top-right
    drawLine(fb, kScreenWidth - m - L, m, kScreenWidth - m, m, dimCol);
    drawLine(fb, kScreenWidth - m, m, kScreenWidth - m, m + L, dimCol);
    // Bottom-left
    drawLine(fb, m, kScreenHeight - m, m + L, kScreenHeight - m, dimCol);
    drawLine(fb, m, kScreenHeight - m - L, m, kScreenHeight - m, dimCol);
    // Bottom-right
    drawLine(fb, kScreenWidth - m - L, kScreenHeight - m, kScreenWidth - m, kScreenHeight - m, dimCol);
    drawLine(fb, kScreenWidth - m, kScreenHeight - m - L, kScreenWidth - m, kScreenHeight - m, dimCol);

    // Wi-Fi signal bars (top-left inside bracket)
    int bars = 0;
    if (ctx.wifiConnected) {
        if (ctx.wifiRssi >= -60) bars = 3;
        else if (ctx.wifiRssi >= -75) bars = 2;
        else bars = 1;
    }
    for (int i = 0; i < 3; ++i) {
        int bx = 20 + i * 5;
        int bh = 4 + i * 3;
        int by = 22 - bh;
        uint16_t c = (i < bars) ? hiCol : ThemeEngine::toRgb565(30, 45, 60);
        drawLine(fb, bx, by, bx, 22, c, false);
        drawLine(fb, bx + 1, by, bx + 1, 22, c, false);
    }

    // Battery bar (top-right inside bracket)
    int batX = kScreenWidth - 42;
    int batY = 14;
    drawLine(fb, batX, batY, batX + 20, batY, dimCol, false);
    drawLine(fb, batX, batY + 8, batX + 20, batY + 8, dimCol, false);
    drawLine(fb, batX, batY, batX, batY + 8, dimCol, false);
    drawLine(fb, batX + 20, batY, batX + 20, batY + 8, dimCol, false);
    drawLine(fb, batX + 21, batY + 2, batX + 21, batY + 6, dimCol, false);

    int fillW = std::clamp(static_cast<int>(ctx.batteryPct) * 18 / 100, 0, 18);
    uint16_t batCol = ctx.charging ? ThemeEngine::toRgb565(40, 245, 130)
                                   : (ctx.batteryPct <= 20 ? ThemeEngine::toRgb565(255, 90, 20) : hiCol);
    for (int y = batY + 2; y <= batY + 6; ++y) {
        if (fillW > 0) drawLine(fb, batX + 1, y, batX + fillW, y, batCol, false);
    }

    // Mic active dot (bottom-left)
    if (ctx.micActive || ctx.state == JarvisState::Listening) {
        fillCircle(fb, 24, kScreenHeight - 20, 3, ThemeEngine::toRgb565(0, 255, 230), true);
    }

    // Updating progress bar (bottom center)
    if (ctx.state == JarvisState::Updating) {
        int barW = 140;
        int bx   = (kScreenWidth - barW) / 2;
        int by   = kScreenHeight - 22;
        drawLine(fb, bx, by, bx + barW, by, dimCol, false);
        drawLine(fb, bx, by + 5, bx + barW, by + 5, dimCol, false);
        int pw = static_cast<int>(std::clamp(ctx.updateProgress, 0.0f, 1.0f) * barW);
        for (int y = by + 1; y < by + 5; ++y) {
            if (pw > 0) drawLine(fb, bx, y, bx + pw, y, hiCol, false);
        }
    }
}

void AvatarRenderer::renderJarvisOrb(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                     const RenderContext& ctx)
{
    const int cx = kScreenWidth / 2;
    const int cy = kScreenHeight / 2;

    float speedMult = (cfg.animSpeed / 100.0f);
    if (ctx.state == JarvisState::Thinking) speedMult *= 2.4f;
    else if (ctx.state == JarvisState::Speaking) speedMult *= 1.55f;
    else if (ctx.state == JarvisState::Listening) speedMult *= 1.35f;
    else if (ctx.state == JarvisState::Sleeping || ctx.state == JarvisState::Offline) speedMult *= 0.4f;

    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);
    float scale      = (cfg.orbScale / 100.0f);
    if (ctx.state == JarvisState::Sleeping) scale *= 0.52f;
    else if (ctx.state == JarvisState::Booting) scale *= std::clamp(ctx.bootProgress, 0.15f, 1.0f);
    else if (ctx.state == JarvisState::Success) scale *= (1.0f + 0.12f * fastSin(ctx.timeSec * 5.0f));

    float pulse   = 1.0f + 0.05f * fastSin(ctx.timeSec * 2.4f * speedMult) + audioBoost * 0.32f;
    float baseR   = 56.0f * scale * pulse;
    float glowG   = (cfg.glowIntensity / 100.0f) * (0.85f + audioBoost * 0.65f);

    // 1. Volumetric holographic core glow
    drawGlowCore(fb, cx, cy, static_cast<int>(baseR * 0.78f), pal.core, pal.primary, glowG);

    // 2. Simulated 3D latitude/longitude wireframe sphere
    uint16_t wireCol = ThemeEngine::toRgb565(ThemeEngine::scale(pal.primary, 0.45f + audioBoost * 0.35f));
    for (int i = 0; i < 3; ++i) {
        float tilt = 0.28f + 0.24f * i;
        float rot  = ctx.timeSec * (0.45f + i * 0.22f) * speedMult * (i % 2 == 0 ? 1.0f : -1.0f);
        drawTiltedRing(fb, cx, cy, baseR * 0.76f, baseR * 0.76f * tilt, rot, ctx.timeSec * 0.7f, false, wireCol);
    }

    // 3. Concentric holographic outer rings & segmented arcs
    uint16_t ringPrimary = ThemeEngine::toRgb565(pal.primary);
    uint16_t ringAccent  = ThemeEngine::toRgb565(pal.accent);
    uint16_t ringSec     = ThemeEngine::toRgb565(pal.secondary);

    drawCircle(fb, cx, cy, static_cast<int>(baseR * 0.92f), ringSec);
    drawArc(fb, cx, cy, static_cast<int>(baseR * 1.08f), ctx.timeSec * 1.1f * speedMult,
            ctx.timeSec * 1.1f * speedMult + 2.2f, ringPrimary, 2);
    drawArc(fb, cx, cy, static_cast<int>(baseR * 1.08f), ctx.timeSec * 1.1f * speedMult + kPi,
            ctx.timeSec * 1.1f * speedMult + kPi + 1.8f, ringAccent, 2);

    drawArc(fb, cx, cy, static_cast<int>(baseR * 1.24f), -ctx.timeSec * 0.85f * speedMult,
            -ctx.timeSec * 0.85f * speedMult + 1.4f, ringPrimary, 1);
    drawArc(fb, cx, cy, static_cast<int>(baseR * 1.24f), -ctx.timeSec * 0.85f * speedMult + 2.4f,
            -ctx.timeSec * 0.85f * speedMult + 3.9f, ringSec, 1);
    drawArc(fb, cx, cy, static_cast<int>(baseR * 1.24f), -ctx.timeSec * 0.85f * speedMult + 4.7f,
            -ctx.timeSec * 0.85f * speedMult + 5.6f, ringAccent, 1);

    // 4. Audio-reactive energy waves
    if (audioBoost > 0.04f || ctx.state == JarvisState::Listening || ctx.state == JarvisState::Speaking) {
        float wavePhase = std::fmod(ctx.timeSec * (1.4f + audioBoost * 2.0f), 1.0f);
        int waveR       = static_cast<int>(baseR * (0.95f + wavePhase * 0.72f));
        float fade      = (1.0f - wavePhase) * std::clamp(0.35f + audioBoost * 0.9f, 0.0f, 1.0f);
        drawCircle(fb, cx, cy, waveR, ThemeEngine::toRgb565(ThemeEngine::scale(pal.accent, fade)));

        // Radial audio spectrum ticks around outer ring
        for (size_t b = 0; b < kAudioBandCount; ++b) {
            float bandVal = ctx.audio.bands[b] * (cfg.audioReactivity / 100.0f);
            float a       = (static_cast<float>(b) / kAudioBandCount) * kTwoPi + ctx.timeSec * 0.5f;
            float r0      = baseR * 1.12f;
            float r1      = r0 + 5.0f + bandVal * 26.0f;
            drawLine(fb, cx + static_cast<int>(r0 * fastCos(a)), cy + static_cast<int>(r0 * fastSin(a)),
                     cx + static_cast<int>(r1 * fastCos(a)), cy + static_cast<int>(r1 * fastSin(a)), ringAccent);
        }
    }

    // 5. Luminous orbital particles
    int pCount = std::clamp<int>(cfg.particleCount, 16, kMaxParticles);
    if (ctx.state == JarvisState::Sleeping) pCount = std::min(pCount, 18);
    uint16_t pCol1 = ThemeEngine::toRgb565(pal.accent);
    uint16_t pCol2 = ThemeEngine::toRgb565(pal.primary);

    for (int i = 0; i < pCount; ++i) {
        const auto& p = _particles[i];
        float a       = p.angle + ctx.timeSec * p.speed * speedMult;
        float rMod    = (p.radius * scale) * (1.0f + audioBoost * 0.25f * fastSin(ctx.timeSec * 6.0f + p.phase));
        if (ctx.state == JarvisState::Charging) {
            // Particles flow inward toward core
            float flow = 1.0f - std::fmod(ctx.timeSec * 0.6f + p.phase / kTwoPi, 1.0f);
            rMod       = 22.0f + flow * 76.0f * scale;
        }
        int px = cx + static_cast<int>(rMod * fastCos(a));
        int py = cy + static_cast<int>(rMod * fastSin(a) * p.tilt);
        uint16_t c = (i % 3 == 0) ? pCol1 : pCol2;
        putPixel(fb, px, py, c, true);
        if (p.size > 1) {
            putPixel(fb, px + 1, py, c, true);
            putPixel(fb, px, py + 1, c, true);
        }
    }
}

void AvatarRenderer::renderJarvisReactor(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                         const RenderContext& ctx)
{
    const int cx     = kScreenWidth / 2;
    const int cy     = kScreenHeight / 2;
    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);
    float scale      = cfg.orbScale / 100.0f;
    float speed      = (cfg.animSpeed / 100.0f) * (ctx.state == JarvisState::Thinking ? 2.2f : 1.0f);

    int outerR = static_cast<int>(82 * scale);
    int midR   = static_cast<int>(54 * scale);
    int coreR  = static_cast<int>((26 + audioBoost * 12) * scale);

    drawGlowCore(fb, cx, cy, coreR + 12, pal.core, pal.primary, (cfg.glowIntensity / 100.0f));
    drawCircle(fb, cx, cy, outerR, ThemeEngine::toRgb565(pal.primary));
    drawCircle(fb, cx, cy, outerR - 4, ThemeEngine::toRgb565(pal.secondary));
    drawCircle(fb, cx, cy, midR, ThemeEngine::toRgb565(pal.accent));

    // 10 Arc Reactor coil segments
    constexpr int kCoils = 10;
    float rot            = ctx.timeSec * 0.6f * speed;
    uint16_t coilCol     = ThemeEngine::toRgb565(pal.accent);
    for (int i = 0; i < kCoils; ++i) {
        float a0 = rot + (static_cast<float>(i) / kCoils) * kTwoPi;
        float a1 = a0 + 0.34f;
        drawArc(fb, cx, cy, midR + 10, a0, a1, coilCol, 6);
        int x0 = cx + static_cast<int>((midR + 4) * fastCos(a0));
        int y0 = cy + static_cast<int>((midR + 4) * fastSin(a0));
        int x1 = cx + static_cast<int>((outerR - 6) * fastCos(a0));
        int y1 = cy + static_cast<int>((outerR - 6) * fastSin(a0));
        drawLine(fb, x0, y0, x1, y1, ThemeEngine::toRgb565(pal.primary));
    }
}

void AvatarRenderer::renderNeuralNetwork(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                         const RenderContext& ctx)
{
    float speed      = (cfg.animSpeed / 100.0f) * (ctx.state == JarvisState::Thinking ? 2.0f : 1.0f);
    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);

    for (auto& n : _nodes) {
        n.x += n.vx * ctx.dtSec * speed * (1.0f + audioBoost);
        n.y += n.vy * ctx.dtSec * speed * (1.0f + audioBoost);
        if (n.x < 34 || n.x > kScreenWidth - 34) n.vx = -n.vx;
        if (n.y < 30 || n.y > kScreenHeight - 30) n.vy = -n.vy;
    }

    uint16_t edgeCol = ThemeEngine::toRgb565(ThemeEngine::scale(pal.secondary, 0.9f + audioBoost));
    uint16_t pulseCol = ThemeEngine::toRgb565(pal.accent);
    uint16_t nodeCol  = ThemeEngine::toRgb565(pal.primary);

    for (int i = 0; i < kNeuralNodes; ++i) {
        for (int j = i + 1; j < kNeuralNodes; ++j) {
            float dx = _nodes[i].x - _nodes[j].x;
            float dy = _nodes[i].y - _nodes[j].y;
            float d2 = dx * dx + dy * dy;
            if (d2 < 68.0f * 68.0f) {
                drawLine(fb, static_cast<int>(_nodes[i].x), static_cast<int>(_nodes[i].y), static_cast<int>(_nodes[j].x),
                         static_cast<int>(_nodes[j].y), edgeCol);
                if (((i + j) % 5 == 0) && (ctx.state == JarvisState::Thinking || audioBoost > 0.1f)) {
                    float t = std::fmod(ctx.timeSec * 1.6f + _nodes[i].phase, 1.0f);
                    int px  = static_cast<int>(_nodes[i].x + (_nodes[j].x - _nodes[i].x) * t);
                    int py  = static_cast<int>(_nodes[i].y + (_nodes[j].y - _nodes[i].y) * t);
                    fillCircle(fb, px, py, 2, pulseCol, true);
                }
            }
        }
    }

    for (int i = 0; i < kNeuralNodes; ++i) {
        int r = 3 + static_cast<int>(audioBoost * 3.0f + 1.2f * fastSin(ctx.timeSec * 3.0f + _nodes[i].phase));
        fillCircle(fb, static_cast<int>(_nodes[i].x), static_cast<int>(_nodes[i].y), std::max(2, r), nodeCol, true);
    }
}

void AvatarRenderer::renderSmileyAi(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                    const RenderContext& ctx)
{
    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);
    uint16_t eyeCol  = ThemeEngine::toRgb565(pal.primary);
    uint16_t glowCol = ThemeEngine::toRgb565(pal.accent);

    int eyeY = 96;
    int lx   = 106;
    int rx   = 214;

    bool blink = (std::fmod(ctx.timeSec, 4.2f) > 4.02f) || (ctx.state == JarvisState::Sleeping);
    if (blink) {
        drawLine(fb, lx - 18, eyeY, lx + 18, eyeY, eyeCol);
        drawLine(fb, rx - 18, eyeY, rx + 18, eyeY, eyeCol);
    } else {
        drawGlowCore(fb, lx, eyeY, 22, pal.core, pal.primary, 0.9f);
        drawGlowCore(fb, rx, eyeY, 22, pal.core, pal.primary, 0.9f);
        drawCircle(fb, lx, eyeY, 22, glowCol);
        drawCircle(fb, rx, eyeY, 22, glowCol);
    }

    // Expressive audio-reactive mouth
    int mouthY = 166;
    int mouthW = 54 + static_cast<int>(audioBoost * 24.0f);
    int openH  = static_cast<int>(audioBoost * 24.0f);
    if (openH > 4) {
        drawTiltedRing(fb, kScreenWidth / 2, mouthY, static_cast<float>(mouthW / 2), static_cast<float>(openH), 0.0f,
                       0.0f, false, glowCol);
    } else {
        drawArc(fb, kScreenWidth / 2, mouthY - 18, 34, 0.35f, kPi - 0.35f, eyeCol, 3);
    }
}

void AvatarRenderer::renderCyberEye(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                    const RenderContext& ctx)
{
    const int cx     = kScreenWidth / 2;
    const int cy     = kScreenHeight / 2;
    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);
    float speed      = cfg.animSpeed / 100.0f;

    int lookX = static_cast<int>(fastSin(ctx.timeSec * 0.9f) * 14.0f);
    int lookY = static_cast<int>(fastCos(ctx.timeSec * 0.6f) * 8.0f);

    drawCircle(fb, cx, cy, 86, ThemeEngine::toRgb565(pal.secondary));
    drawArc(fb, cx, cy, 78, ctx.timeSec * speed, ctx.timeSec * speed + 2.4f, ThemeEngine::toRgb565(pal.primary), 2);
    drawArc(fb, cx, cy, 78, ctx.timeSec * speed + kPi, ctx.timeSec * speed + kPi + 2.1f,
            ThemeEngine::toRgb565(pal.accent), 2);

    int irisX = cx + lookX;
    int irisY = cy + lookY;
    int irisR = 42 + static_cast<int>(audioBoost * 10.0f);
    drawGlowCore(fb, irisX, irisY, irisR, pal.core, pal.primary, 1.0f);
    fillCircle(fb, irisX, irisY, std::max(8, 16 - static_cast<int>(audioBoost * 6.0f)), 0x0000, false);
    drawCircle(fb, irisX, irisY, irisR, ThemeEngine::toRgb565(pal.accent));

    // Optical targeting crosshairs
    uint16_t crossCol = ThemeEngine::toRgb565(ThemeEngine::scale(pal.primary, 0.55f));
    drawLine(fb, irisX - 58, irisY, irisX - 24, irisY, crossCol);
    drawLine(fb, irisX + 24, irisY, irisX + 58, irisY, crossCol);
    drawLine(fb, irisX, irisY - 58, irisX, irisY - 24, crossCol);
    drawLine(fb, irisX, irisY + 24, irisX, irisY + 58, crossCol);
}

void AvatarRenderer::renderAudioSpectrum(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                         const RenderContext& ctx)
{
    const int cy     = kScreenHeight / 2;
    constexpr int kN = 24;
    int barW         = 8;
    int gap          = 3;
    int totalW       = kN * (barW + gap);
    int startX       = (kScreenWidth - totalW) / 2;
    float react      = cfg.audioReactivity / 100.0f;

    uint16_t cLow  = ThemeEngine::toRgb565(pal.secondary);
    uint16_t cMid  = ThemeEngine::toRgb565(pal.primary);
    uint16_t cHigh = ThemeEngine::toRgb565(pal.accent);

    for (int i = 0; i < kN; ++i) {
        size_t bandIdx = (i * kAudioBandCount) / kN;
        float base     = ctx.audio.bands[bandIdx] * react;
        float idleWave = 0.12f + 0.08f * fastSin(ctx.timeSec * 3.5f + i * 0.45f);
        float amp      = std::clamp(std::max(base, idleWave), 0.05f, 1.0f);
        int h          = static_cast<int>(amp * 84.0f);
        int x0         = startX + i * (barW + gap);

        for (int y = cy - h; y <= cy + h; ++y) {
            int dy     = std::abs(y - cy);
            uint16_t c = (dy > 55) ? cHigh : ((dy > 25) ? cMid : cLow);
            for (int x = x0; x < x0 + barW; ++x) {
                putPixel(fb, x, y, c, true);
            }
        }
    }
}

void AvatarRenderer::renderHalInterface(uint16_t* fb, const JarvisConfig& cfg, const ThemePalette& pal,
                                        const RenderContext& ctx)
{
    const int cx     = kScreenWidth / 2;
    const int cy     = kScreenHeight / 2;
    float audioBoost = ctx.audio.envelope * (cfg.audioReactivity / 100.0f);

    // Classic minimalist crimson HAL core (tinted slightly by state if error/success)
    Rgb888 halOuter = (ctx.state == JarvisState::Success) ? pal.primary : Rgb888{210, 16, 16};
    Rgb888 halInner = {255, 210, 120};

    drawCircle(fb, cx, cy, 88, ThemeEngine::toRgb565(120, 125, 135), false);
    drawCircle(fb, cx, cy, 85, ThemeEngine::toRgb565(60, 65, 72), false);
    drawCircle(fb, cx, cy, 74, ThemeEngine::toRgb565(160, 20, 20), true);

    int coreR = static_cast<int>(44 + audioBoost * 18.0f + 4.0f * fastSin(ctx.timeSec * 2.5f));
    drawGlowCore(fb, cx, cy, coreR, halInner, halOuter, 1.25f);
    fillCircle(fb, cx, cy, static_cast<int>(9 + audioBoost * 5.0f), ThemeEngine::toRgb565(255, 240, 180), true);

    // Subtle glass reflection arc
    drawArc(fb, cx, cy, 62, -2.35f, -1.45f, ThemeEngine::toRgb565(190, 200, 210), 2);
}

void AvatarRenderer::render(uint16_t* fb, const JarvisConfig& cfg, const RenderContext& ctx)
{
    if (!fb) return;

    ThemePalette target = ThemeEngine::resolveEffectivePalette(cfg, ctx.state, ctx.timeSec);
    if (!_palette_init) {
        _smooth_palette = target;
        _palette_init   = true;
    } else {
        float lerpT               = std::clamp(ctx.dtSec * 6.0f, 0.02f, 1.0f);
        _smooth_palette.primary   = ThemeEngine::lerp(_smooth_palette.primary, target.primary, lerpT);
        _smooth_palette.secondary = ThemeEngine::lerp(_smooth_palette.secondary, target.secondary, lerpT);
        _smooth_palette.accent    = ThemeEngine::lerp(_smooth_palette.accent, target.accent, lerpT);
        _smooth_palette.core      = ThemeEngine::lerp(_smooth_palette.core, target.core, lerpT);
    }

    clearFb(fb, ThemeEngine::toRgb565(_smooth_palette.background));

    switch (cfg.avatar) {
        case AvatarId::JarvisOrb:
        case AvatarId::OriginalStackChan:
            renderJarvisOrb(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::JarvisReactor:
            renderJarvisReactor(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::AiNeuralNetwork:
            renderNeuralNetwork(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::SmileyAi:
            renderSmileyAi(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::CyberEye:
            renderCyberEye(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::AudioSpectrum:
            renderAudioSpectrum(fb, cfg, _smooth_palette, ctx);
            break;
        case AvatarId::HalInterface:
            renderHalInterface(fb, cfg, _smooth_palette, ctx);
            break;
        default:
            renderJarvisOrb(fb, cfg, _smooth_palette, ctx);
            break;
    }

    drawHudOverlay(fb, _smooth_palette, ctx);
}

}  // namespace jarvis

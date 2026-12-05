/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "jarvis_types.h"
#include <cstdint>

namespace jarvis {

struct ThemePalette {
    Rgb888 primary;
    Rgb888 secondary;
    Rgb888 accent;
    Rgb888 core;
    Rgb888 background;
};

class ThemeEngine {
public:
    static ThemePalette getThemePalette(ThemeId theme, float timeSec = 0.0f);
    static ThemePalette resolveEffectivePalette(const JarvisConfig& cfg, JarvisState state, float timeSec);

    static inline uint16_t toRgb565(uint8_t r, uint8_t g, uint8_t b)
    {
        return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
    }

    static inline uint16_t toRgb565(const Rgb888& c) { return toRgb565(c.r, c.g, c.b); }

    static inline Rgb888 fromHex(uint32_t hex)
    {
        return Rgb888{static_cast<uint8_t>((hex >> 16) & 0xFF), static_cast<uint8_t>((hex >> 8) & 0xFF),
                      static_cast<uint8_t>(hex & 0xFF)};
    }

    static Rgb888 lerp(const Rgb888& a, const Rgb888& b, float t);
    static Rgb888 scale(const Rgb888& c, float factor);
    static Rgb888 hsvToRgb(float hDeg, float s, float v);

    // Additive RGB565 blend for neon/holographic glow
    static uint16_t addRgb565(uint16_t dst, uint16_t src);
};

}  // namespace jarvis

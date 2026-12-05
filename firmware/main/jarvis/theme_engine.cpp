/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "theme_engine.h"
#include <algorithm>
#include <cmath>

namespace jarvis {

Rgb888 ThemeEngine::lerp(const Rgb888& a, const Rgb888& b, float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return Rgb888{
        static_cast<uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t),
    };
}

Rgb888 ThemeEngine::scale(const Rgb888& c, float factor)
{
    factor = std::clamp(factor, 0.0f, 2.0f);
    return Rgb888{
        static_cast<uint8_t>(std::min(255.0f, c.r * factor)),
        static_cast<uint8_t>(std::min(255.0f, c.g * factor)),
        static_cast<uint8_t>(std::min(255.0f, c.b * factor)),
    };
}

Rgb888 ThemeEngine::hsvToRgb(float hDeg, float s, float v)
{
    float h = std::fmod(hDeg, 360.0f);
    if (h < 0.0f) h += 360.0f;
    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60)       { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else              { r = c; g = 0; b = x; }
    return Rgb888{
        static_cast<uint8_t>((r + m) * 255.0f),
        static_cast<uint8_t>((g + m) * 255.0f),
        static_cast<uint8_t>((b + m) * 255.0f),
    };
}

uint16_t ThemeEngine::addRgb565(uint16_t dst, uint16_t src)
{
    uint32_t r = ((dst >> 11) & 0x1F) + ((src >> 11) & 0x1F);
    uint32_t g = ((dst >> 5) & 0x3F) + ((src >> 5) & 0x3F);
    uint32_t b = (dst & 0x1F) + (src & 0x1F);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

ThemePalette ThemeEngine::getThemePalette(ThemeId theme, float timeSec)
{
    switch (theme) {
        case ThemeId::JarvisBlue:
            return {{0, 212, 255}, {0, 74, 173}, {120, 240, 255}, {235, 250, 255}, {0, 0, 0}};
        case ThemeId::ArcReactor:
            return {{80, 235, 255}, {15, 110, 210}, {210, 250, 255}, {255, 255, 255}, {0, 0, 0}};
        case ThemeId::Cyberpunk:
            return {{255, 0, 170}, {0, 225, 255}, {255, 230, 0}, {255, 220, 255}, {0, 0, 0}};
        case ThemeId::MatrixGreen:
            return {{0, 255, 102}, {0, 100, 40}, {140, 255, 180}, {225, 255, 235}, {0, 0, 0}};
        case ThemeId::UltronRed:
            return {{255, 36, 48}, {130, 10, 20}, {255, 140, 60}, {255, 225, 220}, {0, 0, 0}};
        case ThemeId::PurpleAi:
            return {{185, 80, 255}, {75, 20, 165}, {230, 160, 255}, {245, 230, 255}, {0, 0, 0}};
        case ThemeId::GoldenAi:
            return {{255, 196, 36}, {150, 90, 10}, {255, 235, 140}, {255, 250, 220}, {0, 0, 0}};
        case ThemeId::WhiteHologram:
            return {{230, 240, 255}, {100, 125, 160}, {255, 255, 255}, {255, 255, 255}, {0, 0, 0}};
        case ThemeId::AmoledBlack:
            return {{0, 160, 220}, {0, 45, 80}, {80, 200, 255}, {180, 235, 255}, {0, 0, 0}};
        case ThemeId::RainbowDynamic: {
            float hue = std::fmod(timeSec * 45.0f, 360.0f);
            return {hsvToRgb(hue, 0.92f, 1.0f), hsvToRgb(hue + 60.0f, 0.85f, 0.55f),
                    hsvToRgb(hue + 140.0f, 0.75f, 1.0f), {245, 250, 255}, {0, 0, 0}};
        }
        default:
            return {{0, 212, 255}, {0, 74, 173}, {120, 240, 255}, {235, 250, 255}, {0, 0, 0}};
    }
}

ThemePalette ThemeEngine::resolveEffectivePalette(const JarvisConfig& cfg, JarvisState state, float timeSec)
{
    ThemePalette base = getThemePalette(cfg.theme, timeSec);
    if (cfg.useCustomColors) {
        base.primary   = fromHex(cfg.customPrimary);
        base.secondary = fromHex(cfg.customSecondary);
        base.accent    = lerp(base.primary, {255, 255, 255}, 0.45f);
    }

    switch (state) {
        case JarvisState::Booting:
            return {{40, 190, 255}, {10, 60, 150}, {220, 245, 255}, {255, 255, 255}, {0, 0, 0}};
        case JarvisState::Idle:
            return base;
        case JarvisState::Listening:
            return {{0, 255, 240}, {0, 110, 145}, {175, 255, 255}, {240, 255, 255}, {0, 0, 0}};
        case JarvisState::Thinking:
            return {{175, 70, 255}, {75, 20, 160}, {230, 165, 255}, {250, 235, 255}, {0, 0, 0}};
        case JarvisState::Speaking:
            return {lerp(base.primary, {60, 230, 255}, 0.5f), base.secondary, {210, 250, 255}, {255, 255, 255}, {0, 0, 0}};
        case JarvisState::Success:
            return {{0, 240, 120}, {0, 110, 55}, {160, 255, 200}, {235, 255, 240}, {0, 0, 0}};
        case JarvisState::Error:
            return {{255, 40, 50}, {130, 12, 18}, {255, 145, 110}, {255, 225, 220}, {0, 0, 0}};
        case JarvisState::Offline:
            return {{255, 175, 25}, {120, 70, 10}, {255, 220, 120}, {255, 245, 210}, {0, 0, 0}};
        case JarvisState::Sleeping:
            return {{15, 70, 145}, {5, 22, 60}, {40, 105, 180}, {90, 150, 220}, {0, 0, 0}};
        case JarvisState::Updating:
            return {{200, 235, 255}, {0, 120, 230}, {255, 255, 255}, {255, 255, 255}, {0, 0, 0}};
        case JarvisState::LowBattery:
            return {{255, 115, 20}, {120, 42, 5}, {255, 185, 95}, {255, 235, 200}, {0, 0, 0}};
        case JarvisState::Charging:
            return {{40, 245, 130}, {10, 115, 55}, {170, 255, 205}, {235, 255, 245}, {0, 0, 0}};
        case JarvisState::Music: {
            float hue = std::fmod(timeSec * 90.0f, 360.0f);
            return {hsvToRgb(hue, 0.95f, 1.0f), hsvToRgb(hue + 80.0f, 0.85f, 0.55f),
                    hsvToRgb(hue + 170.0f, 0.8f, 1.0f), {250, 250, 255}, {0, 0, 0}};
        }
        default:
            return base;
    }
}

}  // namespace jarvis

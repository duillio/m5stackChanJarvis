/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include <jarvis/audio_visualizer.h>
#include <jarvis/avatar_renderer.h>
#include <jarvis/jarvis_types.h>
#include <jarvis/theme_engine.h>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace jarvis;

static void testStatesAndEnums()
{
    assert(static_cast<int>(JarvisState::Count) == 13);
    assert(static_cast<int>(AvatarId::Count) == 8);
    assert(static_cast<int>(ThemeId::Count) == 10);
    assert(targetFpsForProfile(PerfProfile::Eco, false) == 15);
    assert(targetFpsForProfile(PerfProfile::Balanced, false) == 25);
    assert(targetFpsForProfile(PerfProfile::Performance, false) == 30);
    assert(targetFpsForProfile(PerfProfile::Adaptive, true) == 30);
    assert(targetFpsForProfile(PerfProfile::Adaptive, false) == 18);
}

static void testThemeEngine()
{
    JarvisConfig cfg;
    for (int t = 0; t < static_cast<int>(ThemeId::Count); ++t) {
        auto pal = ThemeEngine::getThemePalette(static_cast<ThemeId>(t), 1.5f);
        assert(pal.background.r == 0 && pal.background.g == 0 && pal.background.b == 0);
        uint16_t rgb565 = ThemeEngine::toRgb565(pal.primary);
        assert(rgb565 != 0);
    }

    // Error state must resolve to strong red channel
    auto errPal = ThemeEngine::resolveEffectivePalette(cfg, JarvisState::Error, 0.0f);
    assert(errPal.primary.r > 200 && errPal.primary.g < 80);

    // Listening state must resolve to cyan
    auto lstPal = ThemeEngine::resolveEffectivePalette(cfg, JarvisState::Listening, 0.0f);
    assert(lstPal.primary.g > 200 && lstPal.primary.b > 200);
}

static void testAudioVisualizer()
{
    auto& av = AudioVisualizer::instance();
    std::vector<int16_t> sine(256);
    for (size_t i = 0; i < sine.size(); ++i) {
        sine[i] = static_cast<int16_t>(16000.0 * std::sin(i * 0.25));
    }
    av.feedOutputSamples(sine.data(), sine.size());
    av.tick(0.033f, false, 0.5f, true);
    auto m = av.getMetrics();
    assert(m.rms > 0.3f);
    assert(m.envelope > 0.1f);
    assert(m.voiceActive);
}

static void testAvatarRendererAllModes()
{
    AvatarRenderer renderer;
    std::vector<uint16_t> fb(kScreenWidth * kScreenHeight, 0);
    JarvisConfig cfg;
    RenderContext ctx;
    ctx.timeSec       = 2.25f;
    ctx.dtSec         = 0.033f;
    ctx.wifiConnected = true;
    ctx.batteryPct    = 88;
    ctx.audio.envelope = 0.55f;
    for (auto& b : ctx.audio.bands) b = 0.5f;

    for (int a = 0; a < static_cast<int>(AvatarId::Count); ++a) {
        cfg.avatar = static_cast<AvatarId>(a);
        ctx.state  = static_cast<JarvisState>(a % static_cast<int>(JarvisState::Count));
        renderer.render(fb.data(), cfg, ctx);

        size_t nonBlack = 0;
        for (uint16_t px : fb) {
            if (px != 0) ++nonBlack;
        }
        assert(nonBlack > 200);
    }
}

int main()
{
    testStatesAndEnums();
    testThemeEngine();
    testAudioVisualizer();
    testAvatarRendererAllModes();
    std::cout << "All JARVIS engine host tests passed!\n";
    return 0;
}

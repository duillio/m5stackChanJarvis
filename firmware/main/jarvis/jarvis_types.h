/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>
#include <string>

namespace jarvis {

constexpr const char* FIRMWARE_NAME    = "m5stackChanJarvis";
constexpr const char* FIRMWARE_EDITION = "JARVIS AI Edition";
constexpr const char* JARVIS_VERSION   = "0.9.0-rc.1";
constexpr const char* UPSTREAM_COMMIT  = "28b9f0c";

enum class JarvisState : uint8_t {
    Booting = 0,
    Idle,
    Listening,
    Thinking,
    Speaking,
    Success,
    Error,
    Offline,
    Sleeping,
    Updating,
    LowBattery,
    Charging,
    Music,
    Count
};

enum class AvatarId : uint8_t {
    OriginalStackChan = 0,
    JarvisOrb,
    JarvisReactor,
    AiNeuralNetwork,
    SmileyAi,
    CyberEye,
    AudioSpectrum,
    HalInterface,
    Count
};

enum class ThemeId : uint8_t {
    JarvisBlue = 0,
    ArcReactor,
    Cyberpunk,
    MatrixGreen,
    UltronRed,
    PurpleAi,
    GoldenAi,
    WhiteHologram,
    AmoledBlack,
    RainbowDynamic,
    Count
};

enum class PerfProfile : uint8_t {
    Eco = 0,      // ~15 FPS
    Balanced,     // ~25 FPS
    Performance,  // ~30 FPS
    Adaptive,     // Dynamic based on activity/battery
    Count
};

enum class DisplayMode : uint8_t {
    Avatar = 0,
    SmartDisplay,
    Diagnostics,
    Count
};

enum class AiProviderType : uint8_t {
    XiaozhiNative = 0,
    OpenAI,
    GoogleGemini,
    AnthropicClaude,
    Ollama,
    OpenAICompatible,
    CustomBackend,
    Count
};

struct Rgb888 {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct JarvisConfig {
    AvatarId avatar          = AvatarId::JarvisOrb;
    ThemeId theme            = ThemeId::JarvisBlue;
    PerfProfile perfProfile  = PerfProfile::Balanced;
    DisplayMode displayMode  = DisplayMode::Avatar;

    uint32_t customPrimary   = 0x00D4FF;
    uint32_t customSecondary = 0x0044AA;
    bool useCustomColors     = false;

    uint8_t brightness       = 85;   // 10..100 %
    uint8_t particleCount    = 56;   // 16..96
    uint8_t animSpeed        = 100;  // 50..200 %
    uint8_t orbScale         = 100;  // 60..130 %
    uint8_t audioReactivity  = 100;  // 0..200 %
    uint8_t glowIntensity    = 100;  // 0..150 %

    bool motionEnabled       = true;
    bool bootSequenceEnabled = true;
    bool cameraPrivacyMode   = true;  // Privacy on by default
    bool showClockOverlay    = false;

    // Power save timers (seconds)
    uint16_t idleDimSec      = 60;
    uint16_t idleLowFpsSec   = 120;
    uint16_t idleSleepSec    = 300;

    // AI Provider settings (API key stored separately in NVS and never logged)
    AiProviderType aiProvider = AiProviderType::XiaozhiNative;
    std::string aiModel       = "gpt-4o-mini";
    std::string aiEndpoint    = "";
    std::string aiLanguage    = "pt-BR";
    std::string personality   = "JARVIS";
    std::string wakeWord      = "JARVIS";
    float aiTemperature       = 0.7f;
    uint16_t aiMaxTokens      = 256;
    uint16_t aiTimeoutMs      = 15000;
};

const char* stateToString(JarvisState state);
const char* avatarToString(AvatarId id);
const char* themeToString(ThemeId id);
const char* perfProfileToString(PerfProfile p);
const char* aiProviderToString(AiProviderType p);

uint8_t targetFpsForProfile(PerfProfile p, bool isActive);

// Global config manager (NVS-backed on ESP32, in-memory on host tests)
class ConfigStore {
public:
    static ConfigStore& instance();

    void load();
    void save();
    JarvisConfig& get() { return _cfg; }
    const JarvisConfig& get() const { return _cfg; }

    void setApiKey(const std::string& key);
    std::string getApiKey() const;
    bool hasApiKey() const;

    void setAdminToken(const std::string& token);
    std::string getAdminToken() const;

private:
    ConfigStore() = default;
    JarvisConfig _cfg;
    std::string _api_key;
    std::string _admin_token = "jarvis-admin";
    bool _loaded             = false;
};

}  // namespace jarvis

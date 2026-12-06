/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "jarvis_types.h"
#include <algorithm>

#ifdef ESP_PLATFORM
#include <nvs.h>
#include <nvs_flash.h>
#include <esp_log.h>
static const char* TAG = "JarvisConfig";
#endif

namespace jarvis {

const char* stateToString(JarvisState state)
{
    switch (state) {
        case JarvisState::Booting: return "BOOTING";
        case JarvisState::Idle: return "IDLE";
        case JarvisState::Listening: return "LISTENING";
        case JarvisState::Thinking: return "THINKING";
        case JarvisState::Speaking: return "SPEAKING";
        case JarvisState::Success: return "SUCCESS";
        case JarvisState::Error: return "ERROR";
        case JarvisState::Offline: return "OFFLINE";
        case JarvisState::Sleeping: return "SLEEPING";
        case JarvisState::Updating: return "UPDATING";
        case JarvisState::LowBattery: return "LOW_BATTERY";
        case JarvisState::Charging: return "CHARGING";
        case JarvisState::Music: return "MUSIC";
        default: return "UNKNOWN";
    }
}

const char* avatarToString(AvatarId id)
{
    switch (id) {
        case AvatarId::OriginalStackChan: return "Original StackChan";
        case AvatarId::JarvisOrb: return "JARVIS Orb";
        case AvatarId::JarvisReactor: return "JARVIS Reactor";
        case AvatarId::AiNeuralNetwork: return "AI Neural Network";
        case AvatarId::SmileyAi: return "Smiley AI";
        case AvatarId::CyberEye: return "Cyber Eye";
        case AvatarId::AudioSpectrum: return "Audio Spectrum";
        case AvatarId::HalInterface: return "HAL Interface";
        default: return "JARVIS Orb";
    }
}

const char* themeToString(ThemeId id)
{
    switch (id) {
        case ThemeId::JarvisBlue: return "JARVIS Blue";
        case ThemeId::ArcReactor: return "Arc Reactor";
        case ThemeId::Cyberpunk: return "Cyberpunk";
        case ThemeId::MatrixGreen: return "Matrix Green";
        case ThemeId::UltronRed: return "Ultron Red";
        case ThemeId::PurpleAi: return "Purple AI";
        case ThemeId::GoldenAi: return "Golden AI";
        case ThemeId::WhiteHologram: return "White Hologram";
        case ThemeId::AmoledBlack: return "AMOLED Black";
        case ThemeId::RainbowDynamic: return "Rainbow Dynamic";
        default: return "JARVIS Blue";
    }
}

const char* perfProfileToString(PerfProfile p)
{
    switch (p) {
        case PerfProfile::Eco: return "Eco (15 FPS)";
        case PerfProfile::Balanced: return "Balanced (25 FPS)";
        case PerfProfile::Performance: return "Performance (30 FPS)";
        case PerfProfile::Adaptive: return "Adaptive";
        default: return "Balanced";
    }
}

const char* aiProviderToString(AiProviderType p)
{
    switch (p) {
        case AiProviderType::XiaozhiNative: return "Xiaozhi Native";
        case AiProviderType::OpenAI: return "OpenAI";
        case AiProviderType::GoogleGemini: return "Google Gemini";
        case AiProviderType::AnthropicClaude: return "Anthropic Claude";
        case AiProviderType::Ollama: return "Ollama";
        case AiProviderType::OpenAICompatible: return "OpenAI Compatible";
        case AiProviderType::CustomBackend: return "Custom FastAPI Backend";
        default: return "Xiaozhi Native";
    }
}

uint8_t targetFpsForProfile(PerfProfile p, bool isActive)
{
    switch (p) {
        case PerfProfile::Eco: return 15;
        case PerfProfile::Balanced: return 25;
        case PerfProfile::Performance: return 30;
        case PerfProfile::Adaptive: return isActive ? 30 : 18;
        default: return 25;
    }
}

ConfigStore& ConfigStore::instance()
{
    static ConfigStore store;
    return store;
}

void ConfigStore::load()
{
    if (_loaded) {
        return;
    }
    _loaded = true;
#ifdef ESP_PLATFORM
    nvs_handle_t h = 0;
    if (nvs_open("jarvis", NVS_READONLY, &h) != ESP_OK) {
        ESP_LOGI(TAG, "No saved JARVIS config in NVS, using defaults");
        return;
    }
    uint8_t u8   = 0;
    uint16_t u16 = 0;
    uint32_t u32 = 0;
    if (nvs_get_u8(h, "avatar", &u8) == ESP_OK && u8 < static_cast<uint8_t>(AvatarId::Count)) {
        _cfg.avatar = static_cast<AvatarId>(u8);
    }
    if (nvs_get_u8(h, "theme", &u8) == ESP_OK && u8 < static_cast<uint8_t>(ThemeId::Count)) {
        _cfg.theme = static_cast<ThemeId>(u8);
    }
    if (nvs_get_u8(h, "perf", &u8) == ESP_OK && u8 < static_cast<uint8_t>(PerfProfile::Count)) {
        _cfg.perfProfile = static_cast<PerfProfile>(u8);
    }
    if (nvs_get_u8(h, "bright", &u8) == ESP_OK) _cfg.brightness = std::clamp<uint8_t>(u8, 10, 100);
    if (nvs_get_u8(h, "parts", &u8) == ESP_OK) _cfg.particleCount = std::clamp<uint8_t>(u8, 16, 96);
    if (nvs_get_u8(h, "speed", &u8) == ESP_OK) _cfg.animSpeed = std::clamp<uint8_t>(u8, 50, 200);
    if (nvs_get_u8(h, "scale", &u8) == ESP_OK) _cfg.orbScale = std::clamp<uint8_t>(u8, 60, 130);
    if (nvs_get_u8(h, "audio", &u8) == ESP_OK) _cfg.audioReactivity = std::clamp<uint8_t>(u8, 0, 200);
    if (nvs_get_u8(h, "glow", &u8) == ESP_OK) _cfg.glowIntensity = std::clamp<uint8_t>(u8, 0, 150);
    if (nvs_get_u8(h, "motion", &u8) == ESP_OK) _cfg.motionEnabled = (u8 != 0);
    if (nvs_get_u8(h, "bootseq", &u8) == ESP_OK) _cfg.bootSequenceEnabled = (u8 != 0);
    if (nvs_get_u8(h, "campriv", &u8) == ESP_OK) _cfg.cameraPrivacyMode = (u8 != 0);
    if (nvs_get_u8(h, "custcol", &u8) == ESP_OK) _cfg.useCustomColors = (u8 != 0);
    if (nvs_get_u32(h, "col1", &u32) == ESP_OK) _cfg.customPrimary = u32;
    if (nvs_get_u32(h, "col2", &u32) == ESP_OK) _cfg.customSecondary = u32;
    if (nvs_get_u16(h, "dim_s", &u16) == ESP_OK) _cfg.idleDimSec = u16;
    if (nvs_get_u16(h, "fps_s", &u16) == ESP_OK) _cfg.idleLowFpsSec = u16;
    if (nvs_get_u16(h, "slp_s", &u16) == ESP_OK) _cfg.idleSleepSec = u16;
    if (nvs_get_u8(h, "aiprov", &u8) == ESP_OK && u8 < static_cast<uint8_t>(AiProviderType::Count)) {
        _cfg.aiProvider = static_cast<AiProviderType>(u8);
    }

    auto readStr = [&](const char* key, std::string& out) {
        size_t len = 0;
        if (nvs_get_str(h, key, nullptr, &len) == ESP_OK && len > 1 && len < 256) {
            std::string buf(len, '\0');
            if (nvs_get_str(h, key, buf.data(), &len) == ESP_OK) {
                buf.resize(len - 1);
                out = std::move(buf);
            }
        }
    };
    readStr("aimodel", _cfg.aiModel);
    readStr("aiurl", _cfg.aiEndpoint);
    readStr("ailang", _cfg.aiLanguage);
    readStr("wakeword", _cfg.wakeWord);
    readStr("apikey", _api_key);
    readStr("admtok", _admin_token);
    nvs_close(h);
    ESP_LOGI(TAG, "Loaded JARVIS config: avatar=%s theme=%s", avatarToString(_cfg.avatar), themeToString(_cfg.theme));
#endif
}

void ConfigStore::save()
{
#ifdef ESP_PLATFORM
    nvs_handle_t h = 0;
    if (nvs_open("jarvis", NVS_READWRITE, &h) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace 'jarvis'");
        return;
    }
    nvs_set_u8(h, "avatar", static_cast<uint8_t>(_cfg.avatar));
    nvs_set_u8(h, "theme", static_cast<uint8_t>(_cfg.theme));
    nvs_set_u8(h, "perf", static_cast<uint8_t>(_cfg.perfProfile));
    nvs_set_u8(h, "bright", _cfg.brightness);
    nvs_set_u8(h, "parts", _cfg.particleCount);
    nvs_set_u8(h, "speed", _cfg.animSpeed);
    nvs_set_u8(h, "scale", _cfg.orbScale);
    nvs_set_u8(h, "audio", _cfg.audioReactivity);
    nvs_set_u8(h, "glow", _cfg.glowIntensity);
    nvs_set_u8(h, "motion", _cfg.motionEnabled ? 1 : 0);
    nvs_set_u8(h, "bootseq", _cfg.bootSequenceEnabled ? 1 : 0);
    nvs_set_u8(h, "campriv", _cfg.cameraPrivacyMode ? 1 : 0);
    nvs_set_u8(h, "custcol", _cfg.useCustomColors ? 1 : 0);
    nvs_set_u32(h, "col1", _cfg.customPrimary);
    nvs_set_u32(h, "col2", _cfg.customSecondary);
    nvs_set_u16(h, "dim_s", _cfg.idleDimSec);
    nvs_set_u16(h, "fps_s", _cfg.idleLowFpsSec);
    nvs_set_u16(h, "slp_s", _cfg.idleSleepSec);
    nvs_set_u8(h, "aiprov", static_cast<uint8_t>(_cfg.aiProvider));
    nvs_set_str(h, "aimodel", _cfg.aiModel.c_str());
    nvs_set_str(h, "aiurl", _cfg.aiEndpoint.c_str());
    nvs_set_str(h, "ailang", _cfg.aiLanguage.c_str());
    nvs_set_str(h, "wakeword", _cfg.wakeWord.c_str());
    if (!_api_key.empty()) {
        nvs_set_str(h, "apikey", _api_key.c_str());
    }
    if (!_admin_token.empty()) {
        nvs_set_str(h, "admtok", _admin_token.c_str());
    }
    nvs_commit(h);
    nvs_close(h);
#endif
}

void ConfigStore::setApiKey(const std::string& key)
{
    _api_key = key;
    save();
}

std::string ConfigStore::getApiKey() const
{
    return _api_key;
}

bool ConfigStore::hasApiKey() const
{
    return !_api_key.empty();
}

void ConfigStore::setAdminToken(const std::string& token)
{
    if (!token.empty()) {
        _admin_token = token;
        save();
    }
}

std::string ConfigStore::getAdminToken() const
{
    return _admin_token;
}

}  // namespace jarvis

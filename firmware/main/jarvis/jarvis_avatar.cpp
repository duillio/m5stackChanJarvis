/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "jarvis_avatar.h"
#include "audio_visualizer.h"
#include "motion_engine.h"
#include <hal/hal.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_chip_info.h>
#include <wifi_manager.h>
#include <algorithm>
#include <cstdio>
#include <ctime>

namespace jarvis {

static const char* TAG = "JarvisAvatar";

JarvisAvatar::JarvisAvatar()
{
    _key_elements.leftEye  = std::make_unique<NullFeature>();
    _key_elements.rightEye = std::make_unique<NullFeature>();
    _key_elements.mouth    = std::make_unique<NullFeature>();
}

JarvisAvatar::~JarvisAvatar()
{
    if (_root) {
        lv_obj_delete(_root);
        _root = nullptr;
    }
    if (_fb) {
        heap_caps_free(_fb);
        _fb = nullptr;
    }
}

void JarvisAvatar::init(lv_obj_t* parent)
{
    ConfigStore::instance().load();
    const auto& cfg = ConfigStore::instance().get();

    const size_t fbBytes = sizeof(uint16_t) * kScreenWidth * kScreenHeight;
    _fb = static_cast<uint16_t*>(heap_caps_calloc(1, fbBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!_fb) {
        ESP_LOGW(TAG, "PSRAM alloc failed for canvas, falling back to internal RAM");
        _fb = static_cast<uint16_t*>(heap_caps_calloc(1, fbBytes, MALLOC_CAP_8BIT));
    }

    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, kScreenWidth, kScreenHeight);
    lv_obj_align(_root, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(_root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(_root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    if (_fb) {
        _canvas = lv_canvas_create(_root);
        lv_canvas_set_buffer(_canvas, _fb, kScreenWidth, kScreenHeight, LV_COLOR_FORMAT_RGB565);
        lv_obj_align(_canvas, LV_ALIGN_CENTER, 0, 0);
    }

    _lbl_state = lv_label_create(_root);
    lv_obj_set_style_text_font(_lbl_state, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(_lbl_state, lv_color_hex(0x78F0FF), 0);
    lv_obj_align(_lbl_state, LV_ALIGN_TOP_MID, 0, 8);
    lv_label_set_text(_lbl_state, "J.A.R.V.I.S // BOOTING");

    _lbl_speech = lv_label_create(_root);
    lv_obj_set_width(_lbl_speech, 280);
    lv_label_set_long_mode(_lbl_speech, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(_lbl_speech, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(_lbl_speech, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(_lbl_speech, lv_color_hex(0xE0F7FF), 0);
    lv_obj_align(_lbl_speech, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_label_set_text(_lbl_speech, "Sistemas inicializados. Estou online.");

    _lbl_overlay = lv_label_create(_root);
    lv_obj_set_width(_lbl_overlay, 284);
    lv_obj_set_style_text_font(_lbl_overlay, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(_lbl_overlay, lv_color_hex(0x9EF4FF), 0);
    lv_obj_set_style_bg_color(_lbl_overlay, lv_color_hex(0x040B14), 0);
    lv_obj_set_style_bg_opa(_lbl_overlay, LV_OPA_80, 0);
    lv_obj_set_style_pad_all(_lbl_overlay, 8, 0);
    lv_obj_set_style_radius(_lbl_overlay, 8, 0);
    lv_obj_align(_lbl_overlay, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(_lbl_overlay, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(_root, eventCb, LV_EVENT_ALL, this);

    _boot_start_ms = GetHAL().millis();
    _last_frame_ms = _boot_start_ms;
    _last_touch_ms = _boot_start_ms;
    _fps_window_ms = _boot_start_ms;
    _state         = cfg.bootSequenceEnabled ? JarvisState::Booting : JarvisState::Idle;
    _mode          = cfg.displayMode;
}

void JarvisAvatar::eventCb(lv_event_t* e)
{
    auto* self = static_cast<JarvisAvatar*>(lv_event_get_user_data(e));
    if (self) {
        self->handleTouchEvent(e);
    }
}

void JarvisAvatar::handleTouchEvent(lv_event_t* e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    const uint32_t now         = GetHAL().millis();

    if (code == LV_EVENT_PRESSED) {
        _last_touch_ms = now;
        if (_dimmed) {
            _dimmed = false;
            GetHAL().setBackLightBrightness(ConfigStore::instance().get().brightness);
        }
        if (_state == JarvisState::Sleeping) {
            setJarvisState(JarvisState::Idle);
        }
        lv_indev_t* indev = lv_indev_active();
        if (indev) {
            lv_indev_get_point(indev, &_press_point);
        }
    } else if (code == LV_EVENT_RELEASED) {
        lv_point_t pt{0, 0};
        lv_indev_t* indev = lv_indev_active();
        if (indev) {
            lv_indev_get_point(indev, &pt);
        }
        int dx = pt.x - _press_point.x;
        int dy = pt.y - _press_point.y;

        if (std::abs(dx) > 48 && std::abs(dx) > std::abs(dy)) {
            cycleAvatar(dx < 0 ? 1 : -1);
            return;
        }
        if (std::abs(dy) > 48 && std::abs(dy) > std::abs(dx)) {
            if (dy > 0) {
                // Swipe down: Diagnostics
                setDisplayMode(_mode == DisplayMode::Diagnostics ? DisplayMode::Avatar : DisplayMode::Diagnostics);
            } else {
                // Swipe up: Smart Display
                setDisplayMode(_mode == DisplayMode::SmartDisplay ? DisplayMode::Avatar : DisplayMode::SmartDisplay);
            }
            return;
        }
    } else if (code == LV_EVENT_SHORT_CLICKED) {
        if (now - _last_tap_ms < 360) {
            // Double tap: cycle avatar
            _last_tap_ms = 0;
            cycleAvatar(1);
        } else {
            _last_tap_ms = now;
            if (onSingleTap) onSingleTap();
        }
    } else if (code == LV_EVENT_LONG_PRESSED) {
        cycleTheme(1);
        if (onLongPress) onLongPress();
    }
}

void JarvisAvatar::setJarvisState(JarvisState state)
{
    if (_state == state) return;
    _state = state;
    MotionEngine::instance().onStateChanged(state);

    // Sync body RGB LEDs discretely with state color
    const auto pal = ThemeEngine::resolveEffectivePalette(ConfigStore::instance().get(), state, 0.0f);
    GetHAL().showRgbColor(pal.primary.r / 4, pal.primary.g / 4, pal.primary.b / 4);
}

void JarvisAvatar::setEmotion(const stackchan::avatar::Emotion& emotion)
{
    Avatar::setEmotion(emotion);
    switch (emotion) {
        case stackchan::avatar::Emotion::Happy:
            setJarvisState(JarvisState::Success);
            break;
        case stackchan::avatar::Emotion::Angry:
            setJarvisState(JarvisState::Error);
            break;
        case stackchan::avatar::Emotion::Sleepy:
            setJarvisState(JarvisState::Sleeping);
            break;
        default:
            break;
    }
}

void JarvisAvatar::setSpeechText(const std::string& text)
{
    if (_lbl_speech) {
        lv_label_set_text(_lbl_speech, text.c_str());
    }
}

void JarvisAvatar::setDisplayMode(DisplayMode mode)
{
    _mode = mode;
    if (_lbl_overlay) {
        if (_mode == DisplayMode::Avatar) {
            lv_obj_add_flag(_lbl_overlay, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_remove_flag(_lbl_overlay, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void JarvisAvatar::cycleAvatar(int delta)
{
    auto& cfg = ConfigStore::instance().get();
    int cur   = static_cast<int>(cfg.avatar);
    int total = static_cast<int>(AvatarId::Count);
    // Keep cycling across all procedural avatars (1..Count-1) plus Original (0)
    cur        = (cur + delta + total) % total;
    cfg.avatar = static_cast<AvatarId>(cur);
    ConfigStore::instance().save();
    setSpeechText(std::string("Avatar: ") + avatarToString(cfg.avatar));
}

void JarvisAvatar::cycleTheme(int delta)
{
    auto& cfg = ConfigStore::instance().get();
    int cur   = static_cast<int>(cfg.theme);
    int total = static_cast<int>(ThemeId::Count);
    cur       = (cur + delta + total) % total;
    cfg.theme = static_cast<ThemeId>(cur);
    ConfigStore::instance().save();
    setSpeechText(std::string("Tema: ") + themeToString(cfg.theme));
}

void JarvisAvatar::updateOverlays(uint32_t nowMs)
{
    const auto& cfg = ConfigStore::instance().get();

    if (_lbl_state) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "J.A.R.V.I.S // %s", stateToString(_state));
        lv_label_set_text(_lbl_state, buf);
    }

    if (!_lbl_overlay || _mode == DisplayMode::Avatar) {
        return;
    }

    static uint32_t lastOverlayMs = 0;
    if (nowMs - lastOverlayMs < 500) {
        return;
    }
    lastOverlayMs = nowMs;

    char txt[384];
    if (_mode == DisplayMode::SmartDisplay) {
        std::time_t t = std::time(nullptr);
        struct tm tmBuf{};
        localtime_r(&t, &tmBuf);
        auto& wifi = WifiManager::GetInstance();
        std::snprintf(txt, sizeof(txt),
                      "JARVIS SMART DISPLAY\n"
                      "Hora: %02d:%02d:%02d  (%04d-%02d-%02d)\n"
                      "Wi-Fi: %s (%d dBm)\n"
                      "IP: %s\n"
                      "Bateria: %u%% %s\n"
                      "Avatar: %s | Tema: %s",
                      tmBuf.tm_hour, tmBuf.tm_min, tmBuf.tm_sec, tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday,
                      wifi.IsConnected() ? wifi.GetSsid().c_str() : "OFFLINE", wifi.GetRssi(),
                      wifi.IsConnected() ? wifi.GetIpAddress().c_str() : "0.0.0.0", GetHAL().getBatteryLevel(),
                      GetHAL().isBatteryCharging() ? "[CHG]" : "", avatarToString(cfg.avatar),
                      themeToString(cfg.theme));
        lv_label_set_text(_lbl_overlay, txt);
    } else if (_mode == DisplayMode::Diagnostics) {
        auto& wifi      = WifiManager::GetInstance();
        uint32_t heapKb = esp_get_free_heap_size() / 1024;
        uint32_t psramKb = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024;
        uint32_t upSec  = nowMs / 1000;
        std::snprintf(txt, sizeof(txt),
                      "JARVIS SYSTEM DIAGNOSTICS\n"
                      "FW: %s (%s) | CPU: ESP32-S3 240MHz\n"
                      "Heap: %lu KB | PSRAM: %lu KB\n"
                      "FPS: %u | Render: %lu us\n"
                      "Wi-Fi: %s (%d dBm)\n"
                      "IP: %s | Uptime: %lus\n"
                      "Bat: %u%% | Motion: %s | CamPriv: %s",
                      JARVIS_VERSION, UPSTREAM_COMMIT, static_cast<unsigned long>(heapKb),
                      static_cast<unsigned long>(psramKb), _measured_fps, static_cast<unsigned long>(_last_render_us),
                      wifi.IsConnected() ? wifi.GetSsid().c_str() : "OFFLINE", wifi.GetRssi(),
                      wifi.IsConnected() ? wifi.GetIpAddress().c_str() : "0.0.0.0", static_cast<unsigned long>(upSec),
                      GetHAL().getBatteryLevel(), cfg.motionEnabled ? "ON" : "OFF",
                      cfg.cameraPrivacyMode ? "ON" : "OFF");
        lv_label_set_text(_lbl_overlay, txt);
    }
}

void JarvisAvatar::update()
{
    Avatar::update();
    if (!_fb || !_canvas) return;

    const auto& cfg   = ConfigStore::instance().get();
    const uint32_t now = GetHAL().millis();

    // Power-save inactivity management
    const uint32_t idleSec = (now - _last_touch_ms) / 1000;
    const bool isActive    = (_state == JarvisState::Listening || _state == JarvisState::Speaking ||
                           _state == JarvisState::Thinking || _state == JarvisState::Booting);
    if (!isActive) {
        if (cfg.idleSleepSec > 0 && idleSec >= cfg.idleSleepSec && _state != JarvisState::Sleeping) {
            setJarvisState(JarvisState::Sleeping);
        } else if (cfg.idleDimSec > 0 && idleSec >= cfg.idleDimSec && !_dimmed) {
            _dimmed = true;
            GetHAL().setBackLightBrightness(std::max<uint8_t>(15, cfg.brightness / 3));
        }
    }

    uint8_t targetFps = targetFpsForProfile(cfg.perfProfile, isActive);
    if (!isActive && cfg.idleLowFpsSec > 0 && idleSec >= cfg.idleLowFpsSec) {
        targetFps = std::min<uint8_t>(targetFps, 12);
    }
    const uint32_t minFrameMs = 1000 / std::max<uint8_t>(1, targetFps);
    if (now - _last_frame_ms < minFrameMs) {
        return;
    }

    const float dtSec = std::clamp((now - _last_frame_ms) / 1000.0f, 0.01f, 0.1f);
    _last_frame_ms    = now;
    const float tSec  = now / 1000.0f;

    // Boot sequence completion (2.8 seconds)
    float bootProg = 1.0f;
    if (_state == JarvisState::Booting) {
        bootProg = std::clamp((now - _boot_start_ms) / 2800.0f, 0.0f, 1.0f);
        if (bootProg >= 1.0f) {
            setJarvisState(JarvisState::Idle);
            setSpeechText("Todos os sistemas estao operacionais.");
        }
    }

    // Battery / Charging ambient state check when idle
    uint8_t batPct = GetHAL().getBatteryLevel();
    bool charging  = GetHAL().isBatteryCharging();
    if (_state == JarvisState::Idle) {
        if (batPct > 0 && batPct <= 15 && !charging) {
            setJarvisState(JarvisState::LowBattery);
        }
    }

    AudioVisualizer::instance().tick(dtSec, true, tSec, _state == JarvisState::Speaking);

    RenderContext ctx;
    ctx.timeSec       = tSec;
    ctx.dtSec         = dtSec;
    ctx.bootProgress  = bootProg;
    ctx.state         = _state;
    ctx.batteryPct    = batPct;
    ctx.charging      = charging;
    ctx.wifiConnected = WifiManager::GetInstance().IsConnected();
    ctx.wifiRssi      = WifiManager::GetInstance().GetRssi();
    ctx.micActive     = (_state == JarvisState::Listening);
    ctx.currentFps    = _measured_fps;
    ctx.audio         = AudioVisualizer::instance().getMetrics();

    const int64_t t0 = esp_timer_get_time();
    _renderer.render(_fb, cfg, ctx);
    _last_render_us = static_cast<uint32_t>(esp_timer_get_time() - t0);

    lv_obj_invalidate(_canvas);
    updateOverlays(now);

    ++_fps_frames;
    if (now - _fps_window_ms >= 1000) {
        _measured_fps  = static_cast<uint8_t>(_fps_frames);
        _fps_frames    = 0;
        _fps_window_ms = now;
    }
}

}  // namespace jarvis

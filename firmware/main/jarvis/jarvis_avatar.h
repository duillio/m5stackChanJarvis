/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "avatar_renderer.h"
#include "jarvis_types.h"
#include <stackchan/avatar/avatar/avatar.h>
#include <stackchan/avatar/avatar/elements/feature.h>
#include <lvgl.h>
#include <functional>
#include <string>

namespace jarvis {

// No-op Feature adapter so upstream StackChan modifiers never dereference null
class NullFeature : public stackchan::avatar::Feature {
public:
    void setPosition(const uitk::Vector2i&) override {}
    void setWeight(int) override {}
    void setRotation(int) override {}
    void setEmotion(const stackchan::avatar::Emotion&) override {}
    void setVisible(bool) override {}
    void setSize(int) override {}
};

class JarvisAvatar : public stackchan::avatar::Avatar {
public:
    JarvisAvatar();
    ~JarvisAvatar() override;

    void init(lv_obj_t* parent);
    void update() override;
    void setEmotion(const stackchan::avatar::Emotion& emotion) override;

    void setJarvisState(JarvisState state);
    JarvisState getJarvisState() const { return _state; }

    void setSpeechText(const std::string& text);
    void setDisplayMode(DisplayMode mode);
    DisplayMode getDisplayMode() const { return _mode; }
    void cycleAvatar(int delta);
    void cycleTheme(int delta);

    uint8_t getMeasuredFps() const { return _measured_fps; }
    uint32_t getLastRenderUs() const { return _last_render_us; }

    lv_obj_t* getRoot() const { return _root; }

    std::function<void()> onSingleTap;
    std::function<void()> onLongPress;

private:
    static void eventCb(lv_event_t* e);
    void handleTouchEvent(lv_event_t* e);
    void updateOverlays(uint32_t nowMs);

    AvatarRenderer _renderer;
    uint16_t* _fb              = nullptr;
    lv_obj_t* _root            = nullptr;
    lv_obj_t* _canvas          = nullptr;
    lv_obj_t* _lbl_state       = nullptr;
    lv_obj_t* _lbl_speech      = nullptr;
    lv_obj_t* _lbl_overlay     = nullptr;

    JarvisState _state         = JarvisState::Booting;
    DisplayMode _mode          = DisplayMode::Avatar;
    uint32_t _boot_start_ms    = 0;
    uint32_t _last_frame_ms    = 0;
    uint32_t _last_touch_ms    = 0;
    uint32_t _last_tap_ms      = 0;
    uint32_t _fps_window_ms    = 0;
    uint16_t _fps_frames       = 0;
    uint8_t _measured_fps      = 25;
    uint32_t _last_render_us   = 0;
    bool _dimmed               = false;

    lv_point_t _press_point{0, 0};
};

}  // namespace jarvis

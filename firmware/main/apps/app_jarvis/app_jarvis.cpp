/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "app_jarvis.h"
#include <apps/common/common.h>
#include <assets/assets.h>
#include <hal/hal.h>
#include <jarvis/web_server.h>
#include <mooncake_log.h>
#include <stackchan/stackchan.h>
#include <wifi_manager.h>

using namespace mooncake;
using namespace stackchan;

AppJarvis::AppJarvis()
{
    setAppInfo().name         = "J.A.R.V.I.S";
    static auto icon          = assets::get_image("icon_ai_agent.bin");
    setAppInfo().icon         = (void*)&icon;
    static uint32_t theme_col = 0x00D4FF;
    setAppInfo().userData     = (void*)&theme_col;
}

void AppJarvis::onCreate()
{
    mclog::tagInfo(getAppInfo().name, "on create");
}

void AppJarvis::onOpen()
{
    mclog::tagInfo(getAppInfo().name, "on open");

    LvglLockGuard lock;

    auto avatar = std::make_unique<jarvis::JarvisAvatar>();
    avatar->init(lv_screen_active());
    _jarvis_ptr = avatar.get();

    avatar->onSingleTap = [this]() {
        if (!_jarvis_ptr) return;
        auto cur = _jarvis_ptr->getJarvisState();
        if (cur == jarvis::JarvisState::Idle) {
            _jarvis_ptr->setJarvisState(jarvis::JarvisState::Listening);
            _jarvis_ptr->setSpeechText("Estou ouvindo.");
        } else if (cur == jarvis::JarvisState::Listening) {
            _jarvis_ptr->setJarvisState(jarvis::JarvisState::Thinking);
            _jarvis_ptr->setSpeechText("Processando sua solicitacao.");
        } else if (cur == jarvis::JarvisState::Thinking) {
            _jarvis_ptr->setJarvisState(jarvis::JarvisState::Speaking);
            _jarvis_ptr->setSpeechText("Todos os sistemas estao operacionais.");
        } else {
            _jarvis_ptr->setJarvisState(jarvis::JarvisState::Idle);
            _jarvis_ptr->setSpeechText("Sistemas online.");
        }
    };

    GetStackChan().attachAvatar(std::move(avatar));

    // Start JARVIS Control Center HTTP server if Wi-Fi is already connected
    if (WifiManager::GetInstance().IsConnected()) {
        auto& srv          = jarvis::ControlCenterServer::instance();
        srv.onStateCommand = [this](jarvis::JarvisState st) {
            if (_jarvis_ptr) {
                LvglLockGuard lk;
                _jarvis_ptr->setJarvisState(st);
            }
        };
        srv.onSayCommand = [this](const std::string& txt) {
            if (_jarvis_ptr) {
                LvglLockGuard lk;
                _jarvis_ptr->setSpeechText(txt);
            }
        };
        srv.start();
    }

    view::create_home_indicator([&]() { close(); }, 0x00D4FF, 0x041524);
}

void AppJarvis::onRunning()
{
    LvglLockGuard lock;
    GetStackChan().update();
    view::update_home_indicator();
}

void AppJarvis::onClose()
{
    mclog::tagInfo(getAppInfo().name, "on close");
    LvglLockGuard lock;
    jarvis::ControlCenterServer::instance().onStateCommand = nullptr;
    jarvis::ControlCenterServer::instance().onSayCommand   = nullptr;
    _jarvis_ptr                                            = nullptr;
    GetStackChan().resetAvatar();
    view::destroy_home_indicator();
}

/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "app_jarvis.h"
#include <assets/assets.h>
#include <hal/hal.h>
#include <jarvis/jarvis_types.h>
#include <mooncake_log.h>

using namespace mooncake;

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
    mclog::tagInfo(getAppInfo().name, "on open — starting JARVIS AI voice engine");

    // Ensure JARVIS avatar is active when launched from J.A.R.V.I.S icon
    auto& store = jarvis::ConfigStore::instance();
    store.load();
    if (store.get().avatar == jarvis::AvatarId::OriginalStackChan) {
        store.get().avatar = jarvis::AvatarId::JarvisOrb;
        store.save();
    }

    // Launch real Xiaozhi voice AI engine with JarvisAvatar display
    GetHAL().requestXiaozhiStart();
}

void AppJarvis::onRunning()
{
}

void AppJarvis::onClose()
{
    mclog::tagInfo(getAppInfo().name, "on close");
}

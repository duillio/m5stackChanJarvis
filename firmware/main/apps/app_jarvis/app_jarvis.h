/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <mooncake.h>
#include <jarvis/jarvis_avatar.h>

class AppJarvis : public mooncake::AppAbility {
public:
    AppJarvis();

    void onCreate() override;
    void onOpen() override;
    void onRunning() override;
    void onClose() override;

private:
    jarvis::JarvisAvatar* _jarvis_ptr = nullptr;
};

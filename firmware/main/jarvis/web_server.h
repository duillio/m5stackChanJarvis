/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "jarvis_types.h"
#include <functional>
#include <string>

namespace jarvis {

class ControlCenterServer {
public:
    static ControlCenterServer& instance();

    bool start();
    void stop();
    bool isRunning() const { return _running; }

    // Callbacks wired to the active avatar / display
    std::function<void(JarvisState)> onStateCommand;
    std::function<void(const std::string&)> onSayCommand;
    std::function<void()> onConfigChanged;

private:
    ControlCenterServer() = default;
    bool _running         = false;
    void* _server_handle  = nullptr;
};

}  // namespace jarvis

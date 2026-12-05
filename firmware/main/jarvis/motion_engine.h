/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "jarvis_types.h"

namespace jarvis {

class MotionEngine {
public:
    static MotionEngine& instance();
    void onStateChanged(JarvisState state);
    void moveSafe(int yawDeg10, int pitchDeg10, int speed = 220);

private:
    MotionEngine() = default;
};

}  // namespace jarvis

/*
 * SPDX-FileCopyrightText: 2026 Duillio / m5stackChanJarvis Contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "motion_engine.h"

#ifdef ESP_PLATFORM
#include <stackchan/stackchan.h>
#include <algorithm>
#endif

namespace jarvis {

MotionEngine& MotionEngine::instance()
{
    static MotionEngine eng;
    return eng;
}

void MotionEngine::moveSafe(int yawDeg10, int pitchDeg10, int speed)
{
    if (!ConfigStore::instance().get().motionEnabled) {
        return;
    }
#ifdef ESP_PLATFORM
    // Strictly clamp to factory-safe mechanical limits
    yawDeg10   = std::clamp(yawDeg10, -450, 450);
    pitchDeg10 = std::clamp(pitchDeg10, 0, 450);
    speed      = std::clamp(speed, 60, 350);

    auto& motion = GetStackChan().motion();
    motion.yawServo().moveWithSpeed(yawDeg10, speed);
    motion.pitchServo().moveWithSpeed(pitchDeg10, speed);
#else
    (void)yawDeg10;
    (void)pitchDeg10;
    (void)speed;
#endif
}

void MotionEngine::onStateChanged(JarvisState state)
{
    if (!ConfigStore::instance().get().motionEnabled) {
        return;
    }

    switch (state) {
        case JarvisState::Booting:
            moveSafe(0, 220, 140);
            break;
        case JarvisState::Idle:
            moveSafe(0, 180, 120);
            break;
        case JarvisState::Listening:
            moveSafe(0, 260, 200);
            break;
        case JarvisState::Thinking:
            moveSafe(120, 210, 140);
            break;
        case JarvisState::Speaking:
            moveSafe(-40, 220, 160);
            break;
        case JarvisState::Success:
            moveSafe(0, 300, 240);
            break;
        case JarvisState::Error:
            moveSafe(-160, 160, 240);
            break;
        case JarvisState::Sleeping:
            moveSafe(0, 0, 80);
            break;
        default:
            break;
    }
}

}  // namespace jarvis

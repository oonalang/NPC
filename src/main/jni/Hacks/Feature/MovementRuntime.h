#pragma once

#include <chrono>
#include "GhostMode.h"
#include "Spinbot.h"
#include "TeleportBack.h"

inline void ApplyMovementRuntime() {
    using clock = std::chrono::steady_clock;
    static clock::time_point last = clock::now();
    const clock::time_point now = clock::now();
    float dt = std::chrono::duration<float>(now - last).count();
    last = now;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;

    GhostMode::Apply(dt);
    Spinbot::Apply(dt);
    TeleportBack::Apply();
}

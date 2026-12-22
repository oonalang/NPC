#pragma once

#include <atomic>
#include "GhostMode.h"
#include "Spinbot.h"
#include "TeleportBack.h"

namespace MovementRuntime {

constexpr uintptr_t kPlayerCameraLateUpdateRva = 0x66988B0;

using LateUpdateFn = void (*)(void *);
inline LateUpdateFn OriginalPlayerCameraLateUpdate = nullptr;
inline std::atomic<bool> GameLateUpdateHooked{false};

// Runs once per game frame before PlayerCamera.LateUpdate reads the pawn.
inline void LateUpdateHook(void *instance) {
    GhostMode::Apply();
    Spinbot::ApplySpin();
    TeleportBack::Apply();
    if (OriginalPlayerCameraLateUpdate)
        OriginalPlayerCameraLateUpdate(instance);
}

} // namespace MovementRuntime

inline void ApplyMovementRuntime() {
    Spinbot::ApplyView();
    if (!MovementRuntime::GameLateUpdateHooked.load(std::memory_order_acquire)) {
        GhostMode::Apply();
        Spinbot::ApplySpin();
        TeleportBack::Apply();
    }
}

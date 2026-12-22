#pragma once

#include <cmath>
#include "Init_Hacks.h"
#include "../../Security/Access.h"

// Ghost Mode: moves the local pawn through the world by writing its
// transform position every frame. It ignores walls and physics.
namespace GhostMode {

inline void Apply(float dt) {
    static bool wasOn = false;
    static Pawn *lastPawn = nullptr;
    static Vector3 ghostPos{0.0f, 0.0f, 0.0f};

    const bool on = license::Allows(license::Capability::Features) &&
        Config.ExtraMenu.GhostMode && !Config.ExtraMenu.TPB;
    if (!on) {
        wasOn = false;
        lastPawn = nullptr;
        return;
    }

    Pawn *pawn = GamePlay::get_LocalPawn();
    if (!Tools::IsPtrValid(pawn) || !pawn->m_IsAlive()) {
        wasOn = false;
        lastPawn = nullptr;
        return;
    }
    if (Tools::IsPtrValid(*(void **)((uintptr_t)pawn + Class_Pawn_m_CurrentVehicle)))
        return;

    Transform *transform = pawn->get_transform();
    if (!Tools::IsPtrValid(transform)) return;

    const Vector3 currentPos = transform->get_position();
    if (!std::isfinite(currentPos.x) || !std::isfinite(currentPos.y) ||
        !std::isfinite(currentPos.z)) return;

    if (!wasOn || pawn != lastPawn) {
        ghostPos = currentPos;
        lastPawn = pawn;
        wasOn = true;
    }

    float speed = Config.ExtraMenu.GhostSpeed;
    if (!(speed >= 0.0f)) speed = 0.0f;
    if (speed > 50.0f) speed = 50.0f;

    Vector3 forward = Quaternion::Forward(pawn->get_AimRotation());
    const float length = std::sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    if (!std::isfinite(length) || length < 0.0001f) return;

    const float step = speed * dt;
    ghostPos.x += forward.x / length * step;
    ghostPos.y += forward.y / length * step;
    ghostPos.z += forward.z / length * step;

    if (!std::isfinite(ghostPos.x) || !std::isfinite(ghostPos.y) || !std::isfinite(ghostPos.z))
        return;
    transform->set_position(ghostPos);
}

} // namespace GhostMode

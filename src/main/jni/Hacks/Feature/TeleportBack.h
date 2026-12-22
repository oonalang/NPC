#pragma once

#include <cmath>
#include <limits>
#include "Init_Hacks.h"
#include "../../Security/Access.h"

// TPB: keeps the local pawn attached to the back of the nearest enemy.
// When the target dies it moves to the nearest other alive enemy.
namespace TeleportBack {

constexpr float kBackDistance = 1.15f;
inline Pawn *target = nullptr;

inline bool IsAlivePawn(Pawn *pawn) {
    return Tools::IsPtrValid(pawn) && pawn->m_IsAlive();
}

inline bool IsFiniteVector(const Vector3 &value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

inline void Apply() {
    const bool on = license::Allows(license::Capability::Features) && Config.ExtraMenu.TPB;
    if (!on) {
        target = nullptr;
        return;
    }

    Pawn *local = GamePlay::get_LocalPawn();
    if (!IsAlivePawn(local)) {
        target = nullptr;
        return;
    }
    if (Tools::IsPtrValid(*(void **)((uintptr_t)local + Class_Pawn_m_CurrentVehicle)))
        return;

    MatchGame *game = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(game)) {
        target = nullptr;
        return;
    }
    List<Pawn *> *enemies = game->EnemyPawns();
    if (!Tools::IsPtrValid(enemies)) {
        target = nullptr;
        return;
    }
    const int count = enemies->getSize();
    if (count <= 0 || count > 512 || !Tools::IsPtrValid(enemies->items)) {
        target = nullptr;
        return;
    }
    if (enemies->items->getLength() < count) {
        target = nullptr;
        return;
    }
    Pawn **pawns = (Pawn **)enemies->getItems();
    if (!Tools::IsPtrValid(pawns)) {
        target = nullptr;
        return;
    }

    const Vector3 localPos = local->get_LastPawnPos();
    bool targetAlive = false;
    Pawn *nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::infinity();
    for (int i = 0; i < count; ++i) {
        Pawn *pawn = pawns[i];
        if (!IsAlivePawn(pawn) || pawn == local) continue;
        const Vector3 pawnPos = pawn->get_LastPawnPos();
        if (!IsFiniteVector(pawnPos)) continue;
        if (pawn == target) targetAlive = true;
        const float distance = Vector3::Distance(localPos, pawnPos);
        if (std::isfinite(distance) && distance < nearestDistance) {
            nearestDistance = distance;
            nearest = pawn;
        }
    }

    if (!targetAlive) target = nearest;
    if (!IsAlivePawn(target)) {
        target = nullptr;
        return;
    }

    const Vector3 targetPos = target->get_LastPawnPos();
    if (!IsFiniteVector(targetPos)) return;

    Vector3 forward = Quaternion::Forward(target->get_AimRotation());
    forward.y = 0.0f;
    float length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    if (!std::isfinite(length) || length < 0.0001f) {
        forward.x = localPos.x - targetPos.x;
        forward.z = localPos.z - targetPos.z;
        length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
        if (!std::isfinite(length) || length < 0.0001f) {
            forward.x = 0.0f;
            forward.z = 1.0f;
            length = 1.0f;
        }
    }

    Vector3 backPos = targetPos;
    backPos.x -= forward.x / length * kBackDistance;
    backPos.z -= forward.z / length * kBackDistance;
    if (!IsFiniteVector(backPos)) return;

    Transform *localTransform = local->get_transform();
    if (!Tools::IsPtrValid(localTransform)) return;
    localTransform->set_position(backPos);

    const Vector3 headPos = target->get_HeadPosition();
    if (!IsFiniteVector(headPos)) return;
    const Vector3 eyePos(backPos.x, backPos.y + 1.5f, backPos.z);
    const Vector3 aimDirection = headPos - eyePos;
    const float aimLength = std::sqrt(aimDirection.x * aimDirection.x +
        aimDirection.y * aimDirection.y + aimDirection.z * aimDirection.z);
    if (!std::isfinite(aimLength) || aimLength < 0.05f) return;

    auto setAimRotation = (void (*)(uintptr_t, Quaternion))(Class_Pawn_set_AimRotation);
    if (setAimRotation) {
        setAimRotation((uintptr_t)local, Quaternion::LookRotation(aimDirection, Vector3::Up()));
    }
}

} // namespace TeleportBack

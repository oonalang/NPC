#pragma once

#include <cmath>
#include <limits>
#include "Init_Hacks.h"
#include "../../Security/Access.h"

namespace TeleportBack {

constexpr float kBackDistance = 1.15f;

inline Pawn *target = nullptr;
inline Pawn *owner = nullptr;
inline Vector3 savedPosition{0.0f, 0.0f, 0.0f};
inline Quaternion savedAim = Quaternion::Identity();
inline bool hasSaved = false;
inline bool moved = false;

inline bool IsAlivePawn(Pawn *pawn) {
    return Tools::IsPtrValid(pawn) && pawn->m_IsAlive();
}

inline bool IsFiniteVector(const Vector3 &value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

inline bool PawnPosition(Pawn *pawn, Vector3 &out) {
    if (!IsAlivePawn(pawn)) return false;
    Transform *transform = pawn->get_transform();
    if (!Tools::IsPtrValid(transform)) return false;
    const Vector3 pos = transform->get_position();
    if (!IsFiniteVector(pos)) return false;
    out = pos;
    return true;
}

inline bool FlatForward(const Quaternion &rotation, Vector3 &out) {
    Vector3 forward = Quaternion::Forward(rotation);
    forward.y = 0.0f;
    const float length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    if (!std::isfinite(length) || length < 0.0001f) return false;
    out.x = forward.x / length;
    out.y = 0.0f;
    out.z = forward.z / length;
    return true;
}

inline void TargetForward(Pawn *pawn, const Vector3 &from, const Vector3 &targetPos, Vector3 &out) {
    Transform *mesh = *(Transform **)((uintptr_t)pawn + Class_Pawn_m_Mesh);
    if (Tools::IsPtrValid(mesh) && FlatForward(mesh->get_rotation(), out)) return;
    if (FlatForward(pawn->get_AimRotation(), out)) return;
    out.x = from.x - targetPos.x;
    out.z = from.z - targetPos.z;
    const float length = std::sqrt(out.x * out.x + out.z * out.z);
    if (!std::isfinite(length) || length < 0.0001f) {
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 1.0f;
        return;
    }
    out.x /= length;
    out.y = 0.0f;
    out.z /= length;
}

inline void RestoreSavedPosition(Pawn *pawn) {
    if (!moved || !hasSaved || !IsAlivePawn(pawn)) return;
    Transform *transform = pawn->get_transform();
    if (Tools::IsPtrValid(transform))
        transform->set_position(savedPosition);
    auto setAimRotation = (void (*)(uintptr_t, Quaternion))(Class_Pawn_set_AimRotation);
    if (setAimRotation)
        setAimRotation((uintptr_t)pawn, savedAim);
    moved = false;
}

inline void ClearState() {
    target = nullptr;
    owner = nullptr;
    hasSaved = false;
    moved = false;
    savedPosition = Vector3(0.0f, 0.0f, 0.0f);
    savedAim = Quaternion::Identity();
}

inline void IdleAtSavedPosition(Pawn *local) {
    target = nullptr;
    RestoreSavedPosition(local);
}

inline void Apply() {
    const bool on = license::Allows(license::Capability::Features) && Config.ExtraMenu.TPB;
    Pawn *local = GamePlay::get_LocalPawn();

    if (!on) {
        if (owner && owner == local) RestoreSavedPosition(owner);
        ClearState();
        return;
    }
    if (!IsAlivePawn(local)) {
        ClearState();
        return;
    }

    if (owner != local) {
        ClearState();
        owner = local;
        Vector3 startPos;
        if (!PawnPosition(local, startPos)) return;
        savedPosition = startPos;
        savedAim = local->get_AimRotation();
        hasSaved = true;
    }
    if (!hasSaved) return;
    if (Tools::IsPtrValid(*(void **)((uintptr_t)local + Class_Pawn_m_CurrentVehicle))) {
        target = nullptr;
        return;
    }

    MatchGame *game = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(game)) {
        IdleAtSavedPosition(local);
        return;
    }
    List<Pawn *> *enemies = game->EnemyPawns();
    if (!Tools::IsPtrValid(enemies)) {
        IdleAtSavedPosition(local);
        return;
    }
    const int count = enemies->getSize();
    if (count <= 0 || count > 512 || !Tools::IsPtrValid(enemies->items) ||
        enemies->items->getLength() < count) {
        IdleAtSavedPosition(local);
        return;
    }
    Pawn **pawns = (Pawn **)enemies->getItems();
    if (!Tools::IsPtrValid(pawns)) {
        IdleAtSavedPosition(local);
        return;
    }

    Vector3 localPos;
    if (!PawnPosition(local, localPos)) localPos = savedPosition;

    bool targetAlive = false;
    Pawn *nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::infinity();
    for (int i = 0; i < count; ++i) {
        Pawn *pawn = pawns[i];
        if (!IsAlivePawn(pawn) || pawn == local) continue;
        Vector3 pawnPos;
        if (!PawnPosition(pawn, pawnPos)) continue;
        if (pawn == target) targetAlive = true;
        const float distance = Vector3::Distance(localPos, pawnPos);
        if (std::isfinite(distance) && distance < nearestDistance) {
            nearestDistance = distance;
            nearest = pawn;
        }
    }

    if (!targetAlive) target = nearest;
    if (!IsAlivePawn(target)) {
        IdleAtSavedPosition(local);
        return;
    }

    Vector3 targetPos;
    if (!PawnPosition(target, targetPos)) {
        IdleAtSavedPosition(local);
        return;
    }

    Vector3 forward;
    TargetForward(target, localPos, targetPos, forward);

    Vector3 backPos = targetPos;
    backPos.x -= forward.x * kBackDistance;
    backPos.z -= forward.z * kBackDistance;
    if (!IsFiniteVector(backPos)) return;

    Transform *localTransform = local->get_transform();
    if (!Tools::IsPtrValid(localTransform)) return;
    localTransform->set_position(backPos);
    moved = true;

    const Vector3 headPos = target->get_HeadPosition();
    if (!IsFiniteVector(headPos)) return;
    const Vector3 eyePos(backPos.x, backPos.y + 1.5f, backPos.z);
    const Vector3 aimDirection = headPos - eyePos;
    const float aimLength = std::sqrt(aimDirection.x * aimDirection.x +
        aimDirection.y * aimDirection.y + aimDirection.z * aimDirection.z);
    if (!std::isfinite(aimLength) || aimLength < 0.05f) return;

    auto setAimRotation = (void (*)(uintptr_t, Quaternion))(Class_Pawn_set_AimRotation);
    if (setAimRotation)
        setAimRotation((uintptr_t)local, Quaternion::LookRotation(aimDirection, Vector3::Up()));
}

} // namespace TeleportBack

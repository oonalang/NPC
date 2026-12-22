#pragma once

#include <cmath>
#include <cstdint>
#include "Init_Hacks.h"
#include "../../Security/Access.h"

// Spinbot: puts the local pawn in third-person view and spins the visible
// mesh 360 degrees.
// Dump 1.6.59:
//   Pawn.m_ViewType 0x624 (0 = first person, 1 = third person)
//   Pawn.get_IsFirstPersonView 0x538C3E8 (ViewType == 0)
//   Pawn.get_IsThirdPersonView 0x538C400 (ViewType == 1)
//   Pawn.SetCurrentMeshRotation 0x538B544 rotates m_Mesh (0x630) when
//   ViewType == 1.
namespace Spinbot {

constexpr uintptr_t kGetIsThirdPersonViewRva = 0x538C400;
constexpr uintptr_t kGetIsFirstPersonViewRva = 0x538C3E8;
constexpr int kThirdPersonViewType = 1;
constexpr float kDegToRad = 0.017453292519943295f;

using BoolGetterFn = bool (*)(void *);
inline BoolGetterFn OriginalGetIsThirdPersonView = nullptr;
inline BoolGetterFn OriginalGetIsFirstPersonView = nullptr;

inline bool IsLocalPawn(void *instance) {
    if (!instance) return false;
    Pawn *local = GamePlay::get_LocalPawn();
    return local && reinterpret_cast<void *>(local) == instance;
}

inline bool GetIsThirdPersonViewHook(void *instance) {
    if (instance && Config.ExtraMenu.Spinbot && IsLocalPawn(instance))
        return true;
    return OriginalGetIsThirdPersonView ? OriginalGetIsThirdPersonView(instance) : false;
}

inline bool GetIsFirstPersonViewHook(void *instance) {
    if (instance && Config.ExtraMenu.Spinbot && IsLocalPawn(instance))
        return false;
    return OriginalGetIsFirstPersonView ? OriginalGetIsFirstPersonView(instance) : true;
}

inline int *ViewTypeField(Pawn *pawn) {
    return reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(pawn) + Class_Pawn_m_ViewType);
}

inline void Apply(float dt) {
    static bool wasOn = false;
    static Pawn *lastPawn = nullptr;
    static int originalViewType = 0;
    static float angle = 0.0f;

    const bool on = license::Allows(license::Capability::Features) && Config.ExtraMenu.Spinbot;
    Pawn *pawn = on ? GamePlay::get_LocalPawn() : nullptr;
    const bool usable = on && Tools::IsPtrValid(pawn) && pawn->m_IsAlive();
    if (!usable) {
        if (wasOn && lastPawn && lastPawn == GamePlay::get_LocalPawn() &&
            Tools::IsPtrValid(lastPawn) && lastPawn->m_IsAlive()) {
            *ViewTypeField(lastPawn) = originalViewType;
        }
        wasOn = false;
        lastPawn = nullptr;
        angle = 0.0f;
        return;
    }

    if (!wasOn || pawn != lastPawn) {
        originalViewType = *ViewTypeField(pawn);
        lastPawn = pawn;
        wasOn = true;
        angle = 0.0f;
    }

    *ViewTypeField(pawn) = kThirdPersonViewType;

    if (Tools::IsPtrValid(*(void **)((uintptr_t)pawn + Class_Pawn_m_CurrentVehicle)))
        return;

    float speed = Config.ExtraMenu.SpinbotSpeed;
    if (!(speed >= 0.0f)) speed = 0.0f;
    if (speed > 1440.0f) speed = 1440.0f;

    angle = std::fmod(angle + speed * dt, 360.0f);
    if (angle < 0.0f) angle += 360.0f;

    const Quaternion rotation = Quaternion::FromAngleAxis(angle * kDegToRad, Vector3(0.0f, 1.0f, 0.0f));
    pawn->SetCurrentMeshRotation(rotation);
}

} // namespace Spinbot

#pragma once

#include <chrono>
#include <cmath>
#include <cstdint>
#include "Init_Hacks.h"
#include "../../Security/Access.h"

namespace Spinbot {

constexpr uintptr_t kGetIsThirdPersonViewRva = 0x538C400;
constexpr uintptr_t kGetIsFirstPersonViewRva = 0x538C3E8;
constexpr int kThirdPersonViewType = 1;
constexpr float kDegToRad = 0.017453292519943295f;

using BoolGetterFn = bool (*)(void *);
inline BoolGetterFn OriginalGetIsThirdPersonView = nullptr;
inline BoolGetterFn OriginalGetIsFirstPersonView = nullptr;

inline Pawn *spinPawn = nullptr;
inline Quaternion spinBase = Quaternion::Identity();
inline Quaternion spinLastWritten = Quaternion::Identity();
inline bool spinActive = false;
inline bool spinHasBase = false;
inline float spinAngle = 0.0f;
inline std::chrono::steady_clock::time_point spinLastTime{};

inline bool SpinEnabled() {
    return license::Allows(license::Capability::Features) && Config.ExtraMenu.Spinbot;
}

inline bool IsLocalPawn(void *instance) {
    if (!instance) return false;
    Pawn *local = GamePlay::get_LocalPawn();
    return local && reinterpret_cast<void *>(local) == instance;
}

inline bool GetIsThirdPersonViewHook(void *instance) {
    if (instance && SpinEnabled() && IsLocalPawn(instance))
        return true;
    return OriginalGetIsThirdPersonView ? OriginalGetIsThirdPersonView(instance) : false;
}

inline bool GetIsFirstPersonViewHook(void *instance) {
    if (instance && SpinEnabled() && IsLocalPawn(instance))
        return false;
    return OriginalGetIsFirstPersonView ? OriginalGetIsFirstPersonView(instance) : true;
}

inline int *ViewTypeField(Pawn *pawn) {
    return reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(pawn) + Class_Pawn_m_ViewType);
}

inline void ApplyView() {
    static bool wasOn = false;
    static Pawn *lastPawn = nullptr;
    static int originalViewType = 0;

    Pawn *pawn = SpinEnabled() ? GamePlay::get_LocalPawn() : nullptr;
    const bool usable = pawn && Tools::IsPtrValid(pawn) && pawn->m_IsAlive();
    if (!usable) {
        if (wasOn && lastPawn && lastPawn == GamePlay::get_LocalPawn() &&
            Tools::IsPtrValid(lastPawn) && lastPawn->m_IsAlive()) {
            *ViewTypeField(lastPawn) = originalViewType;
        }
        wasOn = false;
        lastPawn = nullptr;
        return;
    }

    if (!wasOn || pawn != lastPawn) {
        originalViewType = *ViewTypeField(pawn);
        lastPawn = pawn;
        wasOn = true;
    }
    *ViewTypeField(pawn) = kThirdPersonViewType;
}

inline bool SameRotation(const Quaternion &a, const Quaternion &b) {
    return std::fabs(a.x - b.x) <= 1e-5f && std::fabs(a.y - b.y) <= 1e-5f &&
        std::fabs(a.z - b.z) <= 1e-5f && std::fabs(a.w - b.w) <= 1e-5f;
}

inline void ResetSpin(bool restoreMesh) {
    if (restoreMesh && spinHasBase && Tools::IsPtrValid(spinPawn) && spinPawn->m_IsAlive()) {
        Transform *mesh = *(Transform **)((uintptr_t)spinPawn + Class_Pawn_m_Mesh);
        if (Tools::IsPtrValid(mesh))
            mesh->set_rotation(spinBase);
    }
    spinActive = false;
    spinPawn = nullptr;
    spinHasBase = false;
    spinAngle = 0.0f;
    spinBase = Quaternion::Identity();
    spinLastWritten = Quaternion::Identity();
}

inline void ApplySpin() {
    Pawn *pawn = SpinEnabled() ? GamePlay::get_LocalPawn() : nullptr;
    const bool usable = SpinEnabled() && Tools::IsPtrValid(pawn) && pawn->m_IsAlive();
    if (!usable ||
        Tools::IsPtrValid(*(void **)((uintptr_t)pawn + Class_Pawn_m_CurrentVehicle))) {
        ResetSpin(true);
        return;
    }

    Transform *mesh = *(Transform **)((uintptr_t)pawn + Class_Pawn_m_Mesh);
    if (!Tools::IsPtrValid(mesh)) {
        ResetSpin(false);
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    if (!spinActive || spinPawn != pawn) {
        spinActive = true;
        spinPawn = pawn;
        spinHasBase = false;
        spinAngle = 0.0f;
        spinLastTime = now;
    }

    float dt = std::chrono::duration<float>(now - spinLastTime).count();
    spinLastTime = now;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;

    float speed = Config.ExtraMenu.SpinbotSpeed;
    if (!(speed >= 0.0f)) speed = 0.0f;
    if (speed > 1440.0f) speed = 1440.0f;
    spinAngle = std::fmod(spinAngle + speed * dt, 360.0f);
    if (spinAngle < 0.0f) spinAngle += 360.0f;

    const Quaternion current = mesh->get_rotation();
    if (!spinHasBase || !SameRotation(current, spinLastWritten)) {
        spinBase = current;
        spinHasBase = true;
    }

    const Quaternion yaw = Quaternion::FromAngleAxis(
        spinAngle * kDegToRad, Vector3(0.0f, 1.0f, 0.0f));
    const Quaternion rotation = yaw * spinBase;
    mesh->set_rotation(rotation);
    spinLastWritten = rotation;
}

} // namespace Spinbot

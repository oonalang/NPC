#pragma once

#include <chrono>
#include <cmath>
#include <cstdint>

#include "Init_Hacks.h"
#include "../../Security/Access.h"

// Ghost Mode: fly the local pawn through the world by owning its position.
// Runs on the game thread in MovementRuntime::LateUpdateHook (with the render
// hook only as fallback when the game hook is not installed).
//  - No input holds the current position (hover).
//  - Input comes from the pawn's own movement axes, so WASD / stick works.
//  - Forward follows the camera aim (including pitch), strafe follows flat right.
//  - Speed is in meters per second (70 game units = 1 m), like the ESP range.
//  - Writes transform, m_Location and m_LastPawnPos so the engine and ESP agree.
namespace GhostMode {

constexpr float kUnitsPerMeter = 70.0f;
constexpr float kMaxSpeed = 50.0f;
constexpr float kInputDeadZone = 0.05f;
constexpr float kMaxFrameDt = 0.05f;
// A real teleport (zone, respawn, vehicle exit) moves the pawn farther than
// this from our anchor. Follow it instead of snapping the pawn back.
constexpr float kResyncDistance = 350.0f;

inline float ClampAxis(float value) {
    if (!std::isfinite(value)) return 0.0f;
    if (value > 1.0f) value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    if (std::fabs(value) < kInputDeadZone) return 0.0f;
    return value;
}

// Build the world-space step for one frame. forwardInput is +1 for forward,
// lateralInput is +1 for right. flatForward keeps the last valid flat facing.
inline bool BuildMoveDelta(const Quaternion &aim, float forwardInput, float lateralInput,
                           float speed, float dt, Vector3 &flatForward, Vector3 &out) {
    out = Vector3::zero();
    if (!(speed > 0.0f) || !(dt > 0.0f)) return false;
    if (forwardInput == 0.0f && lateralInput == 0.0f) return false;

    const Vector3 look = Quaternion::Forward(aim);
    if (!std::isfinite(look.x) || !std::isfinite(look.y) || !std::isfinite(look.z)) return false;

    Vector3 flat(look.x, 0.0f, look.z);
    const float flatLength = std::sqrt(flat.x * flat.x + flat.z * flat.z);
    float horizontal = 1.0f;
    if (std::isfinite(flatLength) && flatLength > 0.001f) {
        horizontal = flatLength > 1.0f ? 1.0f : flatLength;
        flat.x /= flatLength;
        flat.z /= flatLength;
        flatForward = flat;
    } else {
        // Looking straight up or down: keep the previous facing.
        flat = flatForward;
        horizontal = 0.0f;
    }

    const Vector3 right = Vector3::Cross(Vector3::Up(), flat);
    Vector3 dir;
    dir.x = flat.x * forwardInput * horizontal + right.x * lateralInput;
    dir.y = look.y * forwardInput;
    dir.z = flat.z * forwardInput * horizontal + right.z * lateralInput;

    const float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (!std::isfinite(length) || length <= 0.0001f) return false;

    float scale = speed * dt;
    if (length > 1.0f) scale /= length;
    out.x = dir.x * scale;
    out.y = dir.y * scale;
    out.z = dir.z * scale;
    return true;
}

inline void WritePosition(Pawn *pawn, Transform *transform, const Vector3 &pos) {
    transform->set_position(pos);
    *(Vector3 *)((uintptr_t)pawn + Class_Pawn_m_Location) = pos;
    *(Vector3 *)((uintptr_t)pawn + Class_Pawn_m_LastPawnPos) = pos;
}

inline void Apply() {
    static bool active = false;
    static Pawn *activePawn = nullptr;
    static Vector3 ghostPos{0.0f, 0.0f, 0.0f};
    static Vector3 lastFlatForward{0.0f, 0.0f, 1.0f};
    static std::chrono::steady_clock::time_point lastTime{};

    const bool on = license::Allows(license::Capability::Features) &&
        Config.ExtraMenu.GhostMode && !Config.ExtraMenu.TPB;
    if (!on) {
        active = false;
        activePawn = nullptr;
        return;
    }

    Pawn *pawn = GamePlay::get_LocalPawn();
    if (!Tools::IsPtrValid(pawn) || !pawn->m_IsAlive() ||
        Tools::IsPtrValid(*(void **)((uintptr_t)pawn + Class_Pawn_m_CurrentVehicle))) {
        active = false;
        activePawn = nullptr;
        return;
    }

    Transform *transform = pawn->get_transform();
    if (!Tools::IsPtrValid(transform)) return;

    const Vector3 currentPos = transform->get_position();
    if (!std::isfinite(currentPos.x) || !std::isfinite(currentPos.y) ||
        !std::isfinite(currentPos.z)) return;

    const auto now = std::chrono::steady_clock::now();
    if (!active || activePawn != pawn) {
        active = true;
        activePawn = pawn;
        ghostPos = currentPos;
        lastTime = now;
        const Vector3 look = Quaternion::Forward(pawn->get_AimRotation());
        const float flatLength = std::sqrt(look.x * look.x + look.z * look.z);
        if (std::isfinite(flatLength) && flatLength > 0.001f)
            lastFlatForward = Vector3(look.x / flatLength, 0.0f, look.z / flatLength);
        else
            lastFlatForward = Vector3(0.0f, 0.0f, 1.0f);
        WritePosition(pawn, transform, ghostPos);
        return;
    }

    const float anchorDistance = Vector3::Distance(currentPos, ghostPos);
    if (std::isfinite(anchorDistance) && anchorDistance > kResyncDistance)
        ghostPos = currentPos;

    float dt = std::chrono::duration<float>(now - lastTime).count();
    lastTime = now;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > kMaxFrameDt) dt = kMaxFrameDt;

    float speed = Config.ExtraMenu.GhostSpeed;
    if (!std::isfinite(speed) || speed < 0.0f) speed = 0.0f;
    if (speed > kMaxSpeed) speed = kMaxSpeed;

    const float forwardInput = ClampAxis(*(float *)((uintptr_t)pawn + Class_Pawn_m_InputForward));
    const float lateralInput = ClampAxis(*(float *)((uintptr_t)pawn + Class_Pawn_m_InputLateral));

    if (speed > 0.0f && dt > 0.0f && (forwardInput != 0.0f || lateralInput != 0.0f)) {
        Vector3 delta;
        if (BuildMoveDelta(pawn->get_AimRotation(), forwardInput, lateralInput,
                           speed * kUnitsPerMeter, dt, lastFlatForward, delta)) {
            const Vector3 next(ghostPos.x + delta.x, ghostPos.y + delta.y, ghostPos.z + delta.z);
            if (std::isfinite(next.x) && std::isfinite(next.y) && std::isfinite(next.z))
                ghostPos = next;
        }
    }

    WritePosition(pawn, transform, ghostPos);
}

} // namespace GhostMode

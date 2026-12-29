#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "../../IL2CppSDKGenerator/BasicStructs/Vector3.hpp"

// Enemy movement prediction for the ESP Prediction overlay. The math lives in
// this header so it can be tested on the host without game memory access.
namespace enemy_prediction {

inline constexpr float kDefaultLeadSeconds = 0.25f;
inline constexpr float kMinLeadSeconds = 0.05f;
inline constexpr float kMaxLeadSeconds = 0.8f;
inline constexpr float kMaxSpeed = 25.0f;
inline constexpr float kMinMovingSpeed = 0.2f;
inline constexpr float kMaxLeadDistance = 20.0f;
inline constexpr float kMinHistoryDeltaSeconds = 0.005f;
inline constexpr float kMaxHistoryDeltaSeconds = 0.35f;

struct Tracker {
    Vector3 lastRoot{};
    Vector3 velocity{};
    std::uint64_t lastMs = 0;
    bool hasRoot = false;
    bool hasVelocity = false;
};

inline bool Finite(const Vector3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline float Length(const Vector3& v) noexcept {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline Vector3 ClampLength(const Vector3& v, float maxLength) noexcept {
    const float length = Length(v);
    if (!(length > maxLength) || !(maxLength > 0.0f)) return v;
    const float factor = maxLength / length;
    return Vector3(v.x * factor, v.y * factor, v.z * factor);
}

inline float ClampLeadSeconds(float seconds) noexcept {
    if (!std::isfinite(seconds)) return kDefaultLeadSeconds;
    return std::clamp(seconds, kMinLeadSeconds, kMaxLeadSeconds);
}

// Updates the per-pawn velocity estimate. The game's Pawn.m_Velocity is used
// when it is valid. Otherwise the velocity comes from the previous root
// position. A short moving average removes frame-to-frame jitter.
inline bool UpdateTracker(Tracker& tracker, const Vector3& root, bool hasRawVelocity,
                          const Vector3& rawVelocity, std::uint64_t nowMs,
                          Vector3& outVelocity) noexcept {
    if (!Finite(root)) {
        tracker.hasRoot = false;
        tracker.hasVelocity = false;
        return false;
    }

    float dt = 0.0f;
    if (tracker.hasRoot && nowMs > tracker.lastMs)
        dt = static_cast<float>(nowMs - tracker.lastMs) / 1000.0f;

    Vector3 measured = rawVelocity;
    bool usable = hasRawVelocity && Finite(measured) && Length(measured) <= kMaxSpeed;

    if (!usable && tracker.hasRoot && dt >= kMinHistoryDeltaSeconds && dt <= kMaxHistoryDeltaSeconds) {
        const Vector3 delta(root.x - tracker.lastRoot.x,
                            root.y - tracker.lastRoot.y,
                            root.z - tracker.lastRoot.z);
        const float speed = Length(delta) / dt;
        if (std::isfinite(speed) && speed <= kMaxSpeed * 2.0f) {
            measured = Vector3(delta.x / dt, delta.y / dt, delta.z / dt);
            usable = Finite(measured);
        } else if (std::isfinite(speed)) {
            // A large jump (teleport or respawn) must not reuse old velocity.
            tracker.hasVelocity = false;
        }
    }

    if (usable) {
        measured = ClampLength(measured, kMaxSpeed);
        if (!tracker.hasVelocity) {
            tracker.velocity = measured;
        } else {
            constexpr float kBlend = 0.4f;
            tracker.velocity = Vector3(
                tracker.velocity.x * (1.0f - kBlend) + measured.x * kBlend,
                tracker.velocity.y * (1.0f - kBlend) + measured.y * kBlend,
                tracker.velocity.z * (1.0f - kBlend) + measured.z * kBlend);
        }
        tracker.hasVelocity = true;
    }

    tracker.lastRoot = root;
    tracker.lastMs = nowMs;
    tracker.hasRoot = true;

    if (!tracker.hasVelocity || !Finite(tracker.velocity)) return false;
    outVelocity = tracker.velocity;
    return Length(outVelocity) >= kMinMovingSpeed;
}

inline bool PredictDelta(const Vector3& velocity, float seconds, Vector3& delta) noexcept {
    if (!Finite(velocity)) return false;
    const float lead = ClampLeadSeconds(seconds);
    delta = ClampLength(Vector3(velocity.x * lead, velocity.y * lead, velocity.z * lead), kMaxLeadDistance);
    return Finite(delta);
}

inline bool PredictPosition(const Vector3& position, const Vector3& velocity,
                            float seconds, Vector3& result) noexcept {
    if (!Finite(position)) return false;
    Vector3 delta;
    if (!PredictDelta(velocity, seconds, delta)) return false;
    result = Vector3(position.x + delta.x, position.y + delta.y, position.z + delta.z);
    return Finite(result);
}

} // namespace enemy_prediction

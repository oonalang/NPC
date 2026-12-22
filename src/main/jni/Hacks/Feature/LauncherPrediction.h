#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include "../../IL2CppSDKGenerator/BasicStructs/Vector3.hpp"

namespace launcher_prediction {
// Dump 1.6.59: Pawn.m_Velocity is 0x334. Offset 0x32C lies inside
// Pawn.m_Acceleration (0x328) and reads the wrong fields.
inline constexpr std::uintptr_t kPawnVelocityOffset = 0x334;
// Dump 1.6.59: WeaponFireComponent.m_AccelSpeed, m_MaxSpeed, m_GravityScale.
inline constexpr std::uintptr_t kAccelSpeedOffset = 0x228;
inline constexpr std::uintptr_t kMaxSpeedOffset = 0x22C;
inline constexpr std::uintptr_t kGravityScaleOffset = 0x230;
inline constexpr float kBaseGravity = 9.81f;
inline constexpr float kPawnTargetSpeedLimit = 25.0f;
inline constexpr float kVehicleTargetSpeedLimit = 80.0f;

inline bool Finite(const Vector3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Pawn velocity is clamped at 25 m/s (the old limit); vehicles such as the
// Jackal fly much faster, so they get a higher sanity limit.
inline bool UsableTargetVelocity(const Vector3& v, bool vehicle) noexcept {
    if (!Finite(v)) return false;
    const float limit = vehicle ? kVehicleTargetSpeedLimit : kPawnTargetSpeedLimit;
    return v.x * v.x + v.y * v.y + v.z * v.z <= limit * limit;
}

// WeaponProjectileSimulator.UpdateVelocity (RVA 0x6EDBC68) subtracts the
// gravity step from velocity.y and then renormalizes the vector to
// min(MaxSpeed, speed + AccelSpeed * dt) every tick. The motion is modelled
// as a launch speed, linear acceleration up to MaxSpeed, and scaled gravity.
struct ProjectileMotion {
    float speed = 0.0f;
    float accel = 0.0f;
    float maxSpeed = 0.0f;
    float gravity = kBaseGravity;
};

inline ProjectileMotion MakeMotion(float launchSpeed, float accelSpeed,
                                   float maxSpeed, float gravityScale) noexcept {
    ProjectileMotion motion;
    if (!std::isfinite(launchSpeed) || launchSpeed <= 2.0f) return motion;
    motion.speed = launchSpeed;
    motion.maxSpeed = launchSpeed;
    if (std::isfinite(maxSpeed) && maxSpeed > 2.0f) motion.maxSpeed = maxSpeed;
    if (motion.speed > motion.maxSpeed) motion.speed = motion.maxSpeed;
    if (std::isfinite(accelSpeed) && accelSpeed > 0.0f)
        motion.accel = std::min(accelSpeed, 500.0f);
    if (std::isfinite(gravityScale) && gravityScale >= 0.0f && gravityScale <= 4.0f)
        motion.gravity = kBaseGravity * gravityScale;
    return motion;
}

inline double DistanceAtTime(const ProjectileMotion& motion, double seconds) noexcept {
    if (!(seconds > 0.0)) return 0.0;
    const double speed = motion.speed;
    if (!(motion.accel > 0.0) || !(motion.maxSpeed > motion.speed))
        return speed * seconds;
    const double accelTime = (motion.maxSpeed - motion.speed) / motion.accel;
    if (seconds <= accelTime)
        return speed * seconds + 0.5 * motion.accel * seconds * seconds;
    const double accelerated = speed * accelTime + 0.5 * motion.accel * accelTime * accelTime;
    return accelerated + motion.maxSpeed * (seconds - accelTime);
}

inline bool InterceptPoint(const Vector3& origin, const Vector3& target,
                           const Vector3& targetVelocity, const ProjectileMotion& motion,
                           Vector3& result) noexcept {
    if (!Finite(origin) || !Finite(target) || !Finite(targetVelocity) ||
        !std::isfinite(motion.speed) || motion.speed <= 2.0f ||
        !std::isfinite(motion.maxSpeed) || motion.maxSpeed < motion.speed ||
        !std::isfinite(motion.accel) || motion.accel < 0.0f ||
        !std::isfinite(motion.gravity) || motion.gravity < 0.0f) return false;

    const Vector3 offset = target - origin;
    const double distanceSquared = static_cast<double>(offset.x) * offset.x +
                                   static_cast<double>(offset.y) * offset.y +
                                   static_cast<double>(offset.z) * offset.z;
    if (!std::isfinite(distanceSquared) || distanceSquared <= 0.000001) return false;

    const double gravityHalf = static_cast<double>(motion.gravity) * 0.5;
    const auto residual = [&](double seconds) noexcept {
        const double x = offset.x + static_cast<double>(targetVelocity.x) * seconds;
        const double y = offset.y + static_cast<double>(targetVelocity.y) * seconds +
                         gravityHalf * seconds * seconds;
        const double z = offset.z + static_cast<double>(targetVelocity.z) * seconds;
        const double traveled = DistanceAtTime(motion, seconds);
        return x * x + y * y + z * z - traveled * traveled;
    };

    constexpr double kMaxFlightSeconds = 6.0;
    constexpr int kScanSteps = 48;
    const double directTime = std::sqrt(distanceSquared) / motion.speed;
    const double step = std::max(kMaxFlightSeconds / kScanSteps,
                                 std::min(0.25, directTime * 0.2));
    double lower = 0.0;
    double upper = 0.0;
    bool found = false;
    for (int scan = 0; scan < kScanSteps && lower < kMaxFlightSeconds; ++scan) {
        upper = std::min(kMaxFlightSeconds, lower + step);
        const double value = residual(upper);
        if (!std::isfinite(value)) return false;
        if (value <= 0.0) {
            found = true;
            break;
        }
        lower = upper;
    }
    if (!found) return false;

    for (int iteration = 0; iteration < 24; ++iteration) {
        const double middle = (lower + upper) * 0.5;
        if (residual(middle) > 0.0) lower = middle;
        else upper = middle;
    }
    const double seconds = (lower + upper) * 0.5;
    result = target + targetVelocity * static_cast<float>(seconds);
    result.y += static_cast<float>(gravityHalf * seconds * seconds);
    return Finite(result);
}

inline bool InterceptPoint(const Vector3& origin, const Vector3& target,
                           const Vector3& targetVelocity, float projectileSpeed,
                           float gravity, Vector3& result) noexcept {
    if (!std::isfinite(projectileSpeed) || projectileSpeed <= 2.0f ||
        !std::isfinite(gravity) || gravity < 0.0f) return false;
    ProjectileMotion motion;
    motion.speed = projectileSpeed;
    motion.maxSpeed = projectileSpeed;
    motion.gravity = gravity;
    return InterceptPoint(origin, target, targetVelocity, motion, result);
}
}

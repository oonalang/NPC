#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "../../IL2CppSDKGenerator/BasicStructs/Vector3.hpp"

namespace launcher_prediction {
inline bool Finite(const Vector3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline bool InterceptPoint(const Vector3& origin, const Vector3& target,
                           const Vector3& targetVelocity, float projectileSpeed,
                           float gravity, Vector3& result) noexcept {
    if (!Finite(origin) || !Finite(target) || !Finite(targetVelocity) ||
        !std::isfinite(projectileSpeed) || projectileSpeed <= 2.0f ||
        !std::isfinite(gravity) || gravity < 0.0f) return false;

    const Vector3 offset = target - origin;
    const double distanceSquared = static_cast<double>(offset.x) * offset.x +
                                   static_cast<double>(offset.y) * offset.y +
                                   static_cast<double>(offset.z) * offset.z;
    if (!std::isfinite(distanceSquared) || distanceSquared <= 0.000001) return false;

    const double speed = projectileSpeed;
    const double gravityHalf = static_cast<double>(gravity) * 0.5;
    const auto residual = [&](double seconds) noexcept {
        const double x = offset.x + static_cast<double>(targetVelocity.x) * seconds;
        const double y = offset.y + static_cast<double>(targetVelocity.y) * seconds +
                         gravityHalf * seconds * seconds;
        const double z = offset.z + static_cast<double>(targetVelocity.z) * seconds;
        const double traveled = speed * seconds;
        return x * x + y * y + z * z - traveled * traveled;
    };

    constexpr double kMaxFlightSeconds = 4.0;
    constexpr int kScanSteps = 48;
    const double directTime = std::sqrt(distanceSquared) / speed;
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

    for (int iteration = 0; iteration < 16; ++iteration) {
        const double middle = (lower + upper) * 0.5;
        if (residual(middle) > 0.0) lower = middle;
        else upper = middle;
    }
    const double seconds = (lower + upper) * 0.5;
    result = target + targetVelocity * static_cast<float>(seconds);
    result.y += static_cast<float>(gravityHalf * seconds * seconds);
    return Finite(result);
}
}

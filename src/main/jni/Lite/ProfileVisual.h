#pragma once
#include <cmath>
namespace profile_visual {
inline int ClampTier(int value) noexcept {
    return value < 0 ? 0 : value > 6 ? 6 : value;
}
inline int ClampMode(int value) noexcept {
    return value == 1 ? 1 : 0;
}
inline int ClampLevel(float value) noexcept {
    if (!std::isfinite(value)) return 1;
    if (value < 1.f) return 1;
    if (value > 500.f) return 500;
    return static_cast<int>(value + 0.5f);
}
inline const char* TierName(int tier) noexcept {
    constexpr const char* names[]{"Rookie","Veteran","Elite","Pro","Master","Grandmaster","Legendary"};
    return names[ClampTier(tier)];
}
inline const char* ModeName(int mode) noexcept {
    return ClampMode(mode) == 1 ? "BR" : "MP";
}
}

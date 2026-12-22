#pragma once

#include <cstdint>
#include <limits>

#include "Init_Hacks.h"

// Wall Shot: raises the wall-penetration limits of WeaponFireComponent_Instant.
// Dump 1.6.59:
//   WeaponFireComponent_Instant.get_MaxThroughWall -> 0xD529DDC (reads 0x3EC)
//   WeaponFireComponent_Instant.IsPenetrate (slot 105) -> 0xD52D448
//   m_MaxThroughWall 0x3EC, m_PVEMaxThroughWall 0x3F0,
//   m_MaxPenetrationDist 0x3F4.
namespace WallShot {

constexpr uintptr_t kMaxThroughWallOffset = 0x3EC;
constexpr uintptr_t kPveMaxThroughWallOffset = 0x3F0;
constexpr uintptr_t kMaxPenetrationDistanceOffset = 0x3F4;

constexpr uintptr_t kGetMaxThroughWallRva = 0xD529DDC;
constexpr uintptr_t kIsPenetrateRva = 0xD52D448;

using GetMaxThroughWallFn = int (*)(void *);
using IsPenetrateFn = bool (*)(void *, void *);

inline GetMaxThroughWallFn OriginalGetMaxThroughWall = nullptr;
inline IsPenetrateFn OriginalIsPenetrate = nullptr;

// Temporarily maxes the wall limits of one component. Not installed on any
// call site; kept for callers that want a scoped override around a fire.
class ScopedOverride {
public:
    explicit ScopedOverride(void *component)
        : component_(component), active_(false),
          originalMaxThroughWall_(0), originalPveMaxThroughWall_(0),
          originalMaxPenetrationDistance_(0.0f) {
        if (!component_ || !Config.ExtraMenu.WallShot) return;

        const uintptr_t base = reinterpret_cast<uintptr_t>(component_);
        auto *maxThroughWall = reinterpret_cast<int *>(base + kMaxThroughWallOffset);
        auto *pveMaxThroughWall = reinterpret_cast<int *>(base + kPveMaxThroughWallOffset);
        auto *maxPenetrationDistance = reinterpret_cast<float *>(base + kMaxPenetrationDistanceOffset);

        originalMaxThroughWall_ = *maxThroughWall;
        originalPveMaxThroughWall_ = *pveMaxThroughWall;
        originalMaxPenetrationDistance_ = *maxPenetrationDistance;

        *maxThroughWall = std::numeric_limits<int>::max();
        *pveMaxThroughWall = std::numeric_limits<int>::max();
        *maxPenetrationDistance = std::numeric_limits<float>::max();
        active_ = true;
    }

    ScopedOverride(const ScopedOverride &) = delete;
    ScopedOverride &operator=(const ScopedOverride &) = delete;

    ~ScopedOverride() {
        if (!active_ || !component_) return;

        const uintptr_t base = reinterpret_cast<uintptr_t>(component_);
        *reinterpret_cast<int *>(base + kMaxThroughWallOffset) = originalMaxThroughWall_;
        *reinterpret_cast<int *>(base + kPveMaxThroughWallOffset) = originalPveMaxThroughWall_;
        *reinterpret_cast<float *>(base + kMaxPenetrationDistanceOffset) = originalMaxPenetrationDistance_;
    }

private:
    void *component_;
    bool active_;
    int originalMaxThroughWall_;
    int originalPveMaxThroughWall_;
    float originalMaxPenetrationDistance_;
};

inline int GetMaxThroughWallHook(void *instance) {
    if (instance && Config.ExtraMenu.WallShot)
        return std::numeric_limits<int>::max();
    if (OriginalGetMaxThroughWall)
        return OriginalGetMaxThroughWall(instance);
    if (!instance) return 0;
    return *reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(instance) + kMaxThroughWallOffset);
}

inline bool IsPenetrateHook(void *instance, void *target) {
    if (instance && target && Config.ExtraMenu.WallShot)
        return true;
    return OriginalIsPenetrate ? OriginalIsPenetrate(instance, target) : false;
}

} // namespace WallShot

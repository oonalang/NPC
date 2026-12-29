#pragma once

#include <cstdint>
#include <limits>

#include "Init_Hacks.h"
#include "../../Runtime/ManagedRead.h"

// Wall Shot: raises the wall-penetration limits of WeaponFireComponent_Instant.
// Dump 1.6.59:
//   WeaponFireComponent_Instant.get_MaxThroughWall -> 0xD529DDC (reads 0x3EC)
//   WeaponFireComponent_Instant.IsPenetrate (slot 105) -> 0xD52D448
//   m_MaxThroughWall 0x3EC, m_PVEMaxThroughWall 0x3F0,
//   m_MaxPenetrationDist 0x3F4.
// get_MaxThroughWall is a tiny field getter; inline-hooking it overwrites the
// setter that follows it. Only IsPenetrate is hooked, and the fire hooks use
// ScopedOverride so the getter returns the raised limits during a shot.
namespace WallShot {

constexpr uintptr_t kMaxThroughWallOffset = 0x3EC;
constexpr uintptr_t kPveMaxThroughWallOffset = 0x3F0;
constexpr uintptr_t kMaxPenetrationDistanceOffset = 0x3F4;

constexpr uintptr_t kIsPenetrateRva = 0xD52D448;

using IsPenetrateFn = bool (*)(void *, void *);

inline IsPenetrateFn OriginalIsPenetrate = nullptr;

// Temporarily maxes the wall limits of one component for the duration of a
// fire call. The field values are validated with a fault-safe read before
// any write.
class ScopedOverride {
public:
    explicit ScopedOverride(void *component)
        : component_(component), active_(false),
          originalMaxThroughWall_(0), originalPveMaxThroughWall_(0),
          originalMaxPenetrationDistance_(0.0f) {
        if (!component_ || !Config.ExtraMenu.WallShot) return;

        const uintptr_t base = reinterpret_cast<uintptr_t>(component_);
        if (!managed_read::Read(base, kMaxThroughWallOffset, originalMaxThroughWall_) ||
            !managed_read::Read(base, kPveMaxThroughWallOffset, originalPveMaxThroughWall_) ||
            !managed_read::Read(base, kMaxPenetrationDistanceOffset, originalMaxPenetrationDistance_))
            return;

        *reinterpret_cast<int *>(base + kMaxThroughWallOffset) = std::numeric_limits<int>::max();
        *reinterpret_cast<int *>(base + kPveMaxThroughWallOffset) = std::numeric_limits<int>::max();
        *reinterpret_cast<float *>(base + kMaxPenetrationDistanceOffset) = std::numeric_limits<float>::max();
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

inline bool IsPenetrateHook(void *instance, void *target) {
    if (instance && target && Config.ExtraMenu.WallShot)
        return true;
    return OriginalIsPenetrate ? OriginalIsPenetrate(instance, target) : false;
}

} // namespace WallShot

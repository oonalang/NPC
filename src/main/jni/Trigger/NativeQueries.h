#pragma once

#include "TriggerRuntime.h"
#include "WorldQuery.h"
#include "TargetFov.h"
#include <cstdint>

namespace PhantomTrigger {
struct AutoTrackContext {
    std::uintptr_t base, match, pawn;
    float fov;
    TrackingTargets targets;
    std::uint64_t nowMillis;
};
std::uintptr_t NativeAutoTrackPawn(std::uintptr_t base) noexcept;
std::uintptr_t NativeAutoTrackTarget(const AutoTrackContext& context) noexcept;




bool BuildNativeRay(std::uintptr_t base, ViewRay& ray,
                    float& normalizedX, float& normalizedY, bool sampleViewport = true) noexcept;



std::uintptr_t NativeLauncherTargetInFov(std::uintptr_t base, std::uintptr_t match,
    std::uintptr_t pawn, float fov, TrackingTargets targets) noexcept;
bool NativeLauncherTargetEligible(std::uintptr_t base, std::uintptr_t match, std::uintptr_t pawn,
    std::uintptr_t target, float fov, TrackingTargets targets) noexcept;
bool NativeLauncherTargetPoint(std::uintptr_t base, std::uintptr_t match,
    std::uintptr_t target, Point3& point) noexcept;


class NativeTargetQueries final : public TargetQueries {
public:
    NativeTargetQueries(std::uintptr_t base, std::uintptr_t match,
                        std::uintptr_t pawn,WorldQueryPreference* preference=nullptr) noexcept
        : base_(base), match_(match), pawn_(pawn),preference_(preference) {}

    bool TraceBody(const ContextIdentity&, const ViewRay&, BodyHit&) noexcept override;
    Occlusion CheckWorld(const ContextIdentity&, const ViewRay&, const BodyHit&) noexcept override;
    Occlusion CheckSmoke(const ContextIdentity&, const ViewRay&, const BodyHit&) noexcept override;

private:
    std::uintptr_t base_;
    std::uintptr_t match_;
    std::uintptr_t pawn_;
    WorldQueryPreference* preference_;
    std::uintptr_t tracedTarget_ = 0;
    std::uintptr_t tracedCollider_ = 0;
};
}

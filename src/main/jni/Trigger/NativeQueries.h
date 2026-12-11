#pragma once

#include "TriggerRuntime.h"
#include "WorldQuery.h"
#include <cstdint>

namespace PhantomTrigger {



bool BuildNativeRay(std::uintptr_t base, ViewRay& ray,
                    float& normalizedX, float& normalizedY, bool sampleViewport = true) noexcept;

// ESP visibility: is a solid wall between a point (usually the camera) and
// the target point? Reuses the same world trace as CheckWorld. Returns
// false (not visible) only when a blocker is found well before the target.
// Any unknown result returns true (visible), so the set ESP color is kept.
bool EspWorldVisible(std::uintptr_t base, const Point3& from, const Point3& to) noexcept;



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

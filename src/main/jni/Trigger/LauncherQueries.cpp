#include "NativeQueries.h"
#include "../Runtime/ManagedRead.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>

namespace PhantomTrigger {
namespace {
using Address=std::uintptr_t;
using Object=void*;
using Method=const void*;
constexpr std::size_t MaximumPawnCount=512;
template<class Function> Function Bind(Address base,Address rva) noexcept {
    return reinterpret_cast<Function>(base+rva);
}
template<class Value> Value Read(Address object,std::size_t offset) noexcept {
    Value value{};managed_read::Read(object,offset,value);return value;
}
bool Finite(Point3 point) noexcept {
    return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
}
struct NativeCamera {
    Address base;
    Object object;
    explicit NativeCamera(Address library) noexcept : base(library),
        object(base?Bind<Object(*)(Object,Method)>(base,0x52D5CDC)(nullptr,nullptr):nullptr) {}
    bool IsValid() const noexcept { return object!=nullptr; }
    Point3 ScreenPoint(Point3 center) const noexcept {
        return Bind<Point3(*)(Object,Point3,Method)>(base,0x52D5AC8)(object,center,nullptr);
    }
};
bool Alive(Address pawn,Address* head=nullptr) noexcept {
    std::array<unsigned char,0x558> bytes{};
    if(!managed_read::Copy(pawn,bytes.data(),bytes.size()) || bytes[0x550]!=1) return false;
    Address info=0;
    std::memcpy(&info,bytes.data()+0x78,sizeof(info));
    if(head) std::memcpy(head,bytes.data()+0x310,sizeof(*head));
    const float health = Read<float>(info, 0x34);
    return info && std::isfinite(health) && health > 0;
}

template<std::size_t Maximum=MaximumPawnCount>
struct ObjectList : managed_read::ListSnapshot<Maximum> {
    Address At(int index) const noexcept {
        return index>=0 && static_cast<std::size_t>(index)<this->count?this->entries[index]:0;
    }
};
template<std::size_t Maximum=MaximumPawnCount>
ObjectList<Maximum> Objects(Address list) noexcept {
    ObjectList<Maximum> result;
    result.Capture(list);
    return result;
}
bool EnemyMember(Address match, Address pawn) noexcept {
    return match && Objects(Read<Address>(match, 0x178)).Contains(pawn);
}
ObjectList<4096> Vehicles(Address match) noexcept {
    return Objects<4096>(Read<Address>(match, 0x1A0));
}
struct VehicleContext {
    Address pawn=0;
    int camp=0;
    bool valid=false;
    std::array<Address,3> occupied{};
    ObjectList<> friends;
    VehicleContext(Address match,Address local) : pawn(local) {
        const auto info=Read<Address>(pawn,0x78);
        valid=info && managed_read::Read(info,0x58,camp) && managed_read::Read(pawn,0x340,occupied);
        friends=Objects(Read<Address>(match,0x170));
    }
};
bool VehicleEligible(Address base, const VehicleContext& context, Address vehicle) noexcept {
    if (!context.valid || !vehicle || std::find(context.occupied.begin(),context.occupied.end(),vehicle)!=context.occupied.end()) return false;
    const auto info = Read<Address>(vehicle, 0x78);
    const auto camp = Read<int>(info, 0x58);
    if (!info || (camp > 0 && camp == context.camp)) return false;
    if (!Bind<bool(*)(Object, Method)>(base, 0x670D614)(reinterpret_cast<Object>(vehicle), nullptr)) return false;
    const auto seats = Read<Address>(vehicle, 0x2E0);
    if (!seats) return true;
    const auto count = Read<std::uint64_t>(seats, 0x18);
    if (count > 4096) return false;
    for (std::uint64_t i = 0; i < count; ++i) {
        const auto seat = Read<Address>(seats, 0x20 + i * sizeof(Address));
        const auto rider = Read<Address>(seat, 0x30), remote = Read<Address>(seat, 0x58);
        if (rider == context.pawn || remote == context.pawn || context.friends.Contains(rider) || context.friends.Contains(remote)) return false;
    }
    return true;
}

bool NativePawnPoint(Address base, Address pawn, Point3& point) noexcept {
    point = {};
    const auto bone = Read<Address>(pawn, 0x310);
    if (!base || !bone) return false;
    point = Bind<Point3(*)(Object, Method)>(base, 0x532DF40)(reinterpret_cast<Object>(bone), nullptr);
    return Finite(point);
}

}

bool NativeLauncherTargetPoint(Address base, Address match, Address target, Point3& point) noexcept {
    if (!base || !match || !target) return false;
    if(EnemyMember(match,target)) return NativePawnPoint(base,target,point);
    if (Vehicles(match).Contains(target)) {
        point = Bind<Point3(*)(Object, Method)>(base, 0x6700AF4)(reinterpret_cast<Object>(target), nullptr);
        return Finite(point);
    }
    return false;
}

bool NativeLauncherTargetEligible(Address base, Address match, Address pawn, Address target,
                                 float fov, TrackingTargets targets) noexcept {
    if (!base || !match || !pawn || !target || target == pawn) return false;
    const bool player=IncludesTarget(targets,TrackingTargets::Players) && EnemyMember(match,target);
    const bool vehicle=!player && IncludesTarget(targets,TrackingTargets::Vehicles) && Vehicles(match).Contains(target);
    if (vehicle) {
        if (!IncludesTarget(targets, TrackingTargets::Vehicles) || !VehicleEligible(base, VehicleContext(match,pawn), target)) return false;
    } else if (!player || !Alive(target)) return false;
    Point3 point{};
    if(vehicle) point=Bind<Point3(*)(Object, Method)>(base,0x6700AF4)(reinterpret_cast<Object>(target),nullptr);
    else if(!NativePawnPoint(base,target,point)) return false;
    if(!Finite(point)) return false;
    NativeCamera camera(base);
    if (!camera.IsValid()) return false;
    const auto center = camera.ScreenPoint({.5f, .5f, 0});
    const auto screen = Bind<Point3(*)(Object, Point3, Method)>(base, 0x52D5820)(camera.object, point, nullptr);
    return std::isfinite(ProjectedTargetDistance(screen, center, fov));
}

Address NativeAutoTrackPawn(Address base) noexcept {
    if (!base) return 0;
    const auto pawn=Bind<Address(*)(Object,Method)>(base,0x8012814)(nullptr,nullptr);
    return pawn?pawn:Bind<Address(*)(Object,Method)>(base,0x8016060)(nullptr,nullptr);
}

Address NativeAutoTrackTarget(const AutoTrackContext& context) noexcept {
    struct Cache {
        AutoTrackContext context{};
        Address target = 0;
        bool valid = false;
    };
    static thread_local Cache cache;
    const auto& previous = cache.context;
    const bool sameContext = cache.valid && context.base == previous.base && context.match == previous.match &&
        context.pawn == previous.pawn && context.fov == previous.fov && context.targets == previous.targets;
    const bool fresh = sameContext && context.nowMillis >= previous.nowMillis && context.nowMillis - previous.nowMillis < 16;
    if (fresh && (!cache.target || NativeLauncherTargetEligible(context.base, context.match, context.pawn,
            cache.target, context.fov, context.targets))) return cache.target;
    cache.context = context;
    cache.target = NativeLauncherTargetInFov(context.base, context.match, context.pawn, context.fov, context.targets);
    cache.valid = true;
    return cache.target;
}

Address NativeLauncherTargetInFov(Address base, Address match, Address pawn, float fov,
                                 TrackingTargets targets) noexcept {
    if (!base || !match || !pawn || !std::isfinite(fov) || fov < 0) return 0;
    NativeCamera camera(base);
    if (!camera.IsValid()) return 0;
    const auto center = camera.ScreenPoint({.5f, .5f, 0});
    if (!Finite(center)) return 0;
    Address closest = 0;
    double distance = std::numeric_limits<double>::infinity();
    const auto scan = [&](const auto& list, const VehicleContext* vehicles) {
        for (std::size_t i = 0; i < list.count; ++i) {
            const auto target = list.At(i);
            Point3 point{};
            if (vehicles) {
                if (!VehicleEligible(base, *vehicles, target)) continue;
                point = Bind<Point3(*)(Object, Method)>(base, 0x6700AF4)(reinterpret_cast<Object>(target), nullptr);
            } else {
                Address head=0;
                if(target==pawn || !Alive(target,&head) || !head) continue;
                point=Bind<Point3(*)(Object, Method)>(base,0x532DF40)(reinterpret_cast<Object>(head),nullptr);
            }
            if (!Finite(point)) continue;
            const auto screen = Bind<Point3(*)(Object, Point3, Method)>(base, 0x52D5820)(camera.object, point, nullptr);
            const double offset = ProjectedTargetDistance(screen, center, fov);
            if (offset < distance) {
                closest = target;
                distance = offset;
            }
        }
    };
    if (IncludesTarget(targets, TrackingTargets::Players)) scan(Objects(Read<Address>(match, 0x178)), nullptr);
    if (IncludesTarget(targets, TrackingTargets::Vehicles)) {
        const VehicleContext context(match,pawn);
        scan(Vehicles(match), &context);
    }
    return closest;
}

}

#include "LocalEffects.h"
#include "../../Security/Access.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <cmath>
#include <mutex>
#include <unordered_map>

namespace local_effects {
namespace {
using Flash=void(*)(Address,int,float,float,float,Method);
using Tick=void(*)(Address,float,Method);
using Refresh=void(*)(Address,Method);
constexpr Address flashRva=0x5564744,smokeColorRva=0xA80B964,smokeTickRva=0x6EC2814;
constexpr Address smokePlayRva=0x6EC2630,smokeDestroyRva=0x6EC36D4,oxygenRva=0x9AF7808;
constexpr Address entrypoints[]{flashRva,smokeColorRva,smokeTickRva,smokePlayRva,smokeDestroyRva,oxygenRva,
    0x8012814,0x52DAEC4,0x534EF08,0x534EF70,0x55508A0,0x55508CC};
Flash originalFlash=nullptr;
Tick originalSmokeColor=nullptr,originalSmokeTick=nullptr,originalOxygen=nullptr;
Refresh originalSmokePlay=nullptr,originalSmokeDestroy=nullptr;
Functions functions;
Address verifiedBase=0;
std::atomic<bool> ready{false};
std::array<bool,6> installed{};
std::mutex installMutex,stateMutex;
struct SmokeState {Address effect,transform;Vec3 native;};
std::unordered_map<Address,SmokeState> smokeStates;
constexpr std::size_t smokeLimit=256;

unsigned Options() {
    return ready.load(std::memory_order_acquire) && license::Allows(license::Capability::Features)
        ? requested.load(std::memory_order_acquire) : 0;
}
bool Valid(Vec3 value) {return std::isfinite(value.x)&&std::isfinite(value.y)&&std::isfinite(value.z);}
bool Zero(Vec3 value) {return value.x==0.f&&value.y==0.f&&value.z==0.f;}
void Forget(Address projectile) {
    std::lock_guard<std::mutex> lock(stateMutex);
    smokeStates.erase(projectile);
}
void SmokeVisual(Address projectile) {
    const bool hide=(Options()&2u)!=0;
    if(!hide) {
        std::lock_guard<std::mutex> lock(stateMutex);
        if(smokeStates.find(projectile)==smokeStates.end()) return;
    }
    Address effect=0,native=0;
    if(!managed_read::Read(projectile,0xA8,effect) || !effect ||
        !managed_read::Read(effect,0x10,native) || !native) {Forget(projectile);return;}
    const auto transform=functions.transform(effect,nullptr);
    if(!transform) {Forget(projectile);return;}
    const auto current=functions.scale(transform,nullptr);
    if(!Valid(current)) return;
    Vec3 target=current;
    bool write=false;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        auto found=smokeStates.find(projectile);
        if(found!=smokeStates.end() && (found->second.effect!=effect || found->second.transform!=transform)) {
            smokeStates.erase(found);found=smokeStates.end();
        }
        if(hide) {
            if(found==smokeStates.end()) {
                if(smokeStates.size()>=smokeLimit || Zero(current)) return;
                found=smokeStates.emplace(projectile,SmokeState{effect,transform,current}).first;
            } else if(!Zero(current)) found->second.native=current;
            target={0.f,0.f,0.f};write=!Zero(current);
        } else if(found!=smokeStates.end()) {
            // Use only the fresh effect/transform reached through the live
            // projectile. Preserve a different scale written by the game.
            if(Zero(current)) {target=found->second.native;write=true;}
            smokeStates.erase(found);
        }
    }
    if(write) functions.setScale(transform,target,nullptr);
}
void Flashbang(Address pawn,int weapon,float white,float alpha,float intensity,Method method) {
    if((Options()&1u) && pawn && functions.localPawn(0,nullptr)==pawn)
        white=alpha=intensity=0.f;
    if(originalFlash) originalFlash(pawn,weapon,white,alpha,intensity,method);
}
void SmokeColor(Address effect,float alpha,Method method) {
    if(Options()&2u) alpha=0.f;
    if(originalSmokeColor) originalSmokeColor(effect,alpha,method);
}
void SmokeTick(Address projectile,float delta,Method method) {
    if(originalSmokeTick) originalSmokeTick(projectile,delta,method);
    if(projectile) SmokeVisual(projectile);
}
void SmokePlay(Address projectile,Method method) {
    if(originalSmokePlay) originalSmokePlay(projectile,method);
    if(projectile) SmokeVisual(projectile);
}
void SmokeDestroy(Address projectile,Method method) {
    Forget(projectile);
    if(originalSmokeDestroy) originalSmokeDestroy(projectile,method);
}
struct DrainScope {
    Address owner=0;
    float native=0.f;
    bool changed=false;
    explicit DrainScope(Address component) : owner(component) {
        if(!managed_read::Read(owner,0x60,native) || !std::isfinite(native) || native<0.f) return;
        const float zero=0.f;
        changed=managed_read::Copy(reinterpret_cast<Address>(&zero),reinterpret_cast<void*>(owner+0x60),sizeof(zero));
    }
    ~DrainScope() {
        float current=0.f;
        if(changed && managed_read::Read(owner,0x60,current) && current==0.f)
            managed_read::Copy(reinterpret_cast<Address>(&native),reinterpret_cast<void*>(owner+0x60),sizeof(native));
    }
};
void Oxygen(Address component,float delta,Method method) {
    Address pawn=0;
    bool local=false,underwater=false;
    if(!(Options()&4u) || !managed_read::Read(component,0xD0,local) || !local ||
        !managed_read::Read(component,0xCA,underwater) || !underwater ||
        !managed_read::Read(component,0xA0,pawn) || !pawn || functions.localPawn(0,nullptr)!=pawn) {
        if(originalOxygen) originalOxygen(component,delta,method);
        return;
    }
    DrainScope drain(component);
    if(drain.changed) {
        const float maximum=functions.maxOxygen(pawn,nullptr);
        if(std::isfinite(maximum) && maximum>0.f && maximum<1000000.f)
            functions.setOxygen(pawn,maximum,nullptr);
    }
    if(originalOxygen) originalOxygen(component,delta,method);
}
}
bool Ready() noexcept {return ready.load(std::memory_order_acquire);}
bool Install(Address base,const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installMutex);
    if(Ready()) return base==verifiedBase;
    if(!base || !requested.load(std::memory_order_acquire) ||
        !license::Allows(license::Capability::Features) || (verifiedBase && verifiedBase!=base)) return false;
    if(!verifiedBase) {
        const char* failure=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base,entrypoints,std::size(entrypoints),failure)) return false;
        functions=bindings?*bindings:Functions{
            reinterpret_cast<Address(*)(Address,Method)>(base+0x8012814),
            reinterpret_cast<Address(*)(Address,Method)>(base+0x52DAEC4),
            reinterpret_cast<Vec3(*)(Address,Method)>(base+0x534EF08),
            reinterpret_cast<void(*)(Address,Vec3,Method)>(base+0x534EF70),
            reinterpret_cast<float(*)(Address,Method)>(base+0x55508A0),
            reinterpret_cast<void(*)(Address,float,Method)>(base+0x55508CC)};
        if(!functions.localPawn || !functions.transform || !functions.scale || !functions.setScale ||
            !functions.maxOxygen || !functions.setOxygen) return false;
        verifiedBase=base;
    }
    struct Hook {Address rva;void* replacement;void** original;};
    const Hook hooks[]{
        {flashRva,reinterpret_cast<void*>(&Flashbang),reinterpret_cast<void**>(&originalFlash)},
        {smokeColorRva,reinterpret_cast<void*>(&SmokeColor),reinterpret_cast<void**>(&originalSmokeColor)},
        {smokeTickRva,reinterpret_cast<void*>(&SmokeTick),reinterpret_cast<void**>(&originalSmokeTick)},
        {smokePlayRva,reinterpret_cast<void*>(&SmokePlay),reinterpret_cast<void**>(&originalSmokePlay)},
        {smokeDestroyRva,reinterpret_cast<void*>(&SmokeDestroy),reinterpret_cast<void**>(&originalSmokeDestroy)},
        {oxygenRva,reinterpret_cast<void*>(&Oxygen),reinterpret_cast<void**>(&originalOxygen)}};
    bool complete=true;
    for(std::size_t i=0;i<installed.size();++i) {
        if(!installed[i]) installed[i]=DobbyHook(reinterpret_cast<void*>(base+hooks[i].rva),hooks[i].replacement,
            hooks[i].original)==0 && *hooks[i].original;
        complete=complete&&installed[i];
    }
    ready.store(complete,std::memory_order_release);
    return complete;
}
}

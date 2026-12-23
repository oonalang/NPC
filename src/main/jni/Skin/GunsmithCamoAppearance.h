#pragma once
#include "../System/Hooks/GunsmithCamos.h"
#include "../Runtime/ManagedRead.h"
#include <map>
namespace gunsmith_camo_appearance {
static_assert(offsetof(WeaponSkinFields,CamoID)==0xC);
static_assert(offsetof(WeaponSkinFields,ColorSubID)==0x10);
static_assert(offsetof(WeaponSkinFields,WeaponID)==0x18);
static_assert(offsetof(WeaponCamosFields,CamoItemID)==8);
template<class T> struct Patch {T native{},shown{};};
struct Pair {int camo=0,color=0;bool operator==(const Pair& b)const{return camo==b.camo&&color==b.color;}};
inline std::map<unsigned,Patch<int>> weaponChanges;
inline std::map<unsigned,Patch<Pair>> skinChanges;
inline void Tick(std::uint64_t context=0) {
    static std::uint64_t applied=~std::uint64_t{0},appliedContext=~std::uint64_t{0};
    static std::size_t weaponCount=0,skinCount=0;
    static bool retry=false;
    static auto nextRetry=std::chrono::steady_clock::time_point{};
    const auto now=std::chrono::steady_clock::now();
    const auto revision=gunsmith_camos::Revision();
    std::unique_lock<std::mutex> lock(g_dataMutex,std::try_to_lock);
    if(!lock.owns_lock()) return;
    if(applied==revision && appliedContext==context && weaponCount==weaponConfInstance.size() && skinCount==weaponSkinConfigInstance.size() && (!retry || now<nextRetry)) return;
    using managed_read::Read;
    using managed_read::Copy;
    const auto write=[](void* object,std::size_t offset,const auto& value) {
        return Copy(reinterpret_cast<std::uintptr_t>(&value),static_cast<unsigned char*>(object)+offset,sizeof(value));
    };
    for(void* object:weaponConfInstance) {
        WeaponConfFields fields{};
        if(!Read(reinterpret_cast<std::uintptr_t>(object),0x20,fields)) continue;
        auto found=weaponChanges.find(fields.ID);
        if(found!=weaponChanges.end() && fields.DefWeaponSkinID==found->second.shown)
            write(object,0x20+offsetof(WeaponConfFields,DefWeaponSkinID),found->second.native);
    }
    for(void* object:weaponSkinConfigInstance) {
        WeaponSkinFields fields{};
        if(!Read(reinterpret_cast<std::uintptr_t>(object),0x10,fields)) continue;
        auto found=skinChanges.find(fields.ID);
        if(found!=skinChanges.end() && Pair{fields.CamoID,fields.ColorSubID}==found->second.shown)
            write(object,0x10+offsetof(WeaponSkinFields,CamoID),found->second.native);
    }
    weaponChanges.clear();skinChanges.clear();
    bool missing=false;
    if(gunsmith_camos::Enabled() && gunsmith_camos::Ready()) for(const auto& selection:gunsmith_camos::Choices()) {
        bool valid=false;
        if(selection.active) {
            for(void* object:weaponCamosConfigInstance) {
                WeaponCamosFields fields{};
                if(Read(reinterpret_cast<std::uintptr_t>(object),0x10,fields) && fields.CamoItemID==selection.camo &&
                    (fields.BelongWeaponID==0 || static_cast<unsigned>(fields.BelongWeaponID)==selection.base)) {valid=true;break;}
            }
        } else {
            for(void* object:weaponConfInstance) {
                WeaponConfFields fields{};
                if(Read(reinterpret_cast<std::uintptr_t>(object),0x20,fields) && fields.ID==selection.camo &&
                    (fields.BaseWeaponId==0 || fields.BaseWeaponId==selection.base)) {valid=true;break;}
            }
        }
        if(!valid) {missing=true;continue;}
        if(selection.active) for(void* object:weaponSkinConfigInstance) {
            WeaponSkinFields fields{};
            if(!Read(reinterpret_cast<std::uintptr_t>(object),0x10,fields) ||
                (fields.WeaponID!=selection.base && fields.WeaponID!=selection.weapon)) continue;
            const Pair shown{static_cast<int>(selection.camo),0};
            if(write(object,0x10+offsetof(WeaponSkinFields,CamoID),shown))
                skinChanges.emplace(fields.ID,Patch<Pair>{{fields.CamoID,fields.ColorSubID},shown});
        }
        else for(void* object:weaponConfInstance) {
            WeaponConfFields fields{};
            if(!Read(reinterpret_cast<std::uintptr_t>(object),0x20,fields) ||
                (fields.ID!=selection.base && fields.ID!=selection.weapon)) continue;
            const int shown=static_cast<int>(selection.camo);
            if(write(object,0x20+offsetof(WeaponConfFields,DefWeaponSkinID),shown))
                weaponChanges.emplace(fields.ID,Patch<int>{fields.DefWeaponSkinID,shown});
        }
    }
    applied=revision;appliedContext=context;retry=missing;nextRetry=now+std::chrono::milliseconds(500);
    weaponCount=weaponConfInstance.size();skinCount=weaponSkinConfigInstance.size();
}
}

#include "GunsmithCamos.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <atomic>
#include <map>
#include <mutex>

namespace gunsmith_camos {
namespace {
using StateFn=int(*)(Address,Address,unsigned,unsigned,unsigned,int,Method);
using RowFn=void(*)(Address,Address,Method);
using ButtonFn=void(*)(Address,Method);
using EquippedFn=unsigned(*)(Address,Address,Method);
constexpr Address stateRva=0x7FB6A98,operationRva=0x7FBFF94;
constexpr Address equipRva=0x7FBACF0,unequipRva=0x7FBB454,equippedRva=0x7FB62B0;
constexpr Address entries[]{stateRva,operationRva,equipRva,unequipRva,equippedRva,
    0x516BC24,0x33F0164,0x7FA505C,0x7FA58A4,0x8CD17EC};
[[maybe_unused]] constexpr std::array<std::array<unsigned char,16>,5> prefixes{{
    {{0xfe,0x67,0xbc,0xa9,0xf8,0x5f,0x1,0xa9,0xf6,0x57,0x2,0xa9,0xf4,0x4f,0x3,0xa9}},
    {{0x13,0xa8,0x55,0x61,0xb3,0x19,0x59,0x2f,0x10,0x9c,0x59,0xa0,0x70,0x19,0x19,0x2c}},
    {{0xfe,0x4f,0xbf,0xa9,0xf3,0x3,0x0,0xaa,0x0,0xc9,0x8a,0x52,0x20,0x0,0xa0,0x72}},
    {{0xfe,0x4f,0xbf,0xa9,0xf3,0x3,0x0,0xaa,0x60,0xc9,0x8a,0x52,0x20,0x0,0xa0,0x72}},
    {{0xff,0x43,0x2,0xd1,0xfe,0x57,0x7,0xa9,0xf4,0x4f,0x8,0xa9,0xd5,0xa7,0x3,0xb0}}
}};
std::atomic<bool> wanted{false},ready{false};
std::atomic<std::uint64_t> revision{0};
std::map<unsigned,Choice> choices;
std::mutex selectionMutex,installationMutex;
Functions functions;
StateFn originalState=nullptr;
RowFn originalOperation=nullptr;
ButtonFn originalEquip=nullptr,originalUnequip=nullptr;
EquippedFn originalEquipped=nullptr;
Address verifiedBase=0;
std::array<bool,5> installed{};

template<class T> bool Write(Address object,std::size_t offset,T value) {
    return object && managed_read::Copy(reinterpret_cast<Address>(&value),reinterpret_cast<void*>(object+offset),sizeof(value));
}
bool ReadChoice(Address controller,Choice& choice) {
    Address param=0,row=0,data=0,config=0;
    unsigned state=0;
    if(!functions.weaponIds || !functions.usesCamoId ||
        !managed_read::Read(controller,0x90,param) || !param ||
        !managed_read::Read(controller,0xF8,row) || !managed_read::Read(row,0x24,state) ||
        (state&~7u) || !managed_read::Read(row,0x28,data) ||
        !managed_read::Read(data,0x18,choice.camo) || !choice.camo ||
        !managed_read::Read(data,0x20,config) || !config) return false;
    functions.weaponIds(param,&choice.base,&choice.weapon,nullptr);
    if(!choice.base || choice.base>0x7FFFFFFFu || choice.weapon>0x7FFFFFFFu || choice.camo>0x7FFFFFFFu) return false;
    if(!choice.weapon) choice.weapon=choice.base;
    choice.active=functions.usesCamoId(data,nullptr);
    return choice.active || (choice.camo!=choice.base && choice.camo!=choice.weapon);
}
int State(Address controller,Address data,unsigned equipped,unsigned weapon,unsigned base,int type,Method method) {
    const int native=originalState?originalState(controller,data,equipped,weapon,base,type,method):1;
    unsigned id=0;
    if(!Enabled() || !Ready() || !managed_read::Read(data,0x18,id) || !id || id==base || id==weapon) return native;
    unsigned shownEquipped=equipped;
    {
        std::lock_guard<std::mutex> lock(selectionMutex);
        const auto found=choices.find(base);
        if(found!=choices.end()) shownEquipped=found->second.camo;
    }
    return (native&~7) | (id==shownEquipped?4:2);
}
void Operation(Address controller,Address row,Method method) {
    Address shown=row;
    if(Enabled() && Ready() && functions.clone && functions.barrier) {
        unsigned state=0,id=0;
        Address data=0;
        if(managed_read::Read(row,0x24,state) && managed_read::Read(row,0x28,data) &&
            managed_read::Read(data,0x18,id) && id) {
            const auto copy=functions.clone(row,nullptr);
            const auto item=functions.clone(data,nullptr);
            if(copy && copy!=row && item && item!=data && Write(item,0x14,true) &&
                Write(copy,0x24,(state&~7u)|((state&6u)?(state&6u):2u)) && Write(copy,0x28,item)) {
                functions.barrier(copy+0x28);
                shown=copy;
            }
        }
    }
    if(originalOperation) originalOperation(controller,shown,method);
}
void Equip(Address controller,Method method) {
    if(!Enabled() || !Ready()) {
        Address row=0,data=0;unsigned state=0;bool unlocked=true;
        if(Ready() && managed_read::Read(controller,0xF8,row) && managed_read::Read(row,0x24,state) &&
            managed_read::Read(row,0x28,data) && managed_read::Read(data,0x14,unlocked) && !unlocked && (state&6u)) {
            if(functions.refresh) functions.refresh(controller,nullptr);
            return;
        }
        if(originalEquip) originalEquip(controller,method);
        return;
    }
    Choice selected;
    if(!ReadChoice(controller,selected)) return;
    {
        std::lock_guard<std::mutex> lock(selectionMutex);
        choices[selected.base]=selected;
    }
    revision.fetch_add(1,std::memory_order_release);
    if(functions.refresh) functions.refresh(controller,nullptr);
}
void Unequip(Address controller,Method method) {
    if(!Enabled() || !Ready()) {
        Address row=0,data=0,param=0,selector=0;
        bool unlocked=true;
        unsigned state=0,id=0,base=0,weapon=0;
        bool stale=false;
        if(Ready() && managed_read::Read(controller,0xF8,row) && managed_read::Read(row,0x28,data) &&
            managed_read::Read(data,0x14,unlocked)) {
            stale=!unlocked;
            if(functions.weaponIds && managed_read::Read(row,0x24,state) && (state&4u) &&
                managed_read::Read(data,0x18,id) && managed_read::Read(controller,0x90,param) && param) {
                functions.weaponIds(param,&base,&weapon,nullptr);
                bool local=false;
                {
                    std::lock_guard<std::mutex> lock(selectionMutex);
                    const auto found=choices.find(base);
                    local=found!=choices.end() && found->second.camo==id;
                }
                if(local && (!managed_read::Read(controller,0x110,selector) || !selector ||
                    !originalEquipped || originalEquipped(selector,param,nullptr)!=id)) stale=true;
            }
        }
        if(stale) {if(functions.refresh) functions.refresh(controller,nullptr);return;}
        if(originalUnequip) originalUnequip(controller,method);
        return;
    }
    Address param=0;
    unsigned base=0,weapon=0;
    if(!functions.weaponIds || !managed_read::Read(controller,0x90,param) || !param) return;
    functions.weaponIds(param,&base,&weapon,nullptr);
    if(!base) return;
    {
        std::lock_guard<std::mutex> lock(selectionMutex);
        choices.erase(base);
    }
    revision.fetch_add(1,std::memory_order_release);
    if(functions.refresh) functions.refresh(controller,nullptr);
}
unsigned Equipped(Address controller,Address param,Method method) {
    if(Enabled() && Ready() && functions.weaponIds && param) {
        unsigned base=0,weapon=0;
        functions.weaponIds(param,&base,&weapon,nullptr);
        std::lock_guard<std::mutex> lock(selectionMutex);
        const auto found=choices.find(base);
        if(found!=choices.end()) return found->second.camo;
    }
    return originalEquipped?originalEquipped(controller,param,method):0;
}
}
void Enable(bool value) noexcept {
    if(wanted.exchange(value,std::memory_order_acq_rel)!=value) revision.fetch_add(1,std::memory_order_release);
}
bool Requested() noexcept {return wanted.load(std::memory_order_acquire);}
bool Enabled() noexcept {return wanted.load(std::memory_order_acquire) && license::Allows(license::Capability::Features);}
bool Ready() noexcept {return ready.load(std::memory_order_acquire);}
std::uint64_t Revision() noexcept {return (revision.load(std::memory_order_acquire)<<2)|(Enabled()?1u:0u)|(Ready()?2u:0u);}
std::vector<Choice> Choices() {
    std::lock_guard<std::mutex> lock(selectionMutex);
    std::vector<Choice> result;
    for(const auto& entry:choices) result.push_back(entry.second);
    return result;
}
bool Restore(const std::vector<Choice>& values) {
    if(values.size()>1000) return false;
    std::map<unsigned,Choice> next;
    for(const auto& value:values) {
        if(!value.base || !value.weapon || !value.camo || value.base>0x7FFFFFFFu || value.weapon>0x7FFFFFFFu || value.camo>0x7FFFFFFFu || (!value.active && (value.camo==value.base || value.camo==value.weapon)) || !next.emplace(value.base,value).second) return false;
    }
    {
        std::lock_guard<std::mutex> lock(selectionMutex);
        choices=std::move(next);
    }
    revision.fetch_add(1,std::memory_order_release);
    return true;
}
bool Install(Address base,const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(Ready()) return base==verifiedBase;
    if(!base || !Enabled() || (verifiedBase && verifiedBase!=base)) return false;
    if(!verifiedBase) {
        const char* failure=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base,entries,std::size(entries),failure)) return false;
        functions=bindings?*bindings:Functions{
            reinterpret_cast<Address(*)(Address,Method)>(base+0x516BC24),
            reinterpret_cast<void(*)(Address)>(base+0x33F0164),
            reinterpret_cast<void(*)(Address,unsigned*,unsigned*,Method)>(base+0x7FA505C),
            reinterpret_cast<bool(*)(Address,Method)>(base+0x7FA58A4),
            reinterpret_cast<void(*)(Address,Method)>(base+0x8CD17EC)};
        if(!functions.clone || !functions.barrier || !functions.weaponIds || !functions.usesCamoId || !functions.refresh) return false;
        verifiedBase=base;
    }
    struct Hook{Address rva;void* replacement;void** original;};
    const Hook hooks[]{
        {stateRva,reinterpret_cast<void*>(State),reinterpret_cast<void**>(&originalState)},
        {operationRva,reinterpret_cast<void*>(Operation),reinterpret_cast<void**>(&originalOperation)},
        {equipRva,reinterpret_cast<void*>(Equip),reinterpret_cast<void**>(&originalEquip)},
        {unequipRva,reinterpret_cast<void*>(Unequip),reinterpret_cast<void**>(&originalUnequip)},
        {equippedRva,reinterpret_cast<void*>(Equipped),reinterpret_cast<void**>(&originalEquipped)}};
    bool complete=true;
    for(std::size_t i=0;i<installed.size();++i) {
#ifdef __ANDROID__
        if(!installed[i]) {
            std::array<unsigned char,16> code{};
            if(!managed_read::Copy(base+hooks[i].rva,code.data(),code.size()) || code!=prefixes[i]) {complete=false;continue;}
        }
#endif
        if(!installed[i]) installed[i]=DobbyHook(reinterpret_cast<void*>(base+hooks[i].rva),hooks[i].replacement,hooks[i].original)==0 && *hooks[i].original;
        complete=complete&&installed[i];
    }
    ready.store(complete,std::memory_order_release);
    return complete;
}
}

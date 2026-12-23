#include "ProfileDisplay.h"
#include "ProfileRank.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Lite/ProfileVisual.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include <string>

namespace profile_display {
namespace {
using Method=const void*;
using IntGetter=int(*)(Address,Method);

constexpr Address rvaStringAllocator=0x51B8078;
constexpr Address rvaLevel=0x5BA2CD0;
constexpr std::size_t localNameField=0x68, localPictureField=0x1F0, localLevelsField=0x250, localLevelOffset=0x14;
constexpr std::uintptr_t entrypoints[]{rvaStringAllocator,0x5143724,0x5292CFC,rvaLevel};

std::atomic<bool> levelWanted{false},nameWanted{false};
std::atomic<int> level{350};
std::atomic<int> nameIndex{0};
std::atomic<unsigned> nameHash{0};
std::array<std::array<char,40>,2> nameSlots{};
std::atomic<Address> builtName{0};
std::atomic<unsigned> builtNameHash{0};
std::atomic<Status> status{Status::Waiting};
std::atomic<Address> baseAddress{0};
std::atomic<std::uint64_t> roomRevision{0};
std::mutex nameMutex;
std::mutex localMutex;

StringAllocator allocateString=nullptr;
ByteEncoder encodeBytes=nullptr;
IntGetter originalLevel=nullptr;
std::mutex installationMutex;

struct LocalPatch {
    Address store=0,name=0,picture=0,levels=0;
    int level=0;
    bool hasName=false,hasPicture=false,hasLevel=false;
};
LocalPatch localPatch;

template<class T> void LocalWrite(Address address,T value) noexcept {
    if(address) std::memcpy(reinterpret_cast<void*>(address),&value,sizeof(value));
}
void* BuildName();

void RestoreLocalLocked() noexcept {
    if(!localPatch.store) return;
    if(localPatch.hasName) LocalWrite(localPatch.store+localNameField,localPatch.name);
    if(localPatch.hasPicture) LocalWrite(localPatch.store+localPictureField,localPatch.picture);
    if(localPatch.hasLevel && localPatch.levels) LocalWrite(localPatch.levels+localLevelOffset,localPatch.level);
    localPatch={};
}

void ApplyFields(Address instance) noexcept {
    std::lock_guard<std::mutex> lock(localMutex);
    const bool allowed=license::Allows(license::Capability::Features);
    const bool wantLevel=allowed && levelWanted.load(std::memory_order_acquire);
    const bool wantName=allowed && nameWanted.load(std::memory_order_acquire);
    if(!instance || (!wantLevel && !wantName)) {RestoreLocalLocked();return;}
    if(localPatch.store && localPatch.store!=instance) RestoreLocalLocked();
    localPatch.store=instance;
    if(wantName) {
        const unsigned hash=nameHash.load(std::memory_order_relaxed);
        if(hash!=builtNameHash.load(std::memory_order_relaxed)) {
            const auto built=reinterpret_cast<Address>(BuildName());
            builtName.store(built,std::memory_order_relaxed);
            builtNameHash.store(hash,std::memory_order_relaxed);
        }
        const auto shown=builtName.load(std::memory_order_relaxed);
        if(shown) {
            if(!localPatch.hasName) {
                Address native=0;
                if(managed_read::Read(instance,localNameField,native)) {
                    localPatch.name=native;localPatch.hasName=true;
                }
            }
            if(localPatch.hasName) LocalWrite(instance+localNameField,shown);
        } else if(localPatch.hasName) {
            LocalWrite(instance+localNameField,localPatch.name);localPatch.hasName=false;
        }
    } else if(localPatch.hasName) {
        LocalWrite(instance+localNameField,localPatch.name);localPatch.hasName=false;
    }
    profile_copy::Entry target{};
    const Address picture=allowed && profile_copy::Selected(target) ? target.picture : 0;
    if(picture) {
        if(!localPatch.hasPicture) {
            Address native=0;
            if(managed_read::Read(instance,localPictureField,native)) {
                localPatch.picture=native;localPatch.hasPicture=true;
            }
        }
        if(localPatch.hasPicture) LocalWrite(instance+localPictureField,picture);
    } else if(localPatch.hasPicture) {
        LocalWrite(instance+localPictureField,localPatch.picture);localPatch.hasPicture=false;
    }
    if(wantLevel) {
        Address levels=0;
        if(managed_read::Read(instance,localLevelsField,levels) && levels) {
            if(!localPatch.hasLevel || localPatch.levels!=levels) {
                int native=0;
                if(managed_read::Read(levels,localLevelOffset,native)) {
                    localPatch.levels=levels;localPatch.level=native;localPatch.hasLevel=true;
                }
            }
            if(localPatch.hasLevel) LocalWrite(levels+localLevelOffset,level.load(std::memory_order_relaxed));
        }
    } else if(localPatch.hasLevel && localPatch.levels) {
        LocalWrite(localPatch.levels+localLevelOffset,localPatch.level);localPatch.hasLevel=false;
    }
}

int Level(Address instance,Method method) {
    if(instance) ApplyFields(instance);
    if(levelWanted.load(std::memory_order_acquire) && license::Allows(license::Capability::Features))
        return level.load(std::memory_order_relaxed);
    return originalLevel?originalLevel(instance,method):1;
}


void* AllocateUnits(const char16_t* units,int length) {
    if(!allocateString || !units || length<=0 || length>=78) return nullptr;
    void* replacement=allocateString(nullptr,length,nullptr);
    int allocatedLength=0;
    if(!replacement || !managed_read::Read(reinterpret_cast<Address>(replacement),0x10,allocatedLength) ||
        allocatedLength!=length) return nullptr;
    return managed_read::Copy(reinterpret_cast<Address>(units),
        static_cast<unsigned char*>(replacement)+0x14,
        static_cast<std::size_t>(length+1)*sizeof(char16_t))?replacement:nullptr;
}

void* BuildName() {
    std::array<char,40> slot;
    {
        std::lock_guard<std::mutex> lock(nameMutex);
        slot=nameSlots[static_cast<std::size_t>(nameIndex.load(std::memory_order_acquire))];
    }
    char text[40]{};
    std::memcpy(text,slot.data(),39);
    if(!text[0]) return nullptr;
    std::array<char16_t,80> units{};
    int count=0;
    const auto* bytes=reinterpret_cast<const unsigned char*>(text);
    std::size_t index=0;
    while(bytes[index] && count<76) {
        const auto sequence=bytes[index]<0x80 ? std::size_t{1} :
            profile_visual::Utf8Sequence(bytes+index,sizeof(text)-index);
        if(!sequence) {++index;continue;}
        unsigned code=sequence==1 ? bytes[index] : sequence==2 ? (bytes[index]&0x1Fu) :
            sequence==3 ? (bytes[index]&0x0Fu) : (bytes[index]&0x07u);
        for(std::size_t part=1;part<sequence;++part) code=(code<<6)|(bytes[index+part]&0x3Fu);
        index+=sequence;
        if(code>=0x10000u) {
            code-=0x10000u;
            units[static_cast<std::size_t>(count++)]=static_cast<char16_t>(0xD800u+(code>>10));
            units[static_cast<std::size_t>(count++)]=static_cast<char16_t>(0xDC00u+(code&0x3FFu));
        } else units[static_cast<std::size_t>(count++)]=static_cast<char16_t>(code);
    }
    return AllocateUnits(units.data(),count);
}

#ifdef __ANDROID__
Address EncodeName(Address name,Method) {
    const auto base=baseAddress.load(std::memory_order_acquire);
    using GetEncoding=Address(*)(Address,Method);
    using GetBytes=Address(*)(Address,Address,Method);
    const auto encoding=reinterpret_cast<GetEncoding>(base+0x5143724)(0,nullptr);
    return encoding?reinterpret_cast<GetBytes>(base+0x5292CFC)(encoding,name,nullptr):0;
}
#endif
}

void Publish(bool mp,int mpPoints,bool br,int brPoints,bool showLevel,int shownLevel,
             bool showName,const char* text) noexcept {
    profile_rank::Publish(mp,mpPoints,br,brPoints);
    const bool oldLevel=levelWanted.exchange(showLevel,std::memory_order_acq_rel);
    if(shownLevel<1) shownLevel=1;
    if(shownLevel>500) shownLevel=500;
    const int oldValue=level.exchange(shownLevel,std::memory_order_acq_rel);
    const bool oldName=nameWanted.exchange(showName,std::memory_order_acq_rel);
    unsigned hash=2166136261u;
    if(text) for(const char* ch=text;*ch;++ch) hash=(hash^static_cast<unsigned char>(*ch))*16777619u;
    const bool changedName=hash!=nameHash.load(std::memory_order_relaxed);
    if(changedName) {
        std::lock_guard<std::mutex> lock(nameMutex);
        const int previous=nameIndex.load(std::memory_order_relaxed);
        char copied[40]{};
        profile_visual::CopyName(copied,std::string(text?text:""));
        auto& slot=nameSlots[static_cast<std::size_t>(previous^1)];
        slot.fill(0);
        std::memcpy(slot.data(),copied,sizeof(copied));
        nameIndex.store(previous^1,std::memory_order_release);
        nameHash.store(hash,std::memory_order_relaxed);
    }
    if((!showLevel && !showName) || !license::Allows(license::Capability::Features)) {
        std::lock_guard<std::mutex> lock(localMutex);
        RestoreLocalLocked();
    }
    if(changedName || oldLevel!=showLevel || oldValue!=shownLevel || oldName!=showName)
        roomRevision.fetch_add(1,std::memory_order_release);
}

bool RoomRequested() noexcept {
    return levelWanted.load(std::memory_order_acquire) || nameWanted.load(std::memory_order_acquire);
}
std::uint64_t RoomRevision() noexcept {
    return (roomRevision.load(std::memory_order_acquire)<<1) |
        (license::Allows(license::Capability::Features)?1u:0u);
}
int RoomLevel(int native) noexcept {
    return levelWanted.load(std::memory_order_acquire) && license::Allows(license::Capability::Features)
        ? level.load(std::memory_order_acquire) : native;
}
Address RoomName(Address native) {
    if(status.load(std::memory_order_acquire)!=Status::Ready ||
        !nameWanted.load(std::memory_order_acquire) || !license::Allows(license::Capability::Features)) return native;
    const auto name=reinterpret_cast<Address>(BuildName());
    return name?name:native;
}
Address RoomNameBytes(Address native) {
    const auto name=RoomName(0);
    if(!name || !encodeBytes) return native;
    const auto bytes=encodeBytes(name,nullptr);
    return bytes?bytes:native;
}
Address RoomLevelText(int native) {
    const int shown=RoomLevel(native);
    if(shown==native || status.load(std::memory_order_acquire)!=Status::Ready) return 0;
    std::array<char16_t,12> units{};
    int count=0;
    for(const char digit:std::to_string(shown)) units[static_cast<std::size_t>(count++)]=static_cast<char16_t>(digit);
    return reinterpret_cast<Address>(AllocateUnits(units.data(),count));
}

Status State() noexcept {
    const auto rankState=profile_rank::State();
    const bool room=RoomRequested();
    if((profile_rank::Requested() || profile_copy::Requested() || room) && rankState!=Status::Ready) return rankState;
    const auto roomState=status.load(std::memory_order_acquire);
    if(room && roomState!=Status::Ready) return roomState;
    if(profile_streak::Requested()) return profile_streak::Ready()?Status::Ready:Status::Waiting;
    return room?roomState:rankState;
}

bool NeedsInstall() noexcept {
    return profile_streak::Requested() || profile_rank::Requested() || profile_copy::Requested() ||
        levelWanted.load(std::memory_order_acquire) || nameWanted.load(std::memory_order_acquire);
}

const char* StatusText() noexcept {
    if((profile_rank::Requested() || profile_copy::Requested()) && (profile_rank::State()!=Status::Ready ||
        (!levelWanted.load(std::memory_order_acquire) && !nameWanted.load(std::memory_order_acquire)) ||
        status.load(std::memory_order_acquire)==Status::Ready)) return profile_rank::StatusText();
    if(!levelWanted.load(std::memory_order_acquire) && !nameWanted.load(std::memory_order_acquire))
        return "Native profile display.";
    switch(status.load(std::memory_order_acquire)) {
        case Status::Ready: return "Profile hook ready. Open the profile to refresh.";
        case Status::Unsupported: return "This game build is not supported.";
        case Status::HookFailed: return "Game display hook failed.";
        default: return "Waiting for the game to load.";
    }
}

bool Install(Address requested,StringAllocator allocator,ByteEncoder encoder) noexcept {
    if(!requested || !NeedsInstall()) return false;
    const bool rankReady=(!profile_rank::Requested() && !profile_copy::Requested() && !RoomRequested()) || profile_rank::Install(requested);
    const bool streakReady=!profile_streak::Requested() || profile_streak::Install(requested);
    if(!levelWanted.load(std::memory_order_acquire) && !nameWanted.load(std::memory_order_acquire))
        return rankReady && streakReady;
    std::lock_guard<std::mutex> lock(installationMutex);
    if(status.load(std::memory_order_acquire)==Status::Ready)
        return rankReady && streakReady && requested==baseAddress.load(std::memory_order_relaxed);
    if(!requested || (baseAddress.load(std::memory_order_relaxed) &&
        baseAddress.load(std::memory_order_relaxed)!=requested)) return false;
    if(!baseAddress.load(std::memory_order_relaxed)) {
        const char* failure=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateGameModule(requested,entrypoints,
            sizeof(entrypoints)/sizeof(entrypoints[0]),failure)) {
            const bool unsupported=failure && std::strcmp(failure,"Unsupported game library build ID")==0;
            status.store(unsupported?Status::Unsupported:Status::Waiting,std::memory_order_release);
            return false;
        }
        baseAddress.store(requested,std::memory_order_relaxed);
    }
    if(!allocateString) {
        if(allocator) allocateString=allocator;
#ifdef __ANDROID__
        else allocateString=reinterpret_cast<StringAllocator>(requested+rvaStringAllocator);
#endif
    }
    if(!encodeBytes) {
        if(encoder) encodeBytes=encoder;
#ifdef __ANDROID__
        else encodeBytes=EncodeName;
#endif
    }
    if(!originalLevel) {
        if(DobbyHook(reinterpret_cast<void*>(requested+rvaLevel),reinterpret_cast<void*>(&Level),
            reinterpret_cast<void**>(&originalLevel))!=0 || !originalLevel) {
            status.store(Status::HookFailed,std::memory_order_release);
            return false;
        }
    }
    status.store(Status::Ready,std::memory_order_release);
    roomRevision.fetch_add(1,std::memory_order_release);
    return rankReady && streakReady;
}
}

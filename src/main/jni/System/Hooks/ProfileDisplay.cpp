#include "ProfileDisplay.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Lite/ProfileVisual.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>

namespace profile_display {
namespace {
using Method=const void*;
using IntGetter=int(*)(Address,Method);
using StringGetter=void*(*)(Address,Method);
using StringAllocator=void*(*)(void*,int,const void*);
using ConfigLookup=void*(*)(int,int);

constexpr Address rvaLevel=0x5BA2CD0;
constexpr Address rvaNickName=0x5BA40A8;
constexpr Address rvaLadderScore=0x5BA5FFC;
constexpr Address rvaBrLadderScore=0x5BA603C;
constexpr Address rvaLadderRank=0x5BA5FEC;
constexpr Address rvaBrLadderRank=0x5BA602C;
constexpr Address rvaMpConfigLookup=0x8149224;
constexpr Address rvaBrConfigLookup=0xA2FB584;
constexpr Address rvaStringAllocator=0x51B8078;
constexpr int mpLevelOffset=0x28;
constexpr int brLevelOffset=0x24;

constexpr std::uintptr_t entrypoints[]{
    rvaLevel,rvaNickName,rvaLadderScore,rvaBrLadderScore,rvaLadderRank,rvaBrLadderRank,
    rvaMpConfigLookup,rvaBrConfigLookup,rvaStringAllocator};

std::atomic<bool> rankWanted{false},levelWanted{false},nameWanted{false};
std::atomic<int> mode{0},points{0},level{350};
std::atomic<int> nameIndex{0};
std::atomic<unsigned> nameHash{0};
std::array<std::array<char,40>,2> nameSlots{};
std::atomic<Status> status{Status::Waiting};
std::atomic<Address> baseAddress{0};
std::atomic<int> rankCacheScore{-1},rankCacheLevel{-1};
std::atomic<int> brRankCacheScore{-1},brRankCacheLevel{-1};

Address base=0;
StringAllocator allocateString=nullptr;
IntGetter originalLevel=nullptr,originalLadderScore=nullptr,originalBrLadderScore=nullptr,
    originalLadderRank=nullptr,originalBrLadderRank=nullptr;
StringGetter originalNickName=nullptr;
std::mutex installationMutex;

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
    const auto slot=nameSlots[static_cast<std::size_t>(nameIndex.load(std::memory_order_acquire))];
    char text[40]{};
    std::memcpy(text,slot.data(),39);
    if(!text[0]) return nullptr;
    std::array<char16_t,80> units{};
    int count=0;
    const auto* bytes=reinterpret_cast<const unsigned char*>(text);
    std::size_t index=0;
    while(bytes[index] && count<76) {
        const auto sequence=profile_visual::Utf8Sequence(bytes+index,sizeof(text)-index);
        if(!sequence) {++index;continue;}
        unsigned code=sequence==2 ? (bytes[index]&0x1Fu) : sequence==3 ? (bytes[index]&0x0Fu) : (bytes[index]&0x07u);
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

int ResolveRankLevel(int rankMode,int score) {
    int offset=0;
    Address lookupRva=0;
    if(rankMode==1) {offset=brLevelOffset;lookupRva=rvaBrConfigLookup;}
    else {offset=mpLevelOffset;lookupRva=rvaMpConfigLookup;}
    auto& cachedScore=rankMode==1 ? brRankCacheScore : rankCacheScore;
    auto& cachedLevel=rankMode==1 ? brRankCacheLevel : rankCacheLevel;
    if(cachedScore.load(std::memory_order_relaxed)==score) return cachedLevel.load(std::memory_order_relaxed);
    void* config=nullptr;
    const auto lookup=reinterpret_cast<ConfigLookup>(base+lookupRva);
    if(lookup) config=lookup(score,0);
    int found=0;
    if(config) managed_read::Read(reinterpret_cast<Address>(config),static_cast<std::size_t>(offset),found);
    cachedLevel.store(found>0?found:-1,std::memory_order_relaxed);
    cachedScore.store(score,std::memory_order_relaxed);
    return found>0?found:-1;
}

int Level(Address instance,Method method) {
    if(levelWanted.load(std::memory_order_acquire)) return level.load(std::memory_order_relaxed);
    return originalLevel?originalLevel(instance,method):1;
}

void* NickName(Address instance,Method method) {
    void* native=originalNickName?originalNickName(instance,method):nullptr;
    if(!nameWanted.load(std::memory_order_acquire)) return native;
    void* replacement=BuildName();
    return replacement?replacement:native;
}

int LadderScore(Address instance,Method method) {
    if(rankWanted.load(std::memory_order_acquire)&&mode.load(std::memory_order_relaxed)==0)
        return points.load(std::memory_order_relaxed);
    return originalLadderScore?originalLadderScore(instance,method):0;
}

int BrLadderScore(Address instance,Method method) {
    if(rankWanted.load(std::memory_order_acquire)&&mode.load(std::memory_order_relaxed)==1)
        return points.load(std::memory_order_relaxed);
    return originalBrLadderScore?originalBrLadderScore(instance,method):0;
}

int LadderRank(Address instance,Method method) {
    if(rankWanted.load(std::memory_order_acquire)&&mode.load(std::memory_order_relaxed)==0) {
        const int found=ResolveRankLevel(0,points.load(std::memory_order_relaxed));
        if(found>0) return found;
    }
    return originalLadderRank?originalLadderRank(instance,method):0;
}

int BrLadderRank(Address instance,Method method) {
    if(rankWanted.load(std::memory_order_acquire)&&mode.load(std::memory_order_relaxed)==1) {
        const int found=ResolveRankLevel(1,points.load(std::memory_order_relaxed));
        if(found>0) return found;
    }
    return originalBrLadderRank?originalBrLadderRank(instance,method):0;
}
}

void Publish(bool rank,int rankMode,int rankPoints,bool showLevel,int shownLevel,
             bool showName,const char* text) noexcept {
    rankWanted.store(rank,std::memory_order_release);
    mode.store(rankMode==1?1:0,std::memory_order_relaxed);
    if(rankPoints<0) rankPoints=0;
    if(rankPoints>MaxPoints) rankPoints=MaxPoints;
    points.store(rankPoints,std::memory_order_relaxed);
    levelWanted.store(showLevel,std::memory_order_release);
    if(shownLevel<1) shownLevel=1;
    if(shownLevel>500) shownLevel=500;
    level.store(shownLevel,std::memory_order_relaxed);
    nameWanted.store(showName,std::memory_order_release);
    unsigned hash=2166136261u;
    if(text) for(const char* ch=text;*ch;++ch) hash=(hash^static_cast<unsigned char>(*ch))*16777619u;
    if(hash!=nameHash.load(std::memory_order_relaxed)) {
        const int previous=nameIndex.load(std::memory_order_relaxed);
        char copied[40]{};
        profile_visual::CopyName(copied,std::string(text?text:""));
        auto& slot=nameSlots[static_cast<std::size_t>(previous^1)];
        slot.fill(0);
        std::memcpy(slot.data(),copied,sizeof(copied));
        nameIndex.store(previous^1,std::memory_order_release);
        nameHash.store(hash,std::memory_order_relaxed);
    }
}

Status State() noexcept {return status.load(std::memory_order_acquire);}

bool NeedsInstall() noexcept {
    return rankWanted.load(std::memory_order_acquire) || levelWanted.load(std::memory_order_acquire) ||
        nameWanted.load(std::memory_order_acquire);
}

const char* StatusText() noexcept {
    switch(status.load(std::memory_order_acquire)) {
        case Status::Ready: return "In-game rank, level and name display active.";
        case Status::Unsupported: return "This game build is not supported.";
        case Status::HookFailed: return "Game display hook failed.";
        default: return "Waiting for the game to load.";
    }
}

bool Install(Address requested) noexcept {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(status.load(std::memory_order_acquire)==Status::Ready) return requested==baseAddress.load(std::memory_order_relaxed);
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
        base=requested;
    }
    if(!allocateString) {
#ifdef __ANDROID__
        allocateString=reinterpret_cast<StringAllocator>(base+rvaStringAllocator);
#else
        allocateString=nullptr;
#endif
    }
    struct Hook { Address rva; void* replacement; void** original; };
    const Hook hooks[]{
        {rvaLevel,reinterpret_cast<void*>(&Level),reinterpret_cast<void**>(&originalLevel)},
        {rvaNickName,reinterpret_cast<void*>(&NickName),reinterpret_cast<void**>(&originalNickName)},
        {rvaLadderScore,reinterpret_cast<void*>(&LadderScore),reinterpret_cast<void**>(&originalLadderScore)},
        {rvaBrLadderScore,reinterpret_cast<void*>(&BrLadderScore),reinterpret_cast<void**>(&originalBrLadderScore)},
        {rvaLadderRank,reinterpret_cast<void*>(&LadderRank),reinterpret_cast<void**>(&originalLadderRank)},
        {rvaBrLadderRank,reinterpret_cast<void*>(&BrLadderRank),reinterpret_cast<void**>(&originalBrLadderRank)},
    };
    bool ready=true;
    for(const auto& hook: hooks) {
        if(*hook.original) continue;
        if(DobbyHook(reinterpret_cast<void*>(base+hook.rva),hook.replacement,hook.original)!=0 || !*hook.original)
            ready=false;
    }
    status.store(ready?Status::Ready:Status::HookFailed,std::memory_order_release);
    return ready;
}
}

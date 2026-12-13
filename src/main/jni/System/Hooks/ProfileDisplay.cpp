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
using StringAllocator=void*(*)(void*,int,const void*);
using ConfigLookup=void*(*)(int,int);

// RVAs from Dump 1.6.59 (libunity.so). Only get_PlayerCurrentLevel is hooked:
// the other getters are 8 bytes long (load field; return), so a 16-byte hook
// patch would overwrite the setter that follows each of them. The level
// getter is ~392 bytes, which is safe to patch. It also receives the
// LocalPlayerDataStore instance, so rank points, rank level and name are
// applied by writing the backing fields the 8-byte getters read.
constexpr Address rvaLevel=0x5BA2CD0;
// LadderScoreAwardConfig.GetLadderRankInfoByLadderScore(score, seasonNo=0)
constexpr Address rvaMpConfigLookup=0x8149224;
// BRLadderScoreAwardConfig.GetLadderRankInfoByLadderScore(score, seasonNo)
constexpr Address rvaBrConfigLookup=0xA2FB474;
constexpr Address rvaStringAllocator=0x51B8078;
// LocalPlayerDataStore backing fields (Dump 1.6.59)
constexpr std::size_t nickNameField=0x68;    // m_PlayerNickName
constexpr std::size_t mpRankField=0x26C;     // m_LadderRank
constexpr std::size_t mpScoreField=0x270;    // m_LadderScore
constexpr std::size_t brRankField=0x27C;     // m_BRLadderRank
constexpr std::size_t brScoreField=0x280;    // m_BrLadderScore
constexpr int mpLevelOffset=0x28;            // LadderScoreAwardConfig.Level
constexpr int brLevelOffset=0x24;            // BRLadderScoreAwardConfig.Level

constexpr std::uintptr_t entrypoints[]{
    rvaLevel,rvaMpConfigLookup,rvaBrConfigLookup,rvaStringAllocator};

std::atomic<bool> rankWanted{false},levelWanted{false},nameWanted{false};
std::atomic<int> mode{0},points{0},level{350};
std::atomic<int> nameIndex{0};
std::atomic<unsigned> nameHash{0};
std::array<std::array<char,40>,2> nameSlots{};
std::atomic<Status> status{Status::Waiting};
std::atomic<Address> baseAddress{0};
std::atomic<int> rankCacheScore{-1},rankCacheLevel{-1};
std::atomic<int> brRankCacheScore{-1},brRankCacheLevel{-1};
std::atomic<void*> builtName{nullptr};
std::atomic<unsigned> builtNameHash{0};

Address base=0;
StringAllocator allocateString=nullptr;
IntGetter originalLevel=nullptr;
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

// The instance is the game's own `this` pointer, alive for this call.
void ApplyFields(Address instance) {
    auto* fields=reinterpret_cast<unsigned char*>(instance);
    if(rankWanted.load(std::memory_order_acquire)) {
        const int shown=points.load(std::memory_order_relaxed);
        if(mode.load(std::memory_order_relaxed)==1) {
            std::memcpy(fields+brScoreField,&shown,sizeof(shown));
            const int found=ResolveRankLevel(1,shown);
            if(found>0) std::memcpy(fields+brRankField,&found,sizeof(found));
        } else {
            std::memcpy(fields+mpScoreField,&shown,sizeof(shown));
            const int found=ResolveRankLevel(0,shown);
            if(found>0) std::memcpy(fields+mpRankField,&found,sizeof(found));
        }
    }
    if(nameWanted.load(std::memory_order_acquire)) {
        const unsigned hash=nameHash.load(std::memory_order_relaxed);
        if(hash!=builtNameHash.load(std::memory_order_relaxed)) {
            void* built=BuildName();
            if(built) {
                builtName.store(built,std::memory_order_relaxed);
                builtNameHash.store(hash,std::memory_order_relaxed);
            }
        }
        void* shown=builtName.load(std::memory_order_relaxed);
        if(shown) std::memcpy(fields+nickNameField,&shown,sizeof(shown));
    }
}

int Level(Address instance,Method method) {
    if(instance) ApplyFields(instance);
    if(levelWanted.load(std::memory_order_acquire)) return level.load(std::memory_order_relaxed);
    return originalLevel?originalLevel(instance,method):1;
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
    if(!originalLevel) {
        if(DobbyHook(reinterpret_cast<void*>(base+rvaLevel),reinterpret_cast<void*>(&Level),
            reinterpret_cast<void**>(&originalLevel))!=0 || !originalLevel) {
            status.store(Status::HookFailed,std::memory_order_release);
            return false;
        }
    }
    status.store(Status::Ready,std::memory_order_release);
    return true;
}
}

#include "ProfileInvite.h"
#include "../../Security/Access.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>

// Only UI callbacks are intercepted. Message fields, sender records, room
// restrictions and native eligibility predicates are never changed.
namespace profile_invite {
namespace {
using Configure = void(*)(Address, Address, Address, Address, bool, Method);
using FilterConfigure = void(*)(Address, Address, Address, bool, Address, Method);
using SetLimit = void(*)(Address, Address, Address, Address, Method);
constexpr Address configureRva = 0x6119ADC, quickRva = 0x6127094;
constexpr Address filterRva = 0x61387A0, limitRva = 0x613A370;
constexpr Address entrypoints[]{configureRva, quickRva, filterRva, limitRva,
    0x7CB64B8, 0x8149224, 0x8149334, 0x7CB8164, 0x814917C,
    0xCF27E80, 0x52E8EEC, 0x60BFE00, 0x60E4364, 0xCF35930};
[[maybe_unused]] constexpr std::array<std::array<unsigned char,16>,4> prefixes{{
    {{0xff,0x83,0x05,0xd1,0xeb,0x2b,0x0e,0x6d,0xe9,0x23,0x0f,0x6d,0xfd,0x7b,0x10,0xa9}},
    {{0xff,0x83,0x01,0xd1,0xea,0x0b,0x00,0xfd,0xe9,0xa3,0x01,0x6d,0xfe,0x17,0x00,0xf9}},
    {{0xfe,0x5f,0xbd,0xa9,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0xf6,0x03,0x00,0xaa}},
    {{0xfe,0x5f,0xbd,0xa9,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0x37,0x9b,0x04,0xd0}}
}};
Configure originalConfigure = nullptr, originalQuick = nullptr;
FilterConfigure originalFilter = nullptr;
SetLimit originalLimit = nullptr;
Functions functions;
Address verifiedBase = 0;
std::atomic<bool> ready{false};
std::mutex installMutex;
std::array<bool,4> installed{};
thread_local bool applying = false;

struct FilterContext;
thread_local FilterContext* filterContext = nullptr;
struct FilterContext {
    Address cell;
    unsigned mask = 0;
    FilterContext* previous;
    explicit FilterContext(Address owner) : cell(owner), previous(filterContext) { filterContext=this; }
    ~FilterContext() { filterContext=previous; }
};

Address LiveAssist(Address, Method) {
    // GetLadderRankLimit_Legacy loads this SPVPLadderSystemAssist type reference
    // at 0xB6FC45C..488, then its static Instance at static_fields +0.
    // Do not initialize or modify the singleton from the preview.
    Address slot=0, type=0, fields=0, instance=0;
    if (!managed_read::Read(verifiedBase,0xE9DC108,slot) ||
        !managed_read::Read(slot,0,type) || !managed_read::Read(type,0x78,fields) ||
        !managed_read::Read(fields,0,instance)) return 0;
    return instance;
}
bool Live(Address object) {
    Address native=0;
    return managed_read::Read(object,0x10,native) && native;
}
bool SameText(Address a, Address b) {
    if (a && a==b) return true;
    int left=0,right=0;
    if (!managed_read::Read(a,0x10,left) || !managed_read::Read(b,0x10,right) ||
        left<=0 || left!=right || left>256) return false;
    std::array<char16_t,256> x{},y{};
    return managed_read::Copy(a+0x14,x.data(),left*sizeof(char16_t)) &&
        managed_read::Copy(b+0x14,y.data(),left*sizeof(char16_t)) &&
        std::memcmp(x.data(),y.data(),left*sizeof(char16_t))==0;
}
struct Card {
    Address minLabel=0,maxLabel=0,minIcon=0,maxIcon=0,table=0;
};
bool ReadCard(Address cell, bool filter, Card& card) {
    if (!managed_read::Read(cell,filter?0xD0:0x110,card.minLabel) ||
        !managed_read::Read(cell,filter?0xD8:0x120,card.maxLabel) ||
        !managed_read::Read(cell,filter?0xC0:0x118,card.minIcon) ||
        !managed_read::Read(cell,filter?0xC8:0x128,card.maxIcon) ||
        !Live(card.minLabel) || !Live(card.maxLabel) || !Live(card.minIcon) || !Live(card.maxIcon)) return false;
    if (!filter) managed_read::Read(cell,0x130,card.table);
    return true;
}
void Apply(Address cell, Address message, bool filter) {
    if (!Ready() || applying || !license::Allows(license::Capability::Features)) return;
    Address sender=0;
    std::uint64_t player=0;
    unsigned oldLower=0,oldUpper=0;
    bool brOnly=false;
    if (!managed_read::Read(message,0x128,sender) || !managed_read::Read(sender,0x278,player) ||
        !player || !managed_read::Read(message,0x80,oldLower) || !oldLower ||
        !managed_read::Read(message,0x7C,oldUpper) || oldUpper<oldLower || oldUpper>1024 ||
        !managed_read::Read(message,0x1A,brOnly) || brOnly) return;
    if (!filter) {
        Address container=0;
        std::uint64_t shownPlayer=0;
        if (!managed_read::Read(cell,0x168,shownPlayer) || shownPlayer!=player ||
            !managed_read::Read(cell,0x108,container) || !Live(container) ||
            !functions.active(container,nullptr)) return;
    }
    Card card;
    profile_rank::InviteSelection selected;
    if (!ReadCard(cell,filter,card) || !functions.selection(player,selected)) return;
    if (filter) {
        Address currentMessage=0;
        if (!managed_read::Read(cell,0x120,currentMessage) || currentMessage!=message) return;
    }
    struct Applying { Applying(){applying=true;} ~Applying(){applying=false;} } scope;
    const auto season=functions.season(selected.store,nullptr);
    if (!season || season>0x7FFFFFFFu) return;
    const auto nativeLower=functions.byLevel(0,static_cast<int>(oldLower),static_cast<int>(season),nullptr);
    const auto nativeUpper=functions.byLevel(0,static_cast<int>(oldUpper),static_cast<int>(season),nullptr);
    Address nativeLowerIcon=0,nativeUpperIcon=0;
    if (!managed_read::Read(nativeLower,0x48,nativeLowerIcon) ||
        !managed_read::Read(nativeUpper,0x48,nativeUpperIcon) ||
        !SameText(functions.spriteName(card.minIcon,nullptr),nativeLowerIcon) ||
        !SameText(functions.spriteName(card.maxIcon,nullptr),nativeUpperIcon)) return;
    const auto config=functions.byPoints(0,selected.points,static_cast<int>(season),nullptr);
    int rank=0,lower=0,upper=0;
    if (!managed_read::Read(config,0x28,rank) || rank<=0) return;
    const auto assist=functions.assist(0,nullptr);
    const auto limits=assist?functions.limits(assist,rank,nullptr):0;
    // The native standard range renderer reads these exact two config fields.
    if (!managed_read::Read(limits,0x4C,lower) || !managed_read::Read(limits,0x50,upper) ||
        lower<=0 || upper<lower || upper>1024 || lower>rank || upper<rank) return;
    const auto lowConfig=functions.byLevel(0,lower,static_cast<int>(season),nullptr);
    const auto highConfig=functions.byLevel(0,upper,static_cast<int>(season),nullptr);
    Address lowIcon=0,highIcon=0;
    if (!managed_read::Read(lowConfig,0x48,lowIcon) || !lowIcon ||
        !managed_read::Read(highConfig,0x48,highIcon) || !highIcon) return;
    const auto lowName=functions.rankName(lowConfig,nullptr);
    const auto highName=functions.rankName(highConfig,nullptr);
    int lowLength=0,highLength=0;
    if (!managed_read::Read(lowName,0x10,lowLength) || lowLength<=0 || lowLength>256 ||
        !managed_read::Read(highName,0x10,highLength) || highLength<=0 || highLength>256) return;
    profile_rank::InviteSelection latest;
    if (!functions.selection(player,latest) || latest.revision!=selected.revision ||
        latest.store!=selected.store || latest.points!=selected.points) return;
    Card currentCard;
    Address currentMessage=0;
    std::uint64_t currentPlayer=0;
    if (!ReadCard(cell,filter,currentCard) || currentCard.minLabel!=card.minLabel ||
        currentCard.maxLabel!=card.maxLabel || currentCard.minIcon!=card.minIcon ||
        currentCard.maxIcon!=card.maxIcon || currentCard.table!=card.table) return;
    if (filter) {
        if (!managed_read::Read(cell,0x120,currentMessage) || currentMessage!=message) return;
    } else if (!managed_read::Read(cell,0x168,currentPlayer) || currentPlayer!=player) return;
    functions.label(0,card.minLabel,lowName,nullptr);
    functions.sprite(0,card.minIcon,lowIcon,nullptr);
    functions.label(0,card.maxLabel,highName,nullptr);
    functions.sprite(0,card.maxIcon,highIcon,nullptr);
    if (card.table && Live(card.table)) functions.reflow(card.table,nullptr);
}
void ConfigureCard(Address cell, Address message, Address picture, Address panel, bool force, Method method) {
    if (originalConfigure) originalConfigure(cell,message,picture,panel,force,method);
    Apply(cell,message,false);
}
void ConfigureQuick(Address cell, Address message, Address picture, Address panel, bool fold, Method method) {
    if (originalQuick) originalQuick(cell,message,picture,panel,fold,method);
    Apply(cell,message,false);
}
void ConfigureFilter(Address cell, Address message, Address panel, bool broadcast, Address scroll, Method method) {
    unsigned mask=0;
    {
        FilterContext context(cell);
        if (originalFilter) originalFilter(cell,message,panel,broadcast,scroll,method);
        mask=context.mask;
    }
    if (mask==3) Apply(cell,message,true);
}
void NativeLimit(Address cell, Address label, Address sprite, Address config, Method method) {
    if (originalLimit) originalLimit(cell,label,sprite,config,method);
    if (!filterContext || filterContext->cell!=cell || !label || !sprite) return;
    Address expectedLabel=0,expectedSprite=0;
    if (managed_read::Read(cell,0xD0,expectedLabel) && managed_read::Read(cell,0xC0,expectedSprite) &&
        label==expectedLabel && sprite==expectedSprite) filterContext->mask|=1;
    if (managed_read::Read(cell,0xD8,expectedLabel) && managed_read::Read(cell,0xC8,expectedSprite) &&
        label==expectedLabel && sprite==expectedSprite) filterContext->mask|=2;
}
Functions Resolve(Address base) {
    return {profile_rank::ReadInviteSelection,
        reinterpret_cast<unsigned(*)(Address,Method)>(base+0x7CB64B8),
        reinterpret_cast<Address(*)(Address,int,int,Method)>(base+0x8149224),
        reinterpret_cast<Address(*)(Address,int,int,Method)>(base+0x8149334),LiveAssist,
        reinterpret_cast<Address(*)(Address,int,Method)>(base+0x7CB8164),
        reinterpret_cast<Address(*)(Address,Method)>(base+0x814917C),
        reinterpret_cast<Address(*)(Address,Method)>(base+0xCF27E80),
        reinterpret_cast<bool(*)(Address,Method)>(base+0x52E8EEC),
        reinterpret_cast<void(*)(Address,Address,Address,Method)>(base+0x60BFE00),
        reinterpret_cast<void(*)(Address,Address,Address,Method)>(base+0x60E4364),
        reinterpret_cast<void(*)(Address,Method)>(base+0xCF35930)};
}
}
bool Ready() noexcept { return ready.load(std::memory_order_acquire); }
bool Install(Address base, const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installMutex);
    if (Ready()) return base==verifiedBase;
    if (!base || !profile_rank::Requested() || !license::Allows(license::Capability::Features) ||
        (verifiedBase && verifiedBase!=base)) return false;
    if (!verifiedBase) {
        const char* failure=nullptr;
        if (!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base,entrypoints,std::size(entrypoints),failure)) return false;
        const auto selected=bindings?*bindings:Resolve(base);
        if (!selected.selection || !selected.season || !selected.byPoints || !selected.byLevel ||
            !selected.assist || !selected.limits || !selected.rankName || !selected.spriteName ||
            !selected.active || !selected.label || !selected.sprite || !selected.reflow) return false;
        functions=selected;
        verifiedBase=base;
    }
    struct Hook {Address rva;void* replacement;void** original;};
    const Hook hooks[]{
        {configureRva,reinterpret_cast<void*>(ConfigureCard),reinterpret_cast<void**>(&originalConfigure)},
        {quickRva,reinterpret_cast<void*>(ConfigureQuick),reinterpret_cast<void**>(&originalQuick)},
        {filterRva,reinterpret_cast<void*>(ConfigureFilter),reinterpret_cast<void**>(&originalFilter)},
        {limitRva,reinterpret_cast<void*>(NativeLimit),reinterpret_cast<void**>(&originalLimit)}};
    bool complete=true;
    for (std::size_t i=0;i<installed.size();++i) {
        if (!installed[i]) {
#ifdef __ANDROID__
            std::array<unsigned char,16> code{};
            if (!managed_read::Copy(base+hooks[i].rva,code.data(),code.size()) || code!=prefixes[i]) {
                complete=false;continue;
            }
#endif
            installed[i]=DobbyHook(reinterpret_cast<void*>(base+hooks[i].rva),hooks[i].replacement,hooks[i].original)==0 && *hooks[i].original;
        }
        complete=complete&&installed[i];
    }
    ready.store(complete,std::memory_order_release);
    return complete;
}
}

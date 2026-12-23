#include "../src/main/jni/System/Hooks/ProfileRank.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <functional>
#include <cstring>
#include <initializer_list>
#include <codecvt>
#include <locale>
#include <memory>
#include <string>
#include <vector>
#include <limits>
#include <thread>
#include <unordered_map>
#include <utility>
#include <sys/mman.h>
#include <unistd.h>

using profile_rank::Address;
using profile_rank::Method;
using Refresh = void(*)(Address, Method);
using Getter = profile_rank::Functions::Getter;
using IconSetter = void(*)(Address, Address, Method);
using InitializeView = void(*)(Address, int, Method);
using SetEntrance = void(*)(Address, int, Address, Method);
using SetSelfRow = void(*)(Address, Address, Address, Method);
using SetMemberRow = void(*)(Address, Address, int, Address, int, bool, int, Method);
constexpr Address base = 0x100000;
constexpr Address localRva = 0x6F94FF4, mpRva = 0x6F99990, brRva = 0x6F96A7C;
constexpr Address lobbyMpRva = 0x72601DC, lobbyBrRva = 0x7260B0C;
constexpr Address detailMpRva = 0x62FCAD8, detailBrRva = 0x62FE4A4;
constexpr Address roomRva = 0x67E60C4, timerRva = 0x62EE6D4;
constexpr Address lobbyFxRva = 0x72614B8, detailFxRva = 0x6303330;
constexpr Address rewardRva = 0x62F36C0;
constexpr Address entranceRva = 0x7260130, selfRowRva = 0xB8E36C8;
constexpr Address showRankRva = 0xABD8E44, listTickRva = 0xA2E655C;
constexpr Address memberNameRva = 0x5F63818, memberFxEligibilityRva = 0xAA06B48;
constexpr Address streakShowRva = 0xB864750, streakCreateRva = 0xB86632C, streakRefreshRva = 0xB5A53A0;
constexpr Address arcadeMpRva = 0x829F2A8, arcadeBrRva = 0x829ED58;
constexpr Address memberSetterRva = 0x5F63AD0, memberUpdateRva = 0x5F678D0;
constexpr Address detailMpIconRva = 0x63029BC, detailBrIconRva = 0x63048A8, detailInitRva = 0x62F9344;
constexpr Address levelDisplayRva = 0x5BA2CD0;

namespace {
std::unordered_map<Address, void*> hooks;
bool verified = false, unsupported = false, failHook = true, configReady = true;
bool failRoomHook = true;
bool concurrentServerUpdate = false, nested = false;
bool lobbyUsesCachedStores = false;
bool publishDuringRender = false;
bool nativeUiInvokesFx = false;
bool nativeFxInvokesBadge = false;
bool nativeUiInvokesRewards = false, nativeInitInvokesRewards = false;
bool publishDuringRewards = false, rewardsReenterBadge = false;
bool historyServerUpdate = false;
bool publishDuringEntrance = false, entranceInvokesPrivate = false;
bool publishDuringSelfRow = false, selfRowServerUpdate = false, selfRowReentersBadge = false;
bool selfRowReentersTimer = false, nestedInvalidShow = false;
std::function<void(Address)> selfRowObserver;
int selectedRankId = 2, entranceCalls = 0, selfRowCalls = 0, showRankCalls = 0;
Method lastShowRankMethod = nullptr;
int lastEntranceType = 0, lastRankTabType = -1, lastRankTab = -1;
Address lastEntranceCallback = 0, lastRowView = 0, lastRowInfo = 0, lastRowTab = 0;
Address selectedTabInfo = 0;
Method lastEntranceMethod = nullptr, lastRowMethod = nullptr;
int hookCalls = 0, lookupCalls = 0, lobbyCalls = 0, detailCalls = 0, pulses = 0;
int lobbyFxCalls = 0, detailFxCalls = 0, iconCalls = 0, initCalls = 0;
int rewardCalls = 0, rewardMode = 0;
Method lastRewardMethod = nullptr;
unsigned assetEpoch = 0;
int lastScore = -1, lastSeason = -1;
Method lastMethod = nullptr;
Method lastGetterMethod = nullptr, lastFxMethod = nullptr, lastIconMethod = nullptr, lastInitMethod = nullptr;
Address lastInstance = 0;
Address fxAnimator = 0, fxEffect = 0, iconConfig = 0, iconAnimator = 0, iconEffect = 0;
std::array<unsigned char, 0x330> manager{};
std::array<unsigned char, 0x300> local{};
std::array<unsigned char, 0x100> mp{}, br{};
std::array<unsigned char, 0x150> detail{};
std::array<unsigned char, 0x200> room{};
std::array<unsigned char, 0x300> view{};
std::array<unsigned char, 0x200> arcade{};
std::array<unsigned char, 0x360> member{};
std::array<unsigned char, 0x1B8> groupInfo{}, shownGroup{};
int arcadeMode = 1, memberCalls = 0;
int lastMemberType = 0, lastMemberPosition = 0, lastMemberContext = 0;
bool lastMemberDynamic = false;
Address lastMemberHandler = 0;
Method lastMemberMethod = nullptr;
std::array<unsigned char, 0xE8> entrance{};
std::array<unsigned char, 0x80> mpConfig{}, brConfig{}, staleConfig{};
std::array<unsigned char, 32> nativeAssets{};
std::array<unsigned char, 0xB0> rankChild{};
std::array<unsigned char, 0xC0> easyController{};
std::array<unsigned char, 0x28> guiList{};
std::array<unsigned char, 0x50> guiItems{};
std::vector<std::unique_ptr<unsigned char[]>> heap;
std::unordered_map<Address,std::size_t> managedSizes;
int listPaints = 0, memberFxCalls = 0;
bool failArray = false, failClone = false, deferList = false;
bool memberFxVisible = false;
std::u16string paintedName;
std::array<unsigned char,0x100> nativeName{};
std::array<unsigned char, 0x50> nameControl{};
std::array<unsigned char, 0x48> listView{}, otherListView{};
std::array<unsigned char, 0x200> rankRow{};
std::array<unsigned char, 0x160> nameLabel{}, levelLabel{}, scoreLabel{};
std::array<unsigned char, 0x10> rowBadge{}, rowSmallBadge{}, rowHead{}, ownPicture{}, topPicture{};
std::array<unsigned char, 0x18> levelInfo{};
bool rowDrawsAccount = false;
int lobbyLadder = 1, rankParamCalls = 0, portraitCalls = 0, labelWrites = 0;
const std::u16string accountName = u"HEN\u4E42KAI";
std::array<unsigned char,0xB8> streakWidget{};
std::array<unsigned char,0xD8> settlement{};
std::array<unsigned char,0x548> settlementView{};
std::array<unsigned char,0x10> streakNode{},streakTransform{},playAgainButton{},playAgainTransform{},buttonTable{};
std::vector<Address> resultOrder;
int resultReflows=0;
int nativeWins = 0, paintedWins = 0, streakModule = 0, createdStreaks = 0;
bool streakRoot = true;
std::array<unsigned char, 0x1C0> rankView{};
std::array<unsigned char, 0x60> rankModel{}, rankManager{}, rankTab{}, alternateTab{};
std::array<unsigned char, 0x78> rankProtocol{};
std::array<unsigned char, 0x28> loadedList{};
std::array<unsigned char, 0x50> loadedItems{};
std::array<std::array<unsigned char, 0xD0>, 6> loadedPlayers{};
std::array<unsigned char, 0xD0> selfInfo{}, alternateInfo{}, displayedRow{};
std::array<unsigned char, 0xD0> showBeforeRow{}, showAfterRow{}, showOtherRow{};
struct Pair { int rank, score; } rendered{}, renderedLocal{};
Pair fxRank{}, entranceRank{}, rewardCurrent{}, rewardHistory{};
std::array<bool, 4> visibleMilestones{};

template<class T> void Put(Address object, std::size_t offset, T value) {
    std::memcpy(reinterpret_cast<void*>(object + offset), &value, sizeof(value));
}
template<class T> T Get(Address object, std::size_t offset) {
    T value{};
    std::memcpy(&value, reinterpret_cast<void*>(object + offset), sizeof(value));
    return value;
}
template<std::size_t N> Address At(std::array<unsigned char, N>& object) {
    return reinterpret_cast<Address>(object.data());
}
Getter StoreHook(Address rva) { return reinterpret_cast<Getter>(hooks.at(rva)); }
Refresh UiHook(Address rva) { return reinterpret_cast<Refresh>(hooks.at(rva)); }

Address LocalStore(Address object, Method method) {
    lastInstance = object; lastGetterMethod = method;
    return object ? Get<Address>(object, 0x70) : 0;
}
Address MpStore(Address object, Method method) {
    lastInstance = object; lastGetterMethod = method;
    return object ? Get<Address>(object, 0x310) : 0;
}
Address BrStore(Address object, Method method) {
    lastInstance = object; lastGetterMethod = method;
    return object ? Get<Address>(object, 0x168) : 0;
}
Address DetailMpStore(Address object, Method method) {
    assert(!method); return Get<Address>(object, 0x128);
}
Address DetailBrStore(Address object, Method method) {
    assert(!method); return Get<Address>(object, 0x130);
}
unsigned MpSeason(Address object, Method method) {
    assert(!method); return Get<unsigned>(object, 0x88);
}
unsigned BrSeason(Address object, Method method) {
    assert(!method); return Get<unsigned>(object, 0x20);
}
Address Animator(bool isBr, int score, unsigned season) {
    return At(nativeAssets) + (isBr ? 16 : 0) + ((season + assetEpoch) % 4) * 4 + (score >= 10000 ? 2 : 0);
}
Address Lookup(int score, int season, Method method, bool isBr) {
    assert(!method);
    ++lookupCalls; lastScore = score; lastSeason = season;
    if (!configReady) return 0;
    auto& config = isBr ? brConfig : mpConfig;
    const int level = (isBr ? 70 : 30) + season + (score >= 10000 ? 1 : 0);
    Put(At(config), isBr ? 0x24 : 0x28, level);
    Put(At(config), 0x40, Animator(isBr, score, static_cast<unsigned>(season)));
    Put(At(config), 0x50, Animator(isBr, score, static_cast<unsigned>(season)) + 1);
    return At(config);
}
Address MpLookup(Address unused, int score, int season, Method method) { assert(!unused); return Lookup(score, season, method, false); }
Address BrLookup(Address unused, int score, int season, Method method) { assert(!unused); return Lookup(score, season, method, true); }
bool managerLookupFails = false;
Address LiveManager(Address unused, Method method) { assert(!unused && !method); return managerLookupFails ? 0 : At(manager); }
Address LobbyEntrance(Address object, Method method) {
    assert(!method); return Get<Address>(object, 0x2E8);
}
Address RankManager(Address unused, Method method) {
    assert(!unused && !method); return At(rankManager);
}
Address RankTab(Address object, int type, int tab, Method method) {
    assert(object == At(rankModel) && !method);
    lastRankTabType = type; lastRankTab = tab;
    return selectedTabInfo ? selectedTabInfo : At(rankTab);
}
int RankId(Address unused, Method method) { assert(!unused && !method); return selectedRankId; }


void Observe(Address store, int mode, Method method) {
    rendered = Get<Pair>(store, mode == 1 ? 0x18 : 0x38);
    renderedLocal = Get<Pair>(At(local), mode == 1 ? 0x27C : 0x26C);
    lastMethod = method;
    if (publishDuringRender) {
        publishDuringRender = false;
        profile_rank::Publish(true, 24000, false, 0);
    }
    if (concurrentServerUpdate) {
        Put(store, mode == 1 ? 0x18 : 0x38, Pair{21, 5400});
        Put(At(local), mode == 1 ? 0x27C : 0x26C, Pair{21, 5400});
    }
}
void LobbyMp(Address object, Method method) {
    assert(object == At(entrance)); ++lobbyCalls;
    const auto store = lobbyUsesCachedStores ? At(mp) : StoreHook(mpRva)(At(manager), nullptr);
    if (!lobbyUsesCachedStores) assert(StoreHook(localRva)(At(manager), nullptr) == At(local));
    Observe(store, 0, method);
    if (nativeUiInvokesFx) UiHook(lobbyFxRva)(object, nullptr);
    if (nested) {
        nested = false;
        UiHook(detailMpRva)(At(detail), nullptr);
        assert(Get<Pair>(store, 0x38).score == rendered.score);
    }
}
void LobbyBr(Address object, Method method) {
    assert(object == At(entrance)); ++lobbyCalls;
    const auto store = StoreHook(brRva)(At(manager), nullptr);
    if (!lobbyUsesCachedStores) assert(StoreHook(localRva)(At(manager), nullptr) == At(local));
    Observe(store, 1, method);
    if (nativeUiInvokesFx) UiHook(lobbyFxRva)(object, nullptr);
}
void Entrance(Address object, int type, Address callback, Method method) {
    assert(object == At(entrance));
    ++entranceCalls; lastEntranceType = type;
    lastEntranceCallback = callback; lastEntranceMethod = method;
    Put(object, 0xB0, type);
    if (type != 1 && type != 2) return;
    const int mode = type - 1;
    Observe(mode == 1 ? At(br) : At(mp), mode, method);
    if (publishDuringEntrance) {
        publishDuringEntrance = false;
        profile_rank::Publish(true, 24000, false, 0);
    }
    if (entranceInvokesPrivate) UiHook(mode == 1 ? lobbyBrRva : lobbyMpRva)(object, nullptr);
}
Address AllocateManaged(std::size_t size) {
    auto memory=std::make_unique<unsigned char[]>(size);
    const auto address=reinterpret_cast<Address>(memory.get());
    managedSizes[address]=size;
    heap.push_back(std::move(memory));
    return address;
}
Address Clone(Address source, Method) {
    if (failClone) return 0;
    auto found=managedSizes.find(source);
    if(found==managedSizes.end()) return 0;
    const auto result=AllocateManaged(found->second);
    std::memcpy(reinterpret_cast<void*>(result),reinterpret_cast<void*>(source),found->second);
    return result;
}
void Barrier(Address) {}
Address NewArray(Address arrayClass,int capacity) {
    assert(arrayClass==0xABCD && capacity>0 && capacity<=10001);
    if(failArray) return 0;
    const auto result=AllocateManaged(0x20+capacity*sizeof(Address));
    Put(result,0,arrayClass);
    Put(result,0x18,static_cast<Address>(capacity));
    return result;
}
void SetListData(Address easy,Address list,int context,bool reset,bool bounds,Method) {
    assert(easy==At(easyController) && context==7 && !reset && !bounds);
    if(!deferList) Put(easy,0xB0,list);
    ++listPaints;
}
void MemberName(Address,Address name,bool,Method) {
    if(name==At(nativeName)) {paintedName=u"native";return;}
    const int length=Get<int>(name,0x10);
    paintedName.assign(reinterpret_cast<const char16_t*>(name+0x14),static_cast<std::size_t>(length));
}
bool FxEligibility(Address,std::uint64_t now,std::uint64_t expiry,Method) {return now<expiry;}
void MemberFx(Address object,Method) {
    ++memberFxCalls;
    assert(object==At(member));
}
void* AllocateString(void*,int length,const void*) {
    const auto text=AllocateManaged(0x14+static_cast<std::size_t>(length+1)*sizeof(char16_t));
    Put(text,0x10,length);
    return reinterpret_cast<void*>(text);
}
Address Text(const std::u16string& value) {
    const auto text=reinterpret_cast<Address>(AllocateString(nullptr,static_cast<int>(value.size()),nullptr));
    std::memcpy(reinterpret_cast<void*>(text+0x14),value.data(),value.size()*sizeof(char16_t));
    return text;
}
Address Number(std::uint64_t value) {
    const auto digits=std::to_string(value);
    return Text(std::u16string(digits.begin(),digits.end()));
}
std::u16string Shown(Address label) {
    const auto text=Get<Address>(label,0x158);
    return text?std::u16string(reinterpret_cast<const char16_t*>(text+0x14),
        static_cast<std::size_t>(Get<int>(text,0x10))):std::u16string{};
}
std::u16string Nickname(Address record) {
    const auto bytes=Get<Address>(record,0x80);
    return bytes?std::wstring_convert<std::codecvt_utf8_utf16<char16_t>,char16_t>{}.from_bytes(
        std::string(reinterpret_cast<const char*>(bytes+0x20),Get<Address>(bytes,0x18))):std::u16string{};
}
std::u16string ManagedText(Address text) {
    return text?std::u16string(reinterpret_cast<const char16_t*>(text+0x14),
        static_cast<std::size_t>(Get<int>(text,0x10))):std::u16string{};
}
int NativeLevel(Address instance, Method) {
    const auto levels=Get<Address>(instance,0x250);
    return levels?Get<int>(levels,0x14):1;
}
void SetLabel(Address,Address label,Address text,Method) {++labelWrites;Put(label,0x158,text);}
void SetSprite(Address,Address sprite,Address name,Method) {Put(sprite,0,name);}
Address SmallBadge(Address,Address record,Method) {return 0x5000+Get<unsigned>(record,selectedRankId==1?0x58:0x5C);}
void RankParam(Address row,Address record,bool mine,Method) {
    assert(row==At(rankRow) && mine);
    ++rankParamCalls;
    Put(At(rowBadge),0,Get<unsigned>(record,selectedRankId==1?0x58:0x5C));
    Put(At(scoreLabel),0x158,Number(Get<std::uint64_t>(record,0xC0)));
}
void Portrait(Address head,Address picture,std::uint64_t player,Method) {
    assert(head==At(rowHead) && player);
    ++portraitCalls;
    Put(head,0,picture);
}
void DrawRow(Address info) {
    const auto row=Get<Address>(At(rankView),0x1B0);
    if(!row || !info) return;
    const bool account=rowDrawsAccount || !Get<std::uint64_t>(info,0xA8);
    const auto rank=account?20u:Get<unsigned>(info,selectedRankId==1?0x58:0x5C);
    Put(At(nameLabel),0x158,account?Get<Address>(At(local),0x68):Text(Nickname(info)));
    Put(At(levelLabel),0x158,Number(account?253u:Get<unsigned>(info,0x60)));
    Put(At(scoreLabel),0x158,Number(account?3495u:Get<std::uint64_t>(info,0xC0)));
    Put(At(rowBadge),0,rank);
    Put(At(rowSmallBadge),0,Address{0x5000}+rank);
    Put(At(rowHead),0,account?At(ownPicture):Get<Address>(info,0xA0));
}
int LadderType(Address lobby,Method) {assert(lobby==At(room));return lobbyLadder;}
void ListTick(Address,Method) {}
Address EncodeName(Address name,const void*) {
    const int length=Get<int>(name,0x10);
    const std::u16string units(reinterpret_cast<const char16_t*>(name+0x14),length);
    const auto bytes=std::wstring_convert<std::codecvt_utf8_utf16<char16_t>,char16_t>{}.to_bytes(units);
    const auto array=AllocateManaged(0x20+bytes.size());
    Put(array,0x18,static_cast<Address>(bytes.size()));
    std::memcpy(reinterpret_cast<void*>(array+0x20),bytes.data(),bytes.size());
    return array;
}
Address StreakRoom(Address,Method) {return At(room);}
int StreakModule(Address,Method) {return streakModule;}
Address StreakCreate(Address,Method) {
    ++createdStreaks;
    resultOrder={1,At(playAgainTransform),2,At(streakTransform)};
    return streakRoot?At(streakWidget):0;
}
Address StreakNode(Address child,Method) {assert(child==At(streakWidget));return At(streakNode);}
Address StreakTransform(Address component,Method) {
    if(component==At(streakNode)) return At(streakTransform);
    assert(component==At(playAgainButton));return At(playAgainTransform);
}
void StreakMove(Address child,int index,Method) {
    const auto found=std::find(resultOrder.begin(),resultOrder.end(),child);
    assert(found!=resultOrder.end());resultOrder.erase(found);
    resultOrder.insert(resultOrder.begin()+std::clamp(index,0,static_cast<int>(resultOrder.size())),child);
}
void StreakFirst(Address child,Method method) {StreakMove(child,0,method);}
int StreakIndex(Address child,Method) {
    return static_cast<int>(std::find(resultOrder.begin(),resultOrder.end(),child)-resultOrder.begin());
}
void StreakReflow(Address table,Method) {assert(table==At(buttonTable));++resultReflows;}
void StreakRefresh(Address object,Method) {paintedWins=Get<int>(object,0xA0);}
void StreakData(Address object,int wins,int module,bool inRoom,int extra,Method) {
    Put(object,0xA0,wins);Put(object,0xAC,module);Put(object,0xA4,inRoom);Put(object,0xA8,extra);
    UiHook(streakRefreshRva)(object,nullptr);
}
profile_streak::Functions StreakBindings() {
    return {StreakRoom,StreakModule,StreakData,StreakNode,StreakTransform,StreakFirst,StreakIndex,StreakMove,StreakReflow};
}
void StreakShow(Address object,Method) {
    if(nativeWins<2) return;
    const auto widget=reinterpret_cast<Getter>(hooks.at(streakCreateRva))(object,nullptr);
    if(widget) StreakData(widget,nativeWins,streakModule,false,123,nullptr);
}

void SelfRow(Address object, Address info, Address tab, Method method) {
    ++selfRowCalls; lastRowView = object; lastRowInfo = info; lastRowTab = tab; lastRowMethod = method;
    if (info) std::memcpy(displayedRow.data(), reinterpret_cast<void*>(info), displayedRow.size());
    DrawRow(info);
    if (selfRowObserver) selfRowObserver(info);
    if (publishDuringSelfRow) {
        publishDuringSelfRow = false;
        profile_rank::Publish(true, 24000, false, 0);
    }
    if (selfRowReentersBadge) {
        selfRowReentersBadge = false;
        UiHook(detailMpRva)(At(detail), nullptr);
    }
    if (selfRowReentersTimer) {
        selfRowReentersTimer = false;
        UiHook(timerRva)(At(detail), nullptr);
    }
    if (selfRowServerUpdate && info) {
        const auto source = Get<Address>(At(rankProtocol), 0x28);
        std::thread update([source] {
            Put(source, 0x5C, 21u);
            Put(source, 0xC0, std::uint64_t{5400});
            Put(source, 0xB0, std::uint64_t{12345});
            Put(source, 0x68, 9u);
            Put(source, 0x64, 10u);
        });
        update.join();
    }
}
void ShowRank(Address object, Method method) {
    assert(object == At(rankChild));
    ++showRankCalls; lastShowRankMethod = method;
    Put(At(rankChild),0xA8,At(easyController));
    guiList.fill(0);guiItems.fill(0);
    Put(At(guiItems),0,Address{0xABCD});
    Put(At(guiList),0x10,At(guiItems));Put(At(guiItems),0x18,Address{6});
    Put(At(easyController),0xB0,At(guiList));Put(At(easyController),0xB8,7);

    const auto protocol = Get<Address>(object, 0xA0);
    const auto peerList=Get<Address>(protocol,0x40);
    if(peerList) {
        const auto peerItems=Get<Address>(peerList,0x10);
        const auto count=Get<int>(peerList,0x18);
        Put(At(guiList),0x18,count);
        for(int i=0;i<count;++i) Put(At(guiItems),0x20+sizeof(Address)*i,
            Get<Address>(peerItems,0x20+sizeof(Address)*i));
    }

    const auto info = Get<Address>(protocol, 0x28);
    const auto ownView = Get<Address>(object, 0x90);
    if (nestedInvalidShow) {
        nestedInvalidShow = false;
        const int previousProtocolId = Get<int>(protocol, 0x18);
        const auto nativeRecord = selfInfo;
        Put(protocol, 0x18, 3);
        UiHook(showRankRva)(object, nullptr);
        assert(displayedRow == nativeRecord);
        Put(protocol, 0x18, previousProtocolId);
        lastShowRankMethod = method;
    }
    std::memcpy(showBeforeRow.data(), reinterpret_cast<void*>(info), showBeforeRow.size());
    showOtherRow = alternateInfo;
    reinterpret_cast<SetSelfRow>(hooks.at(selfRowRva))(ownView, info, selectedTabInfo?selectedTabInfo:At(rankTab), nullptr);
    std::memcpy(showAfterRow.data(), reinterpret_cast<void*>(info), showAfterRow.size());
}
void DetailMp(Address object, Method method) {
    ++detailCalls; Observe(Get<Address>(object, 0x128), 0, method);
    if (nativeUiInvokesFx) UiHook(detailFxRva)(object, nullptr);
    if (nativeUiInvokesRewards) UiHook(rewardRva)(object, nullptr);
}
void DetailBr(Address object, Method method) {
    ++detailCalls; Observe(Get<Address>(object, 0x130), 1, method);
    if (nativeUiInvokesFx) UiHook(detailFxRva)(object, nullptr);
    if (nativeUiInvokesRewards) UiHook(rewardRva)(object, nullptr);
}
void ObserveFx(Address store, int mode, Method method) {
    fxRank = Get<Pair>(store, mode == 1 ? 0x18 : 0x38);
    const auto season = mode == 1 ? BrSeason(store, nullptr) : MpSeason(store, nullptr);
    const auto config = Lookup(fxRank.score, static_cast<int>(season), nullptr, mode == 1);
    fxAnimator = config ? Get<Address>(config, 0x40) : 0;
    fxEffect = config ? Get<Address>(config, 0x50) : 0;
    lastFxMethod = method;
}
void LobbyFx(Address object, Method method) {
    ++lobbyFxCalls;
    const int type = Get<int>(object, 0xB0);
    if (type != 1 && type != 2) { lastFxMethod = method; return; }
    ObserveFx(StoreHook(type == 1 ? mpRva : brRva)(At(manager), nullptr), type - 1, method);
}
void DetailFx(Address object, Method method) {
    ++detailFxCalls;
    const int type = Get<int>(object, 0x98);
    if (type != 1 && type != 2) { lastFxMethod = method; return; }
    ObserveFx(Get<Address>(object, type == 1 ? 0x128 : 0x130), type - 1, method);
    if (nativeFxInvokesBadge) UiHook(type == 1 ? detailMpRva : detailBrRva)(object, nullptr);
}
void DetailIcon(Address object, Address config, Method method) {
    assert(object == At(detail)); ++iconCalls;
    iconConfig = config;
    iconAnimator = config ? Get<Address>(config, 0x40) : 0;
    iconEffect = config ? Get<Address>(config, 0x50) : 0;
    lastIconMethod = method;
}
void BestRewards(Address object, Method method) {
    assert(object == At(detail));
    ++rewardCalls; lastRewardMethod = method;
    rewardMode = Get<int>(object, 0x98);
    if (rewardMode != 1 && rewardMode != 2) return;
    const int mode = rewardMode - 1;
    const auto store = Get<Address>(object, mode == 1 ? 0x130 : 0x128);
    rewardCurrent = Get<Pair>(store, mode == 1 ? 0x18 : 0x38);
    rewardHistory = Get<Pair>(store, mode == 1 ? 0x2C : 0xA0);
    constexpr std::array<int, 4> levels{10, 20, 30, 35};
    for (std::size_t i = 0; i < levels.size(); ++i)
        visibleMilestones[i] = levels[i] <= rewardHistory.rank;
    if (publishDuringRewards) {
        publishDuringRewards = false;
        profile_rank::Publish(true, 24000, false, 0);
    }
    if (rewardsReenterBadge) {
        rewardsReenterBadge = false;
        UiHook(mode == 1 ? detailBrRva : detailMpRva)(object, nullptr);
        assert(Get<Pair>(store, mode == 1 ? 0x2C : 0xA0).score == rewardHistory.score);
    }
    if (historyServerUpdate) Put(store, mode == 1 ? 0x2C : 0xA0, Pair{41, 31000});
}
void DetailInit(Address object, int type, Method method) {
    ++initCalls; lastInitMethod = method;
    Put(object, 0x98, type);
    if (type == 1 || type == 2) {
        entranceRank = Get<Pair>(Get<Address>(object, type == 1 ? 0x128 : 0x130), type == 1 ? 0x38 : 0x18);
        UiHook(type == 1 ? detailMpRva : detailBrRva)(object, method);
        if (nativeInitInvokesRewards) UiHook(rewardRva)(object, nullptr);
    }
}
void Pulse(Address object, Method method) {
    assert(object == At(room) || object == At(detail));
    ++pulses; lastMethod = method;
}

void ConnectSelfRow() {
    rankChild.fill(0); rankView.fill(0); rankModel.fill(0); rankManager.fill(0);
    rankTab.fill(0x31); alternateTab.fill(0x32); rankProtocol.fill(0);
    selfInfo.fill(0x56); alternateInfo.fill(0x57); displayedRow.fill(0);
    Put(At(detail), 0x118, At(rankChild));
    Put(At(rankChild), 0x90, At(rankView));
    Put(At(rankChild), 0x98, At(rankModel));
    Put(At(rankChild), 0xA0, At(rankProtocol));
    Put(At(rankProtocol), 0x18, 2);
    Put(At(rankProtocol), 0x28, At(selfInfo));
    Put(At(rankManager), 0x18, At(rankProtocol));
    Put(At(rankManager), 0x2C, 1);
    Put(At(rankManager), 0x34, 1);
    Put(At(rankManager), 0x38, 0);
    managedSizes[At(guiList)]=guiList.size();managedSizes[At(guiItems)]=guiItems.size();
    managedSizes[At(selfInfo)]=selfInfo.size();managedSizes[At(alternateInfo)]=alternateInfo.size();
    for(auto& entry:loadedPlayers) managedSizes[At(entry)]=entry.size();
    selectedRankId = 2;
    selectedTabInfo = 0;
    Put(At(local), 0x78, std::uint64_t{0x123456789ABC});
    Put(At(selfInfo), 0x24, 2);
    Put(At(selfInfo), 0x58, 10u);
    Put(At(selfInfo), 0x5C, 20u);
    Put(At(selfInfo), 0x68, 0u);
    Put(At(selfInfo), 0xA8, std::uint64_t{0x123456789ABC});
    Put(At(selfInfo), 0xC0, std::uint64_t{5087});
    Put(At(selfInfo), 0xB0, std::uint64_t{0});
    Put(At(selfInfo), 0xC8, std::uint64_t{0});
    alternateInfo = selfInfo;
}
void TouchRankList() {
    static int version = 0;
    Put(At(loadedList), 0x1C, ++version);
}
void ConnectRankList(std::initializer_list<std::pair<unsigned, std::uint64_t>> entries) {
    assert(entries.size() <= loadedPlayers.size());
    loadedList.fill(0); loadedItems.fill(0);
    Put(At(rankProtocol), 0x40, At(loadedList));
    Put(At(loadedList), 0x10, At(loadedItems));
    Put(At(loadedList), 0x18, static_cast<int>(entries.size()));
    Put(At(loadedItems), 0x18, static_cast<Address>(loadedPlayers.size()));
    int index = 0;
    for (const auto& entry : entries) {
        auto& record = loadedPlayers[index];
        record.fill(0);
        Put(At(record), 0x24, Get<int>(At(rankProtocol), 0x18));
        Put(At(record), 0x68, entry.first);
        Put(At(record), 0xA8, std::uint64_t{0x100} + index);
        Put(At(record), 0xC0, entry.second);
        Put(At(loadedItems), 0x20 + sizeof(Address) * index, At(record));
        ++index;
    }
    TouchRankList();
}
void ResetStores() {
    manager.fill(0); local.fill(0); mp.fill(0); br.fill(0);
    detail.fill(0); room.fill(0); view.fill(0); entrance.fill(0);
    Put(At(manager), 0x70, At(local));
    Put(At(manager), 0x310, At(mp));
    Put(At(manager), 0x168, At(br));
    Put(At(detail), 0x108, At(local));
    Put(At(detail), 0x128, At(mp));
    Put(At(detail), 0x130, At(br));
    Put(At(detail), 0x98, 1);
    Put(At(detail), 0x9C, 4u);
    Put(At(detail), 0xA4, 7u);
    Put(At(room), 0x98, At(view));
    Put(At(view), 0x2E8, At(entrance));
    Put(At(entrance), 0xB0, 1);
    Put(At(mp), 0x38, Pair{20, 5087});
    Put(At(br), 0x18, Pair{10, 2800});
    Put(At(local), 0x26C, Pair{20, 5087});
    Put(At(local), 0x27C, Pair{10, 2800});
    Put(At(mp), 0x88, 4u);
    Put(At(br), 0x20, 7u);
    Put(At(mp), 0xA0, Pair{20, 5087});
    Put(At(br), 0x2C, Pair{10, 2800});
}
void AssertNativeStores() {
    assert(Get<Pair>(At(mp), 0xA0).rank == 20 && Get<Pair>(At(mp), 0xA0).score == 5087);
    assert(Get<Pair>(At(br), 0x2C).rank == 10 && Get<Pair>(At(br), 0x2C).score == 2800);
    assert(Get<Pair>(At(mp), 0x38).rank == 20 && Get<Pair>(At(mp), 0x38).score == 5087);
    assert(Get<Pair>(At(br), 0x18).rank == 10 && Get<Pair>(At(br), 0x18).score == 2800);
    assert(Get<Pair>(At(local), 0x26C).score == 5087 && Get<Pair>(At(local), 0x27C).score == 2800);
}
void Publish(bool enabled, int mode, int score) {
    profile_display::Publish(enabled && mode == 0, score, enabled && mode == 1, score, false, 1, false, "");
}
Address ArcadeEntrance(Address object, Method) { return Get<Address>(object, 0x2F8); }
bool ArcadeMpRoom(Address, Method) { return arcadeMode == 1; }
bool ArcadeBrRoom(Address, Method) { return arcadeMode == 2; }
void ArcadeMp(Address object, Method) {
    assert(object == At(arcade));
    rendered = Get<Pair>(Get<Address>(object, 0x1B0), 0x38);
}
void ArcadeBr(Address object, Method) {
    assert(object == At(arcade));
    rendered = Get<Pair>(Get<Address>(object, 0x1B8), 0x18);
}
void MemberSet(Address object, Address info, int type, Address handler, int position,
               bool dynamic, int context, Method method) {
    ++memberCalls;
    reinterpret_cast<void(*)(Address,Address,bool,Method)>(hooks.at(memberNameRva))(object,At(nativeName),false,nullptr);
    if(info && (type==1 || type==2))
        memberFxVisible=reinterpret_cast<bool(*)(Address,std::uint64_t,std::uint64_t,Method)>(
            hooks.at(memberFxEligibilityRva))(0,100000,Get<std::uint64_t>(info,type==1?0x190:0x188),nullptr);

    Put(object, 0x210, info); Put(object, 0x218, handler);
    Put(object, 0x224, context); Put(object, 0x318, dynamic);
    if (info) std::memcpy(shownGroup.data(), reinterpret_cast<void*>(info), shownGroup.size());
    lastMemberType = type; lastMemberHandler = handler; lastMemberPosition = position;
    lastMemberDynamic = dynamic; lastMemberContext = context; lastMemberMethod = method;
}
void MemberUpdate(Address, Method) {}
}

namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(Address address, const Address* rvas, std::size_t count, const char*& failure) noexcept {
    if(count==4) {assert(rvas[0]==0x51B8078 && rvas[3]==0x5BA2CD0);return verified;}
    if(count==17) {assert(rvas[0]==streakShowRva && rvas[16]==0xCF35930);return verified;}
    assert(address == base && count == 52 && rvas[0] == localRva && rvas[14] == 0xA2FB474 &&
        rvas[15] == lobbyFxRva && rvas[16] == detailFxRva && rvas[17] == detailMpIconRva &&
        rvas[18] == detailBrIconRva && rvas[19] == detailInitRva && rvas[22] == rewardRva && rvas[44] == listTickRva);
    failure = unsupported ? "Unsupported game library build ID" : verified ? nullptr : "Waiting for game library";
    return verified && !unsupported;
}
}
extern "C" int DobbyHook(void* address, void* replacement, void** original) {
    ++hookCalls;
    const auto rva = reinterpret_cast<Address>(address) - base;
    switch (rva) {
        case localRva: *original = reinterpret_cast<void*>(LocalStore); break;
        case mpRva: *original = reinterpret_cast<void*>(MpStore); break;
        case brRva: *original = reinterpret_cast<void*>(BrStore); break;
        case lobbyMpRva: *original = reinterpret_cast<void*>(LobbyMp); break;
        case lobbyBrRva: *original = reinterpret_cast<void*>(LobbyBr); break;
        case detailMpRva: *original = reinterpret_cast<void*>(DetailMp); break;
        case detailBrRva: *original = reinterpret_cast<void*>(DetailBr); break;
        case roomRva: *original = reinterpret_cast<void*>(Pulse); break;
        case timerRva: *original = reinterpret_cast<void*>(Pulse); break;
        case lobbyFxRva: *original = reinterpret_cast<void*>(LobbyFx); break;
        case detailFxRva: *original = reinterpret_cast<void*>(DetailFx); break;
        case detailMpIconRva: *original = reinterpret_cast<void*>(DetailIcon); break;
        case detailBrIconRva: *original = reinterpret_cast<void*>(DetailIcon); break;
        case detailInitRva: *original = reinterpret_cast<void*>(DetailInit); break;
        case rewardRva: *original = reinterpret_cast<void*>(BestRewards); break;
        case entranceRva: *original = reinterpret_cast<void*>(Entrance); break;
        case selfRowRva: *original = reinterpret_cast<void*>(SelfRow); break;
        case showRankRva: *original = reinterpret_cast<void*>(ShowRank); break;
        case arcadeMpRva: *original = reinterpret_cast<void*>(ArcadeMp); break;
        case arcadeBrRva: *original = reinterpret_cast<void*>(ArcadeBr); break;
        case memberSetterRva: *original = reinterpret_cast<void*>(MemberSet); break;
        case memberUpdateRva: *original = reinterpret_cast<void*>(MemberUpdate); break;
        case memberNameRva: *original = reinterpret_cast<void*>(MemberName); break;
        case memberFxEligibilityRva: *original = reinterpret_cast<void*>(FxEligibility); break;
        case listTickRva: *original = reinterpret_cast<void*>(ListTick); break;
        case levelDisplayRva: *original = reinterpret_cast<void*>(NativeLevel); break;
        case streakShowRva: *original = reinterpret_cast<void*>(StreakShow); break;
        case streakCreateRva: *original = reinterpret_cast<void*>(StreakCreate); break;
        case 0xB875CAC: *original = reinterpret_cast<void*>(StreakShow); break;
        case 0xB876A1C: *original = reinterpret_cast<void*>(StreakCreate); break;
        case 0xB5A5470:
        case 0xB5A5534:
        case 0xB5A577C: *original = reinterpret_cast<void*>(StreakRefresh); break;
        case streakRefreshRva: *original = reinterpret_cast<void*>(StreakRefresh); break;
        default: assert(false && "Do not patch the tiny getters or the level getter for rank-only display");
    }
    if (rva == detailBrRva && failHook) return -1;
    if (rva == arcadeMpRva && failRoomHook) return -1;
    hooks[rva] = replacement;
    return 0;
}

int main(int argc,char** argv) {
    using profile_display::Status;
    if(argc==2 && std::strcmp(argv[1],"--streak-only")==0) {
        verified=true;
        profile_display::PublishWinStreak(true,1);
        assert(profile_display::NeedsInstall() && profile_display::State()==Status::Waiting);
        const auto streakBindings=StreakBindings();
        assert(profile_streak::Install(base,&streakBindings));
        assert(profile_display::Install(base) && profile_display::State()==Status::Ready);
        std::puts("Native Win Streak installs independently without repeated profile initialization");
        return 0;
    }
    const profile_rank::Functions functions{DetailMpStore, DetailBrStore, MpSeason, BrSeason, MpLookup, BrLookup, LiveManager, LobbyEntrance, RankManager, RankTab, RankId, ArcadeEntrance, ArcadeMpRoom, ArcadeBrRoom, MemberFx, Clone, NewArray, Barrier, SetListData,
        LadderType, RankParam, SetLabel, EncodeName, SmallBadge, SetSprite, Portrait};
    ResetStores();
    assert(!profile_rank::Install(base, &functions) && hookCalls == 0);
    assert(!profile_display::NeedsInstall());
    profile_copy::Publish(true);
    assert(profile_display::NeedsInstall());
    profile_copy::Publish(false);
    Publish(true, 0, 10000);
    assert(profile_display::NeedsInstall() && profile_display::State() == Status::Waiting);
    assert(!profile_rank::Install(base, &functions) && hookCalls == 0);
    unsupported = true;
    assert(!profile_rank::Install(base, &functions) && profile_display::State() == Status::Unsupported);
    unsupported = false; verified = true;
    assert(!profile_rank::Install(base, &functions) && hookCalls == 25 && profile_display::State() == Status::HookFailed);
    assert(!profile_rank::Install(base + 4096, &functions) && hookCalls == 25);
    failHook = false;
    assert(!profile_rank::Install(base, &functions) && hookCalls == 27);
    assert(profile_rank::State() == Status::Waiting);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 10000);
    Publish(true, 0, 10001);
    failRoomHook = false;
    assert(profile_rank::Install(base, &functions) && hookCalls == 28);
    assert(profile_display::Install(base) && profile_display::State() == Status::Ready && hookCalls == 28);
    assert(!profile_display::Install(base + 4096) && hookCalls == 28);
    assert(std::strstr(profile_display::StatusText(), "Waiting") && hooks.size() == 25);
    Publish(true, 0, 10000);
    lookupCalls = 0;

    const Method metadata = &functions;
    const auto nativeLocal = local;
    const auto nativeMp = mp;
    const auto nativeBr = br;
    Put(At(local),0x78,std::uint64_t{0x123456789ABC});
    const auto inviteLocal=local;
    profile_rank::InviteSelection invite;
    assert(profile_rank::ReadInviteSelection(0x123456789ABC,invite));
    assert(invite.points==10000 && invite.store==At(mp) && invite.revision);
    assert(!profile_rank::ReadInviteSelection(0x123456789ABD,invite) && !invite.store && !invite.revision);
    assert(local==inviteLocal && mp==nativeMp && br==nativeBr && lookupCalls==0);
    local=nativeLocal;
    assert(StoreHook(mpRva)(At(manager), metadata) == At(mp));
    assert(lastGetterMethod == metadata && lastInstance == At(manager) && lookupCalls == 0);
    AssertNativeStores();
    UiHook(lobbyMpRva)(At(entrance), metadata);
    assert(rendered.score == 10000 && rendered.rank == 35 && renderedLocal.score == 10000);
    assert(lastScore == 10000 && lastSeason == 4 && lastMethod == metadata);
    assert(local == nativeLocal && mp == nativeMp && br == nativeBr);
    assert(fxRank.score == rendered.score && fxRank.rank == rendered.rank);
    assert(fxAnimator == Animator(false, 10000, 4) && fxEffect == fxAnimator + 1);
    assert(std::strstr(profile_display::StatusText(), "applied locally"));
    UiHook(detailMpRva)(At(detail), metadata);
    assert(rendered.score == 10000 && rendered.rank == 35 && lastMethod == metadata);
    AssertNativeStores();

    lobbyUsesCachedStores = true;
    UiHook(lobbyMpRva)(At(entrance), metadata);
    assert(rendered.score == 10000 && rendered.rank == 35 && renderedLocal.score == 10000);
    AssertNativeStores();
    lobbyUsesCachedStores = false;

    Publish(false, 0, 10000);
    Publish(true, 0, 10000);
    assert(std::strstr(profile_display::StatusText(), "Waiting"));
    UiHook(detailMpRva)(At(detail), nullptr);
    publishDuringRender = true;
    nativeUiInvokesFx = true;
    const auto effectsBeforeNested = detailFxCalls;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 10000 && std::strstr(profile_display::StatusText(), "Waiting"));
    assert(fxRank.score == 10000 && detailFxCalls == effectsBeforeNested + 1);
    nativeUiInvokesFx = false;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rendered.score == 24000);

    for (int score : {0, 9999, 10000, 10001, 23000, 9999999}) {
        Publish(true, 0, score);
        UiHook(detailMpRva)(At(detail), nullptr);
        assert(rendered.score == score && rendered.rank == 34 + (score >= 10000 ? 1 : 0));
        assert(fxRank.score == score && fxRank.rank == rendered.rank);
        assert(fxAnimator == Animator(false, score, 4) && fxEffect == fxAnimator + 1);
        AssertNativeStores();
    }
    Publish(true, 0, 10000);
    configReady = false;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 5087 && rendered.rank == 20 && renderedLocal.score == 5087);
    assert(std::strstr(profile_display::StatusText(), "current-season"));
    configReady = true;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rendered.score == 10000 && rendered.rank == 35);
    Put(At(mp), 0x88, 5u);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.rank == 36 && lastSeason == 5);
    assert(fxAnimator == Animator(false, 10000, 5));
    Put(At(mp), 0x88, 0u);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.rank == 20 && rendered.score == 5087);
    Put(At(mp), 0x88, 4u);

    Publish(true, 1, 23000);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 5087 && renderedLocal.score == 5087);
    Put(At(detail), 0x98, 2); Put(At(entrance), 0xB0, 2);
    UiHook(detailBrRva)(At(detail), nullptr);
    assert(rendered.score == 23000 && rendered.rank == 78 && renderedLocal.score == 23000 && lastSeason == 7);
    UiHook(lobbyBrRva)(At(entrance), nullptr);
    assert(rendered.score == 23000 && rendered.rank == 78);
    assert(fxRank.score == 23000 && fxAnimator == Animator(true, 23000, 7));
    AssertNativeStores();

    Publish(true, 0, 10001);
    Put(At(detail), 0x98, 1); Put(At(entrance), 0xB0, 1);
    const int beforeDetail = detailCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(detailCalls == beforeDetail + 1 && rendered.score == 10001);
    const auto effectsBeforeIdle = detailFxCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(detailCalls == beforeDetail + 1 && detailFxCalls == effectsBeforeIdle);
    const int beforeLobby = lobbyCalls;
    UiHook(roomRva)(At(room), metadata);
    assert(lobbyCalls == beforeLobby + 1 && rendered.score == 10001);
    UiHook(roomRva)(At(room), metadata);
    assert(lobbyCalls == beforeLobby + 1);
    Publish(false, 0, 10001);
    UiHook(timerRva)(At(detail), nullptr);
    UiHook(roomRva)(At(room), nullptr);
    assert(detailCalls == beforeDetail + 2 && lobbyCalls == beforeLobby + 2 && rendered.score == 5087);
    assert(fxRank.score == 5087 && fxAnimator == Animator(false, 5087, 4));
    UiHook(timerRva)(At(detail), nullptr);
    UiHook(roomRva)(At(room), nullptr);
    assert(detailCalls == beforeDetail + 2 && lobbyCalls == beforeLobby + 2);
    AssertNativeStores();

    Publish(true, 0, 10000);
    UiHook(timerRva)(At(detail), nullptr);
    license_test::allowed = false;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rendered.score == 5087);
    license_test::allowed = true;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rendered.score == 10000);
    Put(At(detail), 0x98, 3); Put(At(entrance), 0xB0, 3);
    const auto beforeDmz = detailCalls + lobbyCalls;
    UiHook(timerRva)(At(detail), nullptr); UiHook(roomRva)(At(room), nullptr);
    assert(detailCalls + lobbyCalls == beforeDmz);
    ResetStores();

    nested = true;
    UiHook(lobbyMpRva)(At(entrance), nullptr);
    assert(rendered.score == 10000);
    AssertNativeStores();
    concurrentServerUpdate = true;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(Get<Pair>(At(mp), 0x38).score == 5400 && Get<Pair>(At(local), 0x26C).score == 5400);
    concurrentServerUpdate = false;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 10000 && Get<Pair>(At(mp), 0x38).score == 5400);
    ResetStores();

    const auto size = static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    void* protectedStore = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(protectedStore != MAP_FAILED);
    std::memcpy(protectedStore, mp.data(), mp.size());
    assert(mprotect(protectedStore, size, PROT_READ) == 0);
    Put(At(detail), 0x128, reinterpret_cast<Address>(protectedStore));
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 5087 && rendered.rank == 20 && renderedLocal.score == 5087);
    assert(std::strstr(profile_display::StatusText(), "Waiting"));
    munmap(protectedStore, size);
    ResetStores();
    Publish(true, 0, -8);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 0);
    Publish(true, 0, 10000000);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 9999999);
    assert(StoreHook(localRva)(0, metadata) == 0 && lastGetterMethod == metadata);
    assert(StoreHook(mpRva)(0, metadata) == 0 && StoreHook(brRva)(0, metadata) == 0);
    AssertNativeStores();
    Publish(false, 0, 0);
    assert(!profile_display::NeedsInstall() && std::strstr(profile_display::StatusText(), "Native profile"));
    assert(pulses > 0);

    ResetStores();
    Put(At(staleConfig), 0x28, 20);
    Put(At(staleConfig), 0x40, Animator(false, 5087, 4));
    Put(At(staleConfig), 0x50, Animator(false, 5087, 4) + 1);
    const auto staleBefore = staleConfig;
    const auto mpIcon = reinterpret_cast<IconSetter>(hooks.at(detailMpIconRva));
    const auto brIcon = reinterpret_cast<IconSetter>(hooks.at(detailBrIconRva));
    Publish(true, 0, 10000);
    mpIcon(At(detail), At(staleConfig), metadata);
    assert(iconConfig == At(mpConfig) && iconAnimator == Animator(false, 10000, 4) && iconEffect == iconAnimator + 1);
    assert(lastIconMethod == metadata && staleConfig == staleBefore);
    brIcon(At(detail), At(staleConfig), metadata);
    assert(iconConfig == At(staleConfig));
    configReady = false;
    mpIcon(At(detail), At(staleConfig), metadata);
    assert(iconConfig == At(staleConfig));
    configReady = true;
    Publish(false, 0, 10000);
    mpIcon(At(detail), At(staleConfig), metadata);
    assert(iconConfig == At(staleConfig));
    AssertNativeStores();

    UiHook(detailMpRva)(At(detail), nullptr);
    UiHook(lobbyMpRva)(At(entrance), nullptr);
    Publish(true, 0, 10000);
    UiHook(lobbyFxRva)(At(entrance), metadata);
    assert(fxRank.score == 10000 && fxAnimator == Animator(false, 10000, 4) && lastFxMethod == metadata);
    UiHook(detailFxRva)(At(detail), metadata);
    assert(fxRank.score == 10000 && lastFxMethod == metadata);
    AssertNativeStores();
    Publish(false, 0, 10000);
    const auto beforeFxDisable = lobbyFxCalls + detailFxCalls;
    UiHook(roomRva)(At(room), nullptr);
    UiHook(timerRva)(At(detail), nullptr);
    assert(fxRank.score == 5087 && fxAnimator == Animator(false, 5087, 4));
    assert(lobbyFxCalls + detailFxCalls == beforeFxDisable + 2);
    UiHook(roomRva)(At(room), nullptr); UiHook(timerRva)(At(detail), nullptr);
    assert(lobbyFxCalls + detailFxCalls == beforeFxDisable + 2);

    Publish(true, 0, 10000);
    UiHook(detailMpRva)(At(detail), nullptr);
    const auto beforeAssetReload = detailFxCalls;
    ++assetEpoch;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(detailFxCalls == beforeAssetReload + 1 && fxAnimator == Animator(false, 10000, 4));
    assetEpoch = 0;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(detailFxCalls == beforeAssetReload + 2 && fxAnimator == Animator(false, 10000, 4));

    nativeFxInvokesBadge = true;
    Publish(true, 0, 10001);
    const auto beforeReentrantFx = detailFxCalls;
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(detailFxCalls == beforeReentrantFx + 1 && fxRank.score == 10001 && rendered.score == 10001);
    nativeFxInvokesBadge = false;

    concurrentServerUpdate = true;
    Publish(true, 0, 10002);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 10002 && fxRank.score == 10002);
    assert(Get<Pair>(At(mp), 0x38).score == 5400 && Get<Pair>(At(local), 0x26C).score == 5400);
    concurrentServerUpdate = false;
    ResetStores();
    Publish(true, 0, 10000);

    const auto initialize = reinterpret_cast<InitializeView>(hooks.at(detailInitRva));
    nativeUiInvokesFx = true;
    initialize(At(detail), 1, metadata);
    assert(entranceRank.score == 10000 && entranceRank.rank == 35 && fxRank.score == 10000);
    assert(lastInitMethod == metadata);
    const auto beforeIdleEntrance = initCalls;
    UiHook(timerRva)(At(detail), nullptr); UiHook(timerRva)(At(detail), nullptr);
    assert(initCalls == beforeIdleEntrance);
    Publish(true, 1, 23000);
    initialize(At(detail), 2, metadata);
    assert(entranceRank.score == 23000 && entranceRank.rank == 78 && fxAnimator == Animator(true, 23000, 7));
    brIcon(At(detail), At(staleConfig), metadata);
    assert(iconConfig == At(brConfig) && iconAnimator == Animator(true, 23000, 7));
    const auto lookupsBeforeDmz = lookupCalls;
    initialize(At(detail), 3, metadata);
    UiHook(detailFxRva)(At(detail), metadata);
    Put(At(entrance), 0xB0, 3); UiHook(lobbyFxRva)(At(entrance), metadata);
    assert(lookupCalls == lookupsBeforeDmz && lastFxMethod == metadata);
    nativeUiInvokesFx = false;
    ResetStores();
    assert(iconCalls > 0 && initCalls > 0 && lobbyFxCalls > 0 && detailFxCalls > 0);
    AssertNativeStores();
    std::puts("Rank FX: native animation/effect config, 10K transition, MP/BR isolation, separate FX callbacks, FX-only disable restoration, live asset refresh, coherent nested edits, preserved entrance parameters and no idle animation replay passed");

    ResetStores();
    Publish(true, 0, 10000);
    const auto rewardNativeMp = mp, rewardNativeBr = br;
    const auto rewardNativeLocal = local;
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.rank == 35 && rewardCurrent.score == 10000);
    assert(rewardHistory.rank == 35 && rewardHistory.score == 10000);
    assert((visibleMilestones == std::array<bool, 4>{true, true, true, true}));
    assert(lastRewardMethod == metadata);
    assert(mp == rewardNativeMp && br == rewardNativeBr && local == rewardNativeLocal);
    AssertNativeStores();

    Publish(true, 0, 9999);
    const auto beforeRewardEdit = rewardCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(rewardCalls == beforeRewardEdit + 1 && rewardCurrent.score == 9999);
    assert(rewardHistory.rank == 34 && rewardHistory.score == 9999);
    assert((visibleMilestones == std::array<bool, 4>{true, true, true, false}));
    UiHook(timerRva)(At(detail), metadata);
    assert(rewardCalls == beforeRewardEdit + 1);
    Publish(false, 0, 9999);
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardEdit + 2 && rewardHistory.rank == 20 && rewardHistory.score == 5087);
    assert((visibleMilestones == std::array<bool, 4>{true, true, false, false}));
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardEdit + 2);
    AssertNativeStores();

    Put(At(mp), 0xA0, Pair{40, 30000});
    const auto higherHistoryMp = mp;
    Publish(true, 0, 10000);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.score == 10000 && rewardHistory.rank == 40 && rewardHistory.score == 30000);
    assert(mp == higherHistoryMp);
    ResetStores();
    historyServerUpdate = true;
    UiHook(rewardRva)(At(detail), metadata);
    assert(Get<Pair>(At(mp), 0xA0).rank == 41 && Get<Pair>(At(mp), 0xA0).score == 31000);
    historyServerUpdate = false;
    ResetStores();

    Publish(true, 0, 10000);
    Put(At(detail), 0x98, 2);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardMode == 2 && rewardCurrent.score == 2800 && rewardHistory.rank == 10);
    Publish(true, 1, 23000);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.rank == 78 && rewardCurrent.score == 23000);
    assert(rewardHistory.rank == 78 && rewardHistory.score == 23000);
    AssertNativeStores();
    Put(At(detail), 0xA8, 2);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.score == 2800 && rewardHistory.score == 2800);
    Put(At(detail), 0xA8, 0);
    Put(At(detail), 0xA4, 6u);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.score == 2800 && rewardHistory.rank == 10);
    Put(At(detail), 0x98, 3);
    const auto beforeRewardDmz = lookupCalls;
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardMode == 3 && lookupCalls == beforeRewardDmz);
    ResetStores();
    Publish(true, 0, 10000);
    Put(At(detail), 0xA0, 2);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.score == 5087 && rewardHistory.score == 5087);
    ResetStores();

    Publish(true, 0, 10007);
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardHistory.score == 10007);
    Put(At(detail), 0xA0, 2);
    Publish(false, 0, 10007);
    const auto beforeHistoricalDisable = rewardCalls;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeHistoricalDisable + 1);
    assert(rewardCurrent.score == 5087 && rewardHistory.score == 5087);
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeHistoricalDisable + 1);
    ResetStores();
    Publish(true, 0, 10008);
    UiHook(rewardRva)(At(detail), metadata);
    Put(At(detail), 0x9C, 3u);
    const auto beforeRewardSeasonChange = rewardCalls;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardSeasonChange + 1 && rewardHistory.score == 5087);
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardSeasonChange + 1);
    ResetStores();
    Publish(true, 0, 10009);
    UiHook(rewardRva)(At(detail), metadata);
    Put(At(detail), 0x98, 3);
    const auto beforeRewardDmzSwitch = rewardCalls;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardDmzSwitch + 1 && rewardMode == 3);
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardDmzSwitch + 1);
    ResetStores();

    Publish(true, 0, 10001);
    configReady = false;
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCurrent.score == 5087 && rewardHistory.rank == 20);
    configReady = true;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCurrent.score == 10001 && rewardHistory.score == 10001);
    AssertNativeStores();
    license_test::allowed = false;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardHistory.rank == 20 && rewardHistory.score == 5087);
    license_test::allowed = true;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardHistory.score == 10001);
    Publish(false, 0, 10001);
    Publish(true, 0, 10001);
    const auto beforeRewardToggle = rewardCalls;
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCalls == beforeRewardToggle + 1 && rewardHistory.score == 10001);

    nativeUiInvokesRewards = true;
    Publish(true, 0, 10002);
    const auto beforeNativeReward = rewardCalls;
    UiHook(detailMpRva)(At(detail), metadata);
    assert(rewardCalls == beforeNativeReward + 1 && rewardHistory.score == 10002);
    nativeUiInvokesRewards = false;
    nativeInitInvokesRewards = true;
    Publish(true, 0, 10003);
    const auto beforeInitialReward = rewardCalls;
    initialize(At(detail), 1, metadata);
    assert(rewardCalls == beforeInitialReward + 1 && rewardHistory.score == 10003);
    nativeInitInvokesRewards = false;

    Publish(true, 0, 10004);
    publishDuringRewards = true;
    rewardsReenterBadge = true;
    const auto beforeNestedReward = rewardCalls;
    UiHook(rewardRva)(At(detail), metadata);
    assert(rewardCalls == beforeNestedReward + 1 && rewardCurrent.score == 10004 && rewardHistory.score == 10004);
    assert(rendered.score == 10004);
    UiHook(timerRva)(At(detail), nullptr);
    assert(rewardCurrent.score == 24000 && rewardHistory.score == 24000);
    AssertNativeStores();
    assert(mp == rewardNativeMp && br == rewardNativeBr && local == rewardNativeLocal);
    std::puts("Rank rewards: current-season native milestones, scoped history, higher historical progress, MP/BR and historical isolation, live refresh, disable, access loss, lookup retry, nested publication and duplicate rebuild prevention passed");

    ResetStores();
    const auto setEntrance = reinterpret_cast<SetEntrance>(hooks.at(entranceRva));
    const Address entranceCallback = At(nativeAssets);
    const auto outerLobbyMp = mp, outerLobbyBr = br;
    const auto outerLobbyLocal = local;
    Publish(true, 0, 10000);
    setEntrance(At(entrance), 1, entranceCallback, metadata);
    assert(rendered.rank == 35 && rendered.score == 10000 && renderedLocal.score == 10000);
    assert(lastEntranceType == 1 && lastEntranceCallback == entranceCallback && lastEntranceMethod == metadata);
    assert(mp == outerLobbyMp && br == outerLobbyBr && local == outerLobbyLocal);
    entranceInvokesPrivate = true;
    publishDuringEntrance = true;
    setEntrance(At(entrance), 1, entranceCallback, metadata);
    assert(rendered.score == 10000 && renderedLocal.score == 10000);
    entranceInvokesPrivate = false;
    setEntrance(At(entrance), 1, entranceCallback, metadata);
    assert(rendered.score == 24000);
    setEntrance(At(entrance), 2, entranceCallback, metadata);
    assert(rendered.rank == 10 && rendered.score == 2800);
    Publish(true, 1, 23000);
    setEntrance(At(entrance), 2, entranceCallback, metadata);
    assert(rendered.rank == 78 && rendered.score == 23000 && renderedLocal.score == 23000);
    const auto beforeEntranceDmz = lookupCalls;
    setEntrance(At(entrance), 3, entranceCallback, metadata);
    assert(lastEntranceType == 3 && lookupCalls == beforeEntranceDmz);
    Publish(false, 1, 23000);
    setEntrance(At(entrance), 2, entranceCallback, metadata);
    assert(rendered.rank == 10 && rendered.score == 2800);
    AssertNativeStores();
    assert(entranceCalls > 0);
    std::puts("Rank lobby: public entrance cached reads, callback and metadata forwarding, nested publication, MP/BR and DMZ isolation, disabled restoration passed");

    ResetStores();
    arcade.fill(0);
    Put(At(view), 0x2E8, Address{0});
    Put(At(view), 0x2F8, At(arcade));
    Put(At(arcade), 0x1B0, At(mp)); Put(At(arcade), 0x1B8, At(br));
    Put(At(arcade), 0x1E8, At(local));
    arcadeMode = 1;
    profile_rank::Publish(true, 19021, true, 23000);
    UiHook(arcadeMpRva)(At(arcade), metadata);
    assert(rendered.score == 19021 && rendered.rank == 35);
    AssertNativeStores();
    arcadeMode = 2;
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 23000 && rendered.rank == 78);
    AssertNativeStores();
    profile_rank::Publish(true, 19500, true, 24000);
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 24000);
    Publish(false, 1, 0);
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 2800 && rendered.rank == 10);
    arcadeMode = 1;
    Publish(true, 0, 19500);
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 19500);
    license_test::allowed = false;
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 5087);
    license_test::allowed = true;
    configReady = false;
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 5087);
    configReady = true;
    UiHook(roomRva)(At(room), metadata);
    assert(rendered.score == 19500);
    AssertNativeStores();

    const auto setMember = reinterpret_cast<SetMemberRow>(hooks.at(memberSetterRva));
    member.fill(0); groupInfo.fill(0x55);
    Put(At(local), 0x78, std::uint64_t{0x123456789ABC});
    Put(At(groupInfo), 0x1B0, std::uint64_t{0x123456789ABC});
    Put(At(groupInfo), 0x9C, 20u); Put(At(groupInfo), 0x70, 5087);
    Put(At(groupInfo), 0xC0, 10u); Put(At(groupInfo), 0x28, 2800);
    const auto nativeGroup = groupInfo;
    auto expectedGroup = nativeGroup;
    Put(At(expectedGroup), 0x9C, 35u); Put(At(expectedGroup), 0x70, 19500);
    setMember(At(member), At(groupInfo), 1, At(nativeAssets), 4, true, 2, metadata);
    assert(shownGroup == expectedGroup && groupInfo == nativeGroup);
    assert(lastMemberType == 1 && lastMemberHandler == At(nativeAssets) && lastMemberPosition == 4);
    assert(lastMemberDynamic && lastMemberContext == 2 && lastMemberMethod == metadata);
    const int beforeMemberEdit = memberCalls;
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeMemberEdit);
    profile_rank::Publish(true, 19021, true, 23000);
    UiHook(memberUpdateRva)(At(member), metadata);
    Put(At(expectedGroup), 0x70, 19021);
    assert(memberCalls == beforeMemberEdit + 1 && shownGroup == expectedGroup && groupInfo == nativeGroup);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeMemberEdit + 1);
    expectedGroup = nativeGroup;
    Put(At(expectedGroup), 0xC0, 78u); Put(At(expectedGroup), 0x28, 23000);
    setMember(At(member), At(groupInfo), 2, At(nativeAssets), 3, false, 1, metadata);
    assert(shownGroup == expectedGroup && groupInfo == nativeGroup);
    license_test::allowed = false;
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(shownGroup == nativeGroup && groupInfo == nativeGroup);
    license_test::allowed = true;
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(shownGroup == expectedGroup && groupInfo == nativeGroup);
    Publish(false, 1, 0);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(shownGroup == nativeGroup);
    Publish(true, 1, 23000);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(shownGroup == expectedGroup);
    Put(At(local), 0x78, std::uint64_t{0x777777});
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(shownGroup == nativeGroup && groupInfo == nativeGroup);
    const int afterIdentityLoss = memberCalls;
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == afterIdentityLoss);
    Put(At(local), 0x78, std::uint64_t{0x123456789ABC});
    setMember(At(member), At(groupInfo), 3, At(nativeAssets), 0, false, 0, metadata);
    assert(shownGroup == nativeGroup && groupInfo == nativeGroup);
    Put(At(groupInfo), 0x1B0, std::uint64_t{0x777777});
    const auto otherGroup = groupInfo;
    setMember(At(member), At(groupInfo), 2, At(nativeAssets), 1, false, 0, metadata);
    assert(shownGroup == otherGroup && groupInfo == otherGroup);
    groupInfo = nativeGroup;
    setMember(At(member), At(groupInfo), 2, At(nativeAssets), 3, false, 1, metadata);
    const int beforeStaleMember = memberCalls;
    Put(At(member), 0x210, Address{0});
    Publish(true, 1, 24000);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeStaleMember && groupInfo == nativeGroup);

    managerLookupFails = true;
    profile_rank::Publish(true, 19000, true, 24000);
    nameControl.fill(0);
    lobbyLadder = 2;
    Put(At(member), 0x210, At(groupInfo));
    Put(At(member), 0x218, At(nameControl));
    Put(At(nameControl), 0x48, At(room));
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeStaleMember);
    Put(At(room), 0x1F0, At(nameControl));
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeStaleMember + 1 && groupInfo == nativeGroup);
    assert(lastMemberType == 2 && Get<int>(At(shownGroup), 0x28) == 24000);
    assert(rendered.score == 19000);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(memberCalls == beforeStaleMember + 1);
    profile_rank::Publish(true, 19400, true, 24000);
    UiHook(memberUpdateRva)(At(member), metadata);
    assert(rendered.score == 19400);
    managerLookupFails = false;
    AssertNativeStores();
    std::puts("Room alternate entrance and local nameplate: cached reads, MP/BR isolation, native argument forwarding, live edits, disable, access/identity loss, stale owner guards and scoped restoration passed");

    ResetStores();
    ConnectSelfRow();
    const auto setSelf = reinterpret_cast<SetSelfRow>(hooks.at(selfRowRva));
    const auto originalSelfInfo = selfInfo;
    Publish(true, 0, 10000);
    auto expectedRow = originalSelfInfo;
    Put(At(expectedRow), 0x5C, 35u);
    Put(At(expectedRow), 0xC0, std::uint64_t{10000});
    const auto rowNativeMp = mp, rowNativeBr = br;
    const auto rowNativeLocal = local;
    const auto rowNativePeer = alternateInfo;
    selfRowObserver = [&](Address shown) {
        assert(shown != At(selfInfo));
        assert(StoreHook(mpRva)(At(manager), nullptr) == At(mp));
        assert(StoreHook(localRva)(At(manager), nullptr) == At(local));
        assert(selfInfo == originalSelfInfo && alternateInfo == rowNativePeer);
        assert(mp == rowNativeMp && br == rowNativeBr && local == rowNativeLocal);
    };
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    selfRowObserver = {};
    assert(displayedRow == expectedRow && selfInfo == originalSelfInfo);
    assert(lastRowView == At(rankView) && lastRowInfo != At(selfInfo) && lastRowTab == At(rankTab) && lastRowMethod == metadata);
    AssertNativeStores();

    for (int id : {2, 10002, 20002}) {
        selectedRankId = id;
        Put(At(selfInfo), 0x24, id);
        setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
        assert(Get<unsigned>(At(displayedRow), 0x5C) == 35 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10000);
        assert(Get<int>(At(selfInfo), 0x24) == id && Get<unsigned>(At(selfInfo), 0x5C) == 20);
    }
    Publish(true, 1, 23000);
    for (int id : {1, 10001, 20001}) {
        selectedRankId = id;
        Put(At(selfInfo), 0x24, id);
        setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
        assert(Get<unsigned>(At(displayedRow), 0x58) == 78 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 23000);
        assert(Get<unsigned>(At(selfInfo), 0x58) == 10 && Get<std::uint64_t>(At(selfInfo), 0xC0) == 5087);
    }
    for (int id : {0, 3, 10003, 20003, 30001, 30002, -1}) {
        selectedRankId = id;
        Put(At(selfInfo), 0x24, id);
        const auto unrelatedRow = selfInfo;
        setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
        assert(displayedRow == unrelatedRow && selfInfo == unrelatedRow);
    }
    selfInfo = originalSelfInfo;
    selectedRankId = 2;
    Publish(true, 1, 23000);
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == originalSelfInfo);
    Publish(true, 0, 10000);
    Put(At(selfInfo), 0xA8, std::uint64_t{0x987654321});
    const auto otherPlayer = selfInfo;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == otherPlayer && selfInfo == otherPlayer);
    selfInfo = originalSelfInfo;
    Put(At(local), 0x78, std::uint64_t{0});
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == expectedRow && selfInfo == originalSelfInfo);
    Put(At(local), 0x78, std::uint64_t{0x123456789ABC});
    const auto rowsBeforeNull = selfRowCalls;
    setSelf(At(rankView), 0, At(rankTab), metadata);
    assert(selfRowCalls == rowsBeforeNull + 1 && lastRowInfo == 0);
    configReady = false;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == originalSelfInfo);
    configReady = true;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == expectedRow && selfInfo == originalSelfInfo);

    void* readonlyInfo = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(readonlyInfo != MAP_FAILED);
    std::memcpy(readonlyInfo, selfInfo.data(), selfInfo.size());
    assert(mprotect(readonlyInfo, size, PROT_READ) == 0);
    managedSizes[reinterpret_cast<Address>(readonlyInfo)] = selfInfo.size();
    setSelf(At(rankView), reinterpret_cast<Address>(readonlyInfo), At(rankTab), metadata);
    assert(displayedRow == expectedRow);
    assert(std::memcmp(readonlyInfo, originalSelfInfo.data(), originalSelfInfo.size()) == 0);
    managedSizes.erase(reinterpret_cast<Address>(readonlyInfo));
    munmap(readonlyInfo, size);

    failClone = true;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(lastRowInfo == At(selfInfo) && displayedRow == originalSelfInfo);
    assert(selfInfo == originalSelfInfo && alternateInfo == rowNativePeer);
    AssertNativeStores();
    failClone = false;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(lastRowInfo != At(selfInfo) && displayedRow == expectedRow);

    selfRowServerUpdate = true;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == expectedRow);
    assert(Get<unsigned>(At(selfInfo), 0x5C) == 21 && Get<std::uint64_t>(At(selfInfo), 0xC0) == 5400);
    assert(Get<std::uint64_t>(At(selfInfo), 0xB0) == 12345);
    assert(Get<unsigned>(At(selfInfo), 0x68) == 9 && Get<unsigned>(At(selfInfo), 0x64) == 10);
    selfRowServerUpdate = false;
    selfInfo = originalSelfInfo;
    Publish(true, 0, 10004);
    publishDuringSelfRow = true;
    selfRowReentersBadge = true;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == 10004 && rendered.score == 10004);
    assert(selfInfo == originalSelfInfo);
    Publish(true, 0, 10003);
    selfRowReentersTimer = true;
    const auto beforeSelfReentry = selfRowCalls;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(selfRowCalls == beforeSelfReentry + 1 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10003);
    assert(selfInfo == originalSelfInfo);

    ResetStores();
    ConnectSelfRow();
    Publish(true, 0, 10005);
    const auto beforeSelfTimer = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 1 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10005);
    assert(lastRankTabType == 0 && lastRankTab == 1);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 1);
    Publish(true, 0, 10006);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 2 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10006);
    Put(At(selfInfo), 0x5C, 22u);
    Put(At(selfInfo), 0xC0, std::uint64_t{5401});
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 3 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10006);
    assert(Get<unsigned>(At(selfInfo), 0x5C) == 22 && Get<std::uint64_t>(At(selfInfo), 0xC0) == 5401);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 3);
    license_test::allowed = false;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 4 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 5401);
    license_test::allowed = true;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 5 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10006);
    Publish(false, 0, 10006);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 6 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 5401);
    Publish(true, 0, 10006);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 7);
    Publish(false, 0, 10006);
    Publish(true, 0, 10006);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTimer + 8);

    selectedRankId = 1;
    const auto beforeStaleSelf = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeStaleSelf);
    selectedRankId = 2;
    Put(At(selfInfo), 0x24, 1);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeStaleSelf);
    Put(At(selfInfo), 0x24, 2);
    Put(At(rankProtocol), 0x28, At(alternateInfo));
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeStaleSelf + 1 && lastRowInfo != At(alternateInfo));
    assert(alternateInfo == originalSelfInfo);

    Publish(true, 0, 10007);
    configReady = false;
    UiHook(timerRva)(At(detail), metadata);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == 5087);
    configReady = true;
    const auto beforeSelfRetry = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfRetry + 1 && Get<std::uint64_t>(At(displayedRow), 0xC0) == 10007);
    selectedTabInfo = At(alternateTab);
    const auto beforeSelfTabChange = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTabChange + 1 && lastRowTab == At(alternateTab));
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSelfTabChange + 1);
    Put(At(alternateInfo), 0xA8, std::uint64_t{0x777777});
    const auto beforeSourceUidChange = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSourceUidChange + 1 && displayedRow == alternateInfo);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeSourceUidChange + 1);
    Put(At(alternateInfo), 0xA8, std::uint64_t{0x123456789ABC});
    UiHook(timerRva)(At(detail), metadata);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == 10007);
    Put(At(local), 0x78, std::uint64_t{0x888888});
    const auto beforeLocalUidChange = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeLocalUidChange + 1 && displayedRow == alternateInfo);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeLocalUidChange + 1);
    Put(At(local), 0x78, std::uint64_t{0x123456789ABC});
    UiHook(timerRva)(At(detail), metadata);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == 10007);
    ResetStores();
    ConnectSelfRow();
    Put(At(selfInfo), 0x24, 0);
    const auto zeroIdNativeRow = selfInfo;
    Publish(true, 0, 10008);
    auto zeroIdExpectedRow = zeroIdNativeRow;
    Put(At(zeroIdExpectedRow), 0x5C, 35u);
    Put(At(zeroIdExpectedRow), 0xC0, std::uint64_t{10008});
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == zeroIdExpectedRow && selfInfo == zeroIdNativeRow);
    assert(Get<int>(At(displayedRow), 0x24) == 0);
    const auto beforeZeroIdTimer = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdTimer);
    Publish(false, 0, 10008);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdTimer + 1 && displayedRow == zeroIdNativeRow);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdTimer + 1);
    Publish(true, 1, 23000);
    selectedRankId = 1;
    Put(At(rankProtocol), 0x18, 1);
    UiHook(timerRva)(At(detail), metadata);
    zeroIdExpectedRow = zeroIdNativeRow;
    Put(At(zeroIdExpectedRow), 0x58, 78u);
    Put(At(zeroIdExpectedRow), 0xC0, std::uint64_t{23000});
    assert(displayedRow == zeroIdExpectedRow && selfInfo == zeroIdNativeRow);
    const auto beforeZeroIdStaleSelection = selfRowCalls;
    selectedRankId = 2;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdStaleSelection);
    selectedRankId = 1;
    Put(At(selfInfo), 0x24, 2);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdStaleSelection);
    Put(At(selfInfo), 0x24, 0);
    Put(At(selfInfo), 0xA8, std::uint64_t{0x777777});
    const auto zeroIdOtherPlayer = selfInfo;
    UiHook(timerRva)(At(detail), metadata);
    assert(displayedRow == zeroIdOtherPlayer && selfInfo == zeroIdOtherPlayer);
    const auto beforeZeroIdIdle = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdIdle);
    Put(At(selfInfo), 0xA8, std::uint64_t{0x123456789ABC});
    UiHook(timerRva)(At(detail), metadata);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == 23000);
    selectedRankId = 3;
    Put(At(rankProtocol), 0x18, 3);
    const auto beforeZeroIdUnknown = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdUnknown + 1 && displayedRow == zeroIdNativeRow);
    assert(selfInfo == zeroIdNativeRow);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeZeroIdUnknown + 1);
    ResetStores();
    ConnectSelfRow();
    Put(At(selfInfo), 0x24, 0);
    const auto initialZeroIdRow = selfInfo;
    const auto initialOtherRow = alternateInfo;
    Publish(true, 0, 10009);
    const auto beforeInitialShow = showRankCalls;
    UiHook(showRankRva)(At(rankChild), metadata);
    auto initialExpected = initialZeroIdRow;
    Put(At(initialExpected), 0x5C, 35u);
    Put(At(initialExpected), 0xC0, std::uint64_t{10009});
    assert(showRankCalls == beforeInitialShow + 1 && lastShowRankMethod == metadata);
    assert(displayedRow == initialExpected && selfInfo == initialZeroIdRow);
    assert(showBeforeRow == initialZeroIdRow && showAfterRow == initialZeroIdRow);
    assert(showOtherRow == initialOtherRow && alternateInfo == initialOtherRow);
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == initialExpected);
    nestedInvalidShow = true;
    UiHook(showRankRva)(At(rankChild), metadata);
    assert(displayedRow == initialExpected && selfInfo == initialZeroIdRow);
    assert(lastShowRankMethod == metadata);
    Publish(true, 1, 23000);
    selectedRankId = 1;
    Put(At(rankProtocol), 0x18, 1);
    UiHook(showRankRva)(At(rankChild), metadata);
    initialExpected = initialZeroIdRow;
    Put(At(initialExpected), 0x58, 78u);
    Put(At(initialExpected), 0xC0, std::uint64_t{23000});
    assert(displayedRow == initialExpected && selfInfo == initialZeroIdRow);
    assert(showBeforeRow == initialZeroIdRow && showAfterRow == initialZeroIdRow);
    selectedRankId = 2;
    UiHook(showRankRva)(At(rankChild), metadata);
    assert(displayedRow == initialZeroIdRow && selfInfo == initialZeroIdRow);
    selectedRankId = 3;
    Put(At(rankProtocol), 0x18, 3);
    UiHook(showRankRva)(At(rankChild), metadata);
    assert(displayedRow == initialZeroIdRow && selfInfo == initialZeroIdRow);
    AssertNativeStores();
    ResetStores();
    std::puts("Rank self row: cloned display records, unchanged source during callbacks, local UID only, exact ladder IDs, external updates, native pulse edits/disable/access loss, stale-response guards and configuration retry passed");

    ResetStores();
    ConnectSelfRow();
    constexpr unsigned unlisted = 0;
    const auto checkPosition = [&](int points, unsigned expected) {
        const auto native = selfInfo;
        const auto nativePercent = Get<unsigned>(At(selfInfo), 0x64);
        const auto otherRows = loadedPlayers;
        const auto nativeList = loadedList;
        const auto nativeItems = loadedItems;
        Publish(true, selectedRankId == 1 ? 1 : 0, points);
        UiHook(showRankRva)(At(rankChild), metadata);
        assert(Get<unsigned>(At(displayedRow), 0x68) == expected);
        assert(Get<unsigned>(At(displayedRow), 0x64) ==
            (expected == unlisted ? nativePercent : 0));
        assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == static_cast<unsigned>(points));
        assert(selfInfo == native && loadedPlayers == otherRows);
        assert(loadedList == nativeList && loadedItems == nativeItems);
        AssertNativeStores();
    };
    ConnectRankList({{17, 20000}, {18, 19500}, {19, 19021}, {20, 17980}});
    checkPosition(19021, 20);
    checkPosition(19022, 19);
    checkPosition(19700, 18);
    checkPosition(21000, unlisted);
    checkPosition(17000, unlisted);

    ConnectRankList({{0, 23000}, {1, 20000}, {2, 17980}});
    checkPosition(19021, unlisted);
    ConnectRankList({{1, 23000}, {2, 20000}, {3, 17980}});
    checkPosition(24000, 1);
    Put(At(rankProtocol), 0x20, 1);
    checkPosition(24000, 1);
    Put(At(rankProtocol), 0x20, 0);

    ConnectRankList({{17, 20000}, {20, 17980}});
    checkPosition(19021, unlisted);
    ConnectRankList({{17, 20000}, {18, 19021}, {20, 17980}});
    checkPosition(19021, unlisted);
    ConnectRankList({{17, 17980}, {18, 20000}});
    checkPosition(19021, unlisted);
    ConnectRankList({{17, 20000}, {18, 17980}});
    Put(At(loadedPlayers[1]), 0x24, 1);
    checkPosition(19021, unlisted);
    Put(At(loadedPlayers[1]), 0x24, 2);
    Put(At(loadedItems), 0x18, Address{1});
    checkPosition(19021, unlisted);

    Put(At(selfInfo), 0x68, 18u);
    ConnectRankList({{17, 23000}, {18, 22000}, {19, 21000}, {20, 20000}, {21, 18000}});
    Put(At(loadedPlayers[1]), 0xA8, Get<std::uint64_t>(At(selfInfo), 0xA8));
    checkPosition(19021, 20);
    Put(At(selfInfo), 0x68, unlisted);

    ConnectRankList({{17, 20000}, {18, 19500}, {19, 18000}});
    checkPosition(19021, 19);
    const auto beforeLoadedUpdate = selfRowCalls;
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeLoadedUpdate);
    Put(At(loadedPlayers[1]), 0xC0, std::uint64_t{19000});
    TouchRankList();
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeLoadedUpdate + 1 && Get<unsigned>(At(displayedRow), 0x68) == 18);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeLoadedUpdate + 1);
    Publish(false, 0, 19021);
    UiHook(timerRva)(At(detail), metadata);
    assert(displayedRow == selfInfo);

    ConnectSelfRow();
    ConnectRankList({{17, 20000}, {18, 19021}, {19, 17980}});
    Put(At(loadedPlayers[2]), 0xB0, std::uint64_t{90000});
    checkPosition(19021, 19);
    assert(Get<std::uint64_t>(At(displayedRow), 0xB0) == 90000);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC8) == 0);
    const auto beforePeerEffectChange = selfRowCalls;
    Put(At(loadedPlayers[2]), 0xB0, std::uint64_t{0});
    TouchRankList();
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforePeerEffectChange + 1);
    assert(Get<std::uint64_t>(At(displayedRow), 0xB0) == 0);
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforePeerEffectChange + 1);
    selectedRankId = 1;
    Put(At(rankProtocol), 0x18, 1);
    Put(At(selfInfo), 0x24, 1);
    ConnectRankList({{17, 20000}, {18, 17980}});
    Put(At(loadedPlayers[1]), 0xC8, std::uint64_t{91000});
    Put(At(loadedPlayers[1]), 0xB0, std::uint64_t{92000});
    checkPosition(19021, 18);
    assert(Get<std::uint64_t>(At(displayedRow), 0xB0) == 0);
    assert(Get<std::uint64_t>(At(displayedRow), 0xC8) == 91000);
    const auto beforeExpiryUpdate = selfRowCalls;
    Put(At(selfInfo), 0xC8, std::uint64_t{12345});
    UiHook(timerRva)(At(detail), metadata);
    assert(selfRowCalls == beforeExpiryUpdate + 1);
    assert(Get<std::uint64_t>(At(selfInfo), 0xC8) == 12345);
    Publish(false, 1, 19021);
    UiHook(timerRva)(At(detail), metadata);
    assert(displayedRow == selfInfo);
    ResetStores();
    std::puts("Leaderboard preview: native MP/BR peer icon expiry, loaded score placement, ties, gaps, original own row removal, live edits, idle stability and restoration passed");

    {
        profile_copy::Publish(true);
        ResetStores();
        ConnectSelfRow();
        ConnectRankList({{1, 24000}, {2, 23000}, {101, 22000}});
        Put(At(loadedPlayers[0]), 0x60, 253u);
        Put(At(loadedPlayers[0]), 0x80, EncodeName(Text(u"PLAYERé😀"), nullptr));
        Put(At(loadedPlayers[0]), 0xA0, At(topPicture));
        Put(At(loadedPlayers[0]), 0xB0, std::uint64_t{12345});
        Put(At(loadedPlayers[1]), 0x60, 418u);
        Put(At(loadedPlayers[1]), 0x80, EncodeName(Text(u"RIVAL"), nullptr));
        UiHook(showRankRva)(At(rankChild), metadata);
        profile_copy::Catalog catalog;
        profile_copy::Snapshot(catalog);
        assert(catalog.counts[0] == 2 && catalog.counts[1] == 0);
        assert(catalog.entries[0][0].mode == 0 && catalog.entries[0][0].rank == 1 &&
            catalog.entries[0][0].level == 253 && catalog.entries[0][0].points == 24000 &&
            catalog.entries[0][0].player == 0x100 &&
            catalog.entries[0][0].picture == At(topPicture) &&
            catalog.entries[0][0].effectExpiry == 12345u &&
            std::strcmp(catalog.entries[0][0].name, u8"PLAYERé😀") == 0);
        assert(catalog.entries[0][1].rank == 2 && catalog.entries[0][1].player == 0x101 &&
            catalog.entries[0][1].level == 418 && std::strcmp(catalog.entries[0][1].name, "RIVAL") == 0);
        license_test::allowed = false;
        Put(At(loadedPlayers[0]), 0xC0, std::uint64_t{25000});
        UiHook(showRankRva)(At(rankChild), metadata);
        profile_copy::Snapshot(catalog);
        assert(catalog.entries[0][0].points == 24000);
        license_test::allowed = true;
        UiHook(showRankRva)(At(rankChild), metadata);
        profile_copy::Snapshot(catalog);
        assert(catalog.entries[0][0].points == 25000);
        selectedRankId = 1;
        Put(At(rankProtocol), 0x18, 1);
        Put(At(selfInfo), 0x24, 1);
        ConnectRankList({{1, 44109}});
        Put(At(loadedPlayers[0]), 0x60, 300u);
        Put(At(loadedPlayers[0]), 0x80, EncodeName(Text(u"RIVAL"), nullptr));
        Put(At(loadedPlayers[0]), 0xA0, At(topPicture));
        UiHook(showRankRva)(At(rankChild), metadata);
        profile_copy::Snapshot(catalog);
        assert(catalog.counts[0] == 2 && catalog.counts[1] == 1);
        assert(catalog.entries[1][0].mode == 1 && catalog.entries[1][0].rank == 1 &&
            catalog.entries[1][0].level == 300 && catalog.entries[1][0].points == 44109 &&
            catalog.entries[1][0].picture == At(topPicture) &&
            std::strcmp(catalog.entries[1][0].name, "RIVAL") == 0);
        profile_copy::Publish(false);
        ResetStores();
        ConnectSelfRow();
        ConnectRankList({{1, 25000}, {2, 23000}});
        profile_display::Publish(true, 25000, false, 0, false, 1, false, "");
        profile_copy::Publish(true, 0, 1, 0x100);
        UiHook(showRankRva)(At(rankChild), metadata);
        {
            const auto paintedList = Get<Address>(At(easyController), 0xB0);
            const auto paintedItems = Get<Address>(paintedList, 0x10);
            assert(paintedList == At(guiList) && Get<int>(paintedList, 0x18) == 2);
            const auto first = Get<Address>(paintedItems, 0x20);
            assert(Get<std::uint64_t>(first, 0xA8) == 0x100);
            assert(Get<unsigned>(first, 0x68) == 1 && Get<std::uint64_t>(first, 0xC0) == 25000);
            const auto next = Get<Address>(paintedItems, 0x20 + sizeof(Address));
            assert(Get<std::uint64_t>(next, 0xA8) == 0x101 && Get<unsigned>(next, 0x68) == 2);
            assert(Get<unsigned>(At(displayedRow), 0x68) == 1 &&
                Get<std::uint64_t>(At(displayedRow), 0xC0) == 25000 &&
                Get<std::uint64_t>(At(displayedRow), 0xA8) == 0x100);
        }
        profile_display::Publish(false, 0, false, 0, false, 1, false, "");
        profile_copy::Publish(false);
        ResetStores();
        std::puts("Copy catalog: top-100 capture, UTF-8 names, avatar/expiry, license gate, MP/BR separation, target preservation and snapshot passed");
    }

    Publish(false, 0, 0);
    profile_rank::Publish(true, 10000, true, 23000);
    UiHook(lobbyMpRva)(At(entrance), nullptr);
    assert(rendered.score == 10000 && rendered.rank == 35);
    Put(At(entrance), 0xB0, 2);
    UiHook(lobbyBrRva)(At(entrance), nullptr);
    assert(rendered.score == 23000 && rendered.rank == 78);
    profile_rank::Publish(false, 10000, true, 23000);
    UiHook(detailMpRva)(At(detail), nullptr);
    assert(rendered.score == 5087);
    Put(At(detail), 0x98, 2);
    UiHook(detailBrRva)(At(detail), nullptr);
    assert(rendered.score == 23000);
    AssertNativeStores();
    ResetStores();
    Publish(false, 0, 0);
    std::thread publisher([] {
        for (int i = 0; i < 1000; ++i) {
            profile_rank::Publish(true, 11111, false, 0);
            profile_rank::Publish(false, 0, true, 22222);
        }
    });
    for (int i = 0; i < 1000; ++i) {
        UiHook(detailMpRva)(At(detail), nullptr);
        assert(rendered.score == 5087 || rendered.score == 11111);
        assert(rendered.rank == (rendered.score == 5087 ? 20 : 35));
        AssertNativeStores();
    }
    publisher.join();
    Publish(false, 0, 0);
    std::puts("Native rank display: independent MP/BR stores, current-season lookup/retry, paired score/rank, native UI callbacks, live refresh/disable, scoped restoration, server-update preservation, nested views, read-only fallback, access and hook retry passed");
    ConnectSelfRow();
    member.fill(0);groupInfo.fill(0);
    Put(At(groupInfo),0x1B0,std::uint64_t{0x123456789ABC});
    Put(At(groupInfo),0x5C,418);
    Put(At(groupInfo),0x9C,20u);Put(At(groupInfo),0x70,5087);
    const auto nativeProfileGroup=groupInfo;
    profile_display::Publish(false,0,false,0,true,500,true,u8"PLAYERé😀");
    assert(profile_display::Install(base,AllocateString,EncodeName));
    Put(At(groupInfo),0x1B0,std::uint64_t{0x777777});
    setMember(At(member),At(groupInfo),1,At(nativeAssets),0,false,0,metadata);
    assert(Get<int>(At(shownGroup),0x5C)==418 && paintedName==u"native");
    groupInfo=nativeProfileGroup;

    setMember(At(member),At(groupInfo),1,At(nativeAssets),0,false,0,metadata);
    assert(Get<int>(At(shownGroup),0x5C)==500 && groupInfo==nativeProfileGroup);
    assert(paintedName==u"PLAYERé😀");
    profile_display::Publish(false,0,false,0,true,499,true,"NEXT");
    UiHook(memberUpdateRva)(At(member),metadata);
    assert(Get<int>(At(shownGroup),0x5C)==499 && paintedName==u"NEXT");
    assert(groupInfo==nativeProfileGroup);
    profile_display::Publish(false,0,false,0,false,499,false,"NEXT");
    UiHook(memberUpdateRva)(At(member),metadata);
    assert(shownGroup==nativeProfileGroup && paintedName==u"native");

    ConnectSelfRow();
    Put(At(selfInfo), 0x60, 418u);
    const auto nameOnlySource = selfInfo;
    const auto nameOnlyPeer = alternateInfo;
    const auto nameOnlyMp = mp, nameOnlyBr = br;
    const auto nameOnlyLocal = local;
    profile_display::Publish(false, 0, false, 0, false, 1, true, "NAME ONLY");
    selfRowObserver = [&](Address shown) {
        assert(shown != At(selfInfo));
        assert(selfInfo == nameOnlySource && alternateInfo == nameOnlyPeer);
        assert(mp == nameOnlyMp && br == nameOnlyBr && local == nameOnlyLocal);
    };
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    selfRowObserver = {};
    assert(Get<unsigned>(At(displayedRow), 0x60) == 418);
    assert(Get<unsigned>(At(displayedRow), 0x5C) == Get<unsigned>(At(selfInfo), 0x5C));
    assert(Get<std::uint64_t>(At(displayedRow), 0xC0) == Get<std::uint64_t>(At(selfInfo), 0xC0));
    const auto nameOnlyBytes = Get<Address>(At(displayedRow), 0x80);
    assert(Get<Address>(nameOnlyBytes, 0x18) == 9 &&
        std::memcmp(reinterpret_cast<void*>(nameOnlyBytes + 0x20), "NAME ONLY", 9) == 0);
    failClone = true;
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(lastRowInfo == At(selfInfo) && displayedRow == nameOnlySource);
    failClone = false;
    profile_display::Publish(false, 0, false, 0, false, 1, false, "NAME ONLY");
    setSelf(At(rankView), At(selfInfo), At(rankTab), metadata);
    assert(displayedRow == nameOnlySource && selfInfo == nameOnlySource);

    ConnectSelfRow();
    ConnectRankList({{17,20000},{18,19500},{19,18000}});
    const auto peerSource=loadedPlayers;
    const auto ownSource=selfInfo;
    profile_display::Publish(true,19021,false,0,true,500,true,"NEXT");
    failArray=true;
    const auto beforeArrayFailure=listPaints;
    UiHook(showRankRva)(At(rankChild),metadata);
    assert(listPaints==beforeArrayFailure && Get<Address>(At(easyController),0xB0)==At(guiList));
    assert(Get<unsigned>(At(displayedRow),0x68)==19);
    failArray=false;
    UiHook(showRankRva)(At(rankChild),metadata);
    auto paintedList=Get<Address>(At(easyController),0xB0);
    auto paintedItems=Get<Address>(paintedList,0x10);
    assert(Get<int>(paintedList,0x18)==4);
    auto inserted=Get<Address>(paintedItems,0x20+2*sizeof(Address));
    assert(Get<std::uint64_t>(inserted,0xA8)==0x123456789ABC);
    assert(Get<std::uint64_t>(inserted,0xC0)==19021 && Get<unsigned>(inserted,0x68)==19);
    assert(Get<unsigned>(inserted,0x60)==500);
    auto nickname=Get<Address>(inserted,0x80);
    assert(Get<Address>(nickname,0x18)==4 &&
        std::memcmp(reinterpret_cast<void*>(nickname+0x20),"NEXT",4)==0);
    const auto following=Get<Address>(paintedItems,0x20+3*sizeof(Address));
    assert(Get<std::uint64_t>(following,0xA8)==0x102 && Get<unsigned>(following,0x68)==20);
    assert(loadedPlayers==peerSource && selfInfo==ownSource);
    ConnectRankList({{1,24000},{2,23000},{3,22000},{4,21000},{5,20000},{6,19000}});
    profile_display::Publish(true,19500,false,0,true,500,true,"NEXT");
    UiHook(showRankRva)(At(rankChild),metadata);
    paintedList=Get<Address>(At(easyController),0xB0);
    paintedItems=Get<Address>(paintedList,0x10);
    assert(Get<int>(paintedList,0x18)==7 && Get<Address>(paintedItems,0x18)>=7);
    inserted=Get<Address>(paintedItems,0x20+5*sizeof(Address));
    assert(Get<std::uint64_t>(inserted,0xA8)==0x123456789ABC);
    profile_display::Publish(false,0,false,0,false,500,false,"NEXT");
    UiHook(timerRva)(At(detail),metadata);
    assert(Get<int>(At(guiList),0x18)==6 && Get<Address>(At(easyController),0xB0)==At(guiList));
    assert(selfInfo==ownSource);
    std::puts("Native names, levels and scrolling list: ASCII/Unicode, independent toggles, source restoration, managed own-row insertion, row identities and list growth passed");

    ResetStores();
    ConnectSelfRow();
    constexpr std::uint64_t ownId = 0x123456789ABC;
    selfInfo.fill(0);
    rankRow.fill(0); nameLabel.fill(0); levelLabel.fill(0); scoreLabel.fill(0); listView.fill(0); otherListView.fill(0);
    Put(At(rankView), 0x1B0, At(rankRow));
    Put(At(rankRow), 0x130, At(rowHead)); Put(At(rankRow), 0x138, At(nameLabel));
    Put(At(rankRow), 0x148, At(rowSmallBadge)); Put(At(rankRow), 0x150, At(levelLabel));
    Put(At(rankRow), 0x180, At(scoreLabel));
    Put(At(local), 0x68, Text(accountName)); Put(At(local), 0x1F0, At(ownPicture));
    Put(At(local), 0x250, At(levelInfo)); Put(At(levelInfo), 0x14, 253u);
    Put(At(rankChild), 0x48, At(detail));
    Put(At(easyController), 0x40, At(listView)); Put(At(easyController), 0x48, At(rankChild));
    Put(At(listView), 0x40, At(easyController));
    const auto showBoard = [&] { UiHook(showRankRva)(At(rankChild), metadata); };
    const auto tick = [&](int frames) { while (frames-- > 0) UiHook(listTickRva)(At(listView), metadata); };
    const auto rowReads = [&](const std::u16string& name, const std::u16string& level, const std::u16string& score, unsigned rank) {
        return Shown(At(nameLabel)) == name && Shown(At(levelLabel)) == level && Shown(At(scoreLabel)) == score &&
            Get<unsigned>(At(rowBadge), 0) == rank && Get<Address>(At(rowSmallBadge), 0) == Address{0x5000} + rank;
    };
    const auto listed = [&](int index) {
        return Get<Address>(Get<Address>(Get<Address>(At(easyController), 0xB0), 0x10), 0x20 + index * sizeof(Address));
    };
    const auto nativeList = [&] { return Get<Address>(At(easyController), 0xB0) == At(guiList); };
    ConnectRankList({{1, 24000}, {2, 23000}, {3, 22000}});
    const auto boardRecords = loadedPlayers;
    const auto blankRecord = selfInfo;
    Publish(false, 0, 0);
    showBoard();
    assert(rowReads(accountName, u"253", u"3495", 20) && lastRowInfo == At(selfInfo));
    for (const bool account : {false, true}) {
        rowDrawsAccount = account;
        profile_display::Publish(true, 10000, false, 0, true, 300, true, "PLAYER");
        showBoard();
        assert(rowReads(u"PLAYER", u"300", u"10000", 35));
        assert(Get<unsigned>(At(displayedRow), 0x68) == 0 && nativeList());
        assert(Get<std::uint64_t>(At(displayedRow), 0xA8) == ownId && Get<int>(At(displayedRow), 0x24) == 2);
        assert(Get<Address>(At(displayedRow), 0xA0) == At(ownPicture) && Get<Address>(At(rowHead), 0) == At(ownPicture));

        profile_display::Publish(true, 25000, false, 0, true, 300, true, "PLAYER");
        const auto shows = showRankCalls, draws = selfRowCalls;
        for (int frame = 0; frame < 30; ++frame) UiHook(listTickRva)(At(otherListView), metadata);
        assert(selfRowCalls == draws);
        tick(10);
        assert(selfRowCalls == draws + 1 && rowReads(u"PLAYER", u"300", u"25000", 35));
        assert(Get<unsigned>(At(displayedRow), 0x68) == 1 && !nativeList());
        assert(Get<std::uint64_t>(listed(0), 0xA8) == ownId && Get<unsigned>(listed(0), 0x68) == 1);
        assert(Nickname(listed(0)) == u"PLAYER" && Get<unsigned>(listed(0), 0x60) == 300);
        assert(Get<Address>(listed(0), 0xA0) == At(ownPicture));
        for (int index = 1; index < 4; ++index)
            assert(Get<std::uint64_t>(listed(index), 0xA8) == 0xFFu + index && Get<unsigned>(listed(index), 0x68) == index + 1u);
        tick(30);
        assert(selfRowCalls == draws + 1 && showRankCalls == shows);
        assert(selfInfo == blankRecord && loadedPlayers == boardRecords);

        Put(At(nameLabel), 0x158, Get<Address>(At(local), 0x68));
        tick(10);
        assert(Shown(At(nameLabel)) == u"PLAYER" && selfRowCalls == draws + 1);

        ConnectRankList({{1, 24000}, {2, 23000}, {3, 22000}, {4, 21000}});
        Put(At(easyController), 0xB0, At(guiList));
        tick(10);
        assert(!nativeList() && Get<std::uint64_t>(listed(0), 0xA8) == ownId && showRankCalls == shows);
        assert(Get<std::uint64_t>(listed(4), 0xA8) == 0x103 && Get<unsigned>(listed(4), 0x68) == 5);
        Put(At(easyController), 0xB0, At(guiList));
        tick(10);
        assert(!nativeList() && Get<std::uint64_t>(listed(0), 0xA8) == ownId && showRankCalls == shows);
        const auto settled = selfRowCalls;
        tick(30);
        assert(selfRowCalls == settled);
        deferList = true;
        ConnectRankList({{1, 24000}, {2, 23000}, {3, 22000}});
        tick(10);
        const auto paints = listPaints;
        tick(30);
        assert(listPaints == paints);
        deferList = false;
        TouchRankList();
        tick(10);
        assert(!nativeList() && listPaints == paints + 1);

        setSelf(At(rankView), 0, 0, metadata);
        const auto hidden = selfRowCalls;
        tick(30);
        assert(selfRowCalls == hidden);
        showBoard();

        configReady = false;
        tick(10);
        assert(Shown(At(nameLabel)) == u"PLAYER" && Shown(At(scoreLabel)) == u"3495" && nativeList());
        const auto waiting = selfRowCalls;
        tick(30);
        assert(selfRowCalls == waiting);
        configReady = true;
        tick(10);
        assert(rowReads(u"PLAYER", u"300", u"25000", 35) && !nativeList());

        Publish(true, 0, 10000);
        tick(10);
        assert(rowReads(accountName, u"253", u"10000", 35) && nativeList());
        profile_display::Publish(false, 0, false, 0, true, 300, false, "PLAYER");
        tick(10);
        assert(rowReads(accountName, u"300", u"3495", 20));
        const auto writes = labelWrites;
        tick(30);
        assert(labelWrites == writes);

        license_test::allowed = false;
        tick(10);
        assert(rowReads(accountName, u"253", u"3495", 20));
        license_test::allowed = true;
        Publish(false, 0, 0);
        tick(10);
        assert(rowReads(accountName, u"253", u"3495", 20) && selfInfo == blankRecord);
    }
    rowDrawsAccount = false;
    selectedRankId = 1;
    Put(At(rankProtocol), 0x18, 1);
    ConnectRankList({{1, 24000}, {2, 23000}});
    Publish(true, 1, 23000);
    showBoard();
    assert(rowReads(accountName, u"253", u"23000", 78) && Get<unsigned>(At(displayedRow), 0x68) == 0);
    Publish(true, 1, 23500);
    tick(10);
    assert(Get<unsigned>(At(displayedRow), 0x68) == 2 && Get<std::uint64_t>(listed(1), 0xA8) == ownId);
    AssertNativeStores();
    std::puts("Not on the leaderboard: blank game record filled from the account, badges, points, name and level, first place in the list, paging, tab switches, pending season and restoration passed");

    ResetStores();
    Put(At(local), 0x78, ownId);
    Put(At(local), 0x68, Text(accountName)); Put(At(local), 0x1F0, At(ownPicture));
    Put(At(local), 0x250, At(levelInfo)); Put(At(levelInfo), 0x14, 253u);
    Put(At(detail), 0x118, At(rankChild));
    selectedRankId = 2;
    Put(At(rankProtocol), 0x18, 2);
    ConnectRankList({{1, 24000}, {2, 23000}, {3, 22000}});
    Put(At(loadedPlayers[0]), 0x80, EncodeName(Text(u"Top\u2605Dog"), nullptr));
    Put(At(loadedPlayers[0]), 0x60, 451u);
    Put(At(loadedPlayers[0]), 0x5C, 36u);
    Put(At(loadedPlayers[0]), 0xA0, At(topPicture));
    const auto copyRecords = loadedPlayers;
    profile_copy::Publish(true, 0, 1, 0x100);
    profile_display::Publish(true, 24000, true, 24000, true, 451, true, "Top\u2605Dog");
    showBoard();
    tick(10);
    assert(Shown(At(nameLabel)) == u"Top\u2605Dog" && Shown(At(levelLabel)) == u"451" &&
        Shown(At(scoreLabel)) == u"24000" && Get<unsigned>(At(rowBadge), 0) == 35);
    assert(Get<unsigned>(At(displayedRow), 0x68) == 1 && Get<std::uint64_t>(At(displayedRow), 0xA8) == 0x100 &&
        Get<Address>(At(displayedRow), 0xA0) == At(topPicture) &&
        Get<Address>(At(rowHead), 0) == At(topPicture));
    assert(nativeList());
    assert(Get<int>(At(guiList), 0x18) == 3);
    assert(Get<std::uint64_t>(listed(0), 0xA8) == 0x100 && Get<unsigned>(listed(0), 0x68) == 1 &&
        Nickname(listed(0)) == u"Top\u2605Dog" && Get<unsigned>(listed(0), 0x60) == 451);
    assert(Get<unsigned>(listed(1), 0x68) == 2 && Get<std::uint64_t>(listed(1), 0xA8) == 0x101);
    assert(Get<unsigned>(listed(2), 0x68) == 3 && Get<std::uint64_t>(listed(2), 0xA8) == 0x102);
    assert(loadedPlayers == copyRecords && selfInfo == blankRecord);
    setMember(At(member), At(groupInfo), 1, At(nativeAssets), 0, false, 0, metadata);
    assert(paintedName == u"Top\u2605Dog" && Get<int>(At(shownGroup), 0x5C) == 451 &&
        Get<int>(At(shownGroup), 0x70) == 24000);
    assert(groupInfo == nativeProfileGroup);
    const auto nativeLocalName = Get<Address>(At(local), 0x68);
    const auto nativeLocalPicture = Get<Address>(At(local), 0x1F0);
    const auto levelHook = reinterpret_cast<int(*)(Address, Method)>(hooks.at(levelDisplayRva));
    assert(levelHook(At(local), metadata) == 451);
    assert(ManagedText(Get<Address>(At(local), 0x68)) == u"Top\u2605Dog");
    assert(Get<Address>(At(local), 0x1F0) == At(topPicture));
    assert(Get<int>(At(levelInfo), 0x14) == 451);
    profile_copy::Publish(false);
    profile_display::Publish(false, 0, false, 0, false, 1, false, "");
    tick(10);
    UiHook(memberUpdateRva)(At(member), metadata);
    showBoard();
    assert(Shown(At(nameLabel)) == accountName && Shown(At(scoreLabel)) == u"3495" && nativeList());
    assert(paintedName == u"native");
    assert(Get<Address>(At(local), 0x68) == nativeLocalName &&
        Get<Address>(At(local), 0x1F0) == nativeLocalPicture &&
        Get<int>(At(levelInfo), 0x14) == 253);
    assert(levelHook(At(local), metadata) == 253);
    std::puts("Copy picker: chosen leaderboard player row stays intact; own row copies avatar, name, level, rank and points; lobby nameplate copies name, level and points; restored when off");

    ResetStores();
    ConnectSelfRow();

    const auto fxCheck=reinterpret_cast<bool(*)(Address,std::uint64_t,std::uint64_t,Method)>(
        hooks.at(memberFxEligibilityRva));
    Publish(true,0,10000);
    const int fxBefore=memberFxCalls;
    setMember(At(member),At(groupInfo),1,At(nativeAssets),0,false,0,metadata);
    assert(memberFxVisible && memberFxCalls==fxBefore+1 && groupInfo==nativeProfileGroup);
    assert(!fxCheck(0,100000,0,metadata));
    UiHook(memberUpdateRva)(At(member),metadata);
    assert(memberFxCalls==fxBefore+1);
    Publish(true,0,9999);
    UiHook(memberUpdateRva)(At(member),metadata);
    assert(!memberFxVisible && groupInfo==nativeProfileGroup);
    Publish(false,0,0);

    profile_display::PublishWinStreak(true,0);
    const auto streakBindings=StreakBindings();
    assert(profile_streak::Install(base,&streakBindings));
    Put(At(settlement),0xC0,At(settlementView));Put(At(settlement),0xD0,At(settlementView));
    Put(At(settlementView),0x1A0,At(playAgainButton));Put(At(settlementView),0x470,At(playAgainButton));
    Put(At(settlementView),0x1A8,At(buttonTable));Put(At(settlementView),0x540,At(buttonTable));
    nativeWins=0;paintedWins=0;streakModule=0;createdStreaks=0;
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(createdStreaks==1 && paintedWins==1 && nativeWins==0);
    assert((resultOrder==std::vector<Address>{1,At(streakTransform),At(playAgainTransform),2}) && resultReflows==1);
    assert(Get<int>(At(streakWidget),0xA0)==0 && Get<int>(At(streakWidget),0xA8)==0);
    profile_display::PublishWinStreak(true,76);
    nativeWins=15;
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(createdStreaks==2 && paintedWins==76 && nativeWins==15);
    assert(Get<int>(At(streakWidget),0xA0)==15 && Get<int>(At(streakWidget),0xA8)==123);
    UiHook(0xB5A5534)(At(streakWidget),metadata);
    assert(paintedWins==76 && Get<int>(At(streakWidget),0xA0)==15);
    UiHook(0xB5A577C)(At(streakWidget),metadata);
    assert(paintedWins==76 && Get<int>(At(streakWidget),0xA8)==123);

    profile_display::PublishWinStreak(false,76);
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(paintedWins==15 && Get<int>(At(streakWidget),0xA0)==15);
    profile_display::PublishWinStreak(true,12);
    license_test::allowed=false;
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(paintedWins==15);
    license_test::allowed=true;
    nativeWins=0;streakModule=5;
    const int beforeUnsupportedStreak=createdStreaks;
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(createdStreaks==beforeUnsupportedStreak);
    streakModule=0;streakRoot=false;
    UiHook(streakShowRva)(At(settlement),metadata);
    assert(nativeWins==0);
    streakRoot=true;
    paintedWins=0;
    UiHook(0xB875CAC)(At(settlement),metadata);
    assert(paintedWins==12 && Get<int>(At(streakWidget),0xAC)==6 && nativeWins==0);
    assert((resultOrder==std::vector<Address>{1,At(streakTransform),At(playAgainTransform),2}) && resultReflows==2);
    profile_display::PublishWinStreak(false,1);
    std::puts("Native Win Streak: real results child, zero wins to shown one, original count/bonus restoration, existing child reuse, disable and access loss passed");

}

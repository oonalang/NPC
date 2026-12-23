#include "ProfileRank.h"
#include "ProfileCopy.h"
#include "../../Lite/ProfileVisual.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <limits>
#include <mutex>

namespace profile_rank {
namespace {
using Refresh = void(*)(Address, Method);
using IconSetter = void(*)(Address, Address, Method);
using InitializeView = void(*)(Address, int, Method);
using Getter = Functions::Getter;
using EntranceSetter = void(*)(Address, int, Address, Method);
using SelfSetter = void(*)(Address, Address, Address, Method);
using MemberSetter = void(*)(Address, Address, int, Address, int, bool, int, Method);
using NameSetter = void(*)(Address, Address, bool, Method);
using FxEligibility = bool(*)(Address, std::uint64_t, std::uint64_t, Method);
using Request = std::uint64_t;

constexpr Address localStoreRva = 0x6F94FF4;
constexpr Address mpStoreRva = 0x6F99990;
constexpr Address brStoreRva = 0x6F96A7C;
constexpr Address lobbyMpRva = 0x72601DC;
constexpr Address lobbyBrRva = 0x7260B0C;
constexpr Address detailMpRva = 0x62FCAD8;
constexpr Address detailBrRva = 0x62FE4A4;
constexpr Address roomRefreshRva = 0x67E60C4;
constexpr Address detailTimerRva = 0x62EE6D4;
constexpr Address lobbyFxRva = 0x72614B8;
constexpr Address detailFxRva = 0x6303330;
constexpr Address detailMpIconRva = 0x63029BC;
constexpr Address detailBrIconRva = 0x63048A8;
constexpr Address detailInitRva = 0x62F9344;
constexpr Address detailRewardsRva = 0x62F36C0;
constexpr Address entranceSetterRva = 0x7260130;
constexpr Address selfSetterRva = 0xB8E36C8;
constexpr Address selfListRva = 0xABD8E44;
constexpr Address arcadeMpRva = 0x829F2A8, arcadeBrRva = 0x829ED58;
constexpr Address memberSetterRva = 0x5F63AD0, memberUpdateRva = 0x5F678D0;
constexpr Address memberNameRva = 0x5F63818;
constexpr Address memberFxEligibilityRva = 0xAA06B48;
constexpr Address listUpdateRva = 0xA2E655C;
constexpr Address encodingRva = 0x5143724, encodeRva = 0x5292CFC;
constexpr Address rankParamRva = 0xABB247C, labelRva = 0x60BFE00;
constexpr Address smallBadgeRva = 0xB8EE2F0, spriteRva = 0x60D0D44, portraitRva = 0x60CE534;
constexpr Address codeBegin = 0x307FC40, codeEnd = 0xDD37D80;
constexpr unsigned refreshFrames = 10;
constexpr Address entrypoints[]{localStoreRva, mpStoreRva, brStoreRva,
    lobbyMpRva, lobbyBrRva, detailMpRva, detailBrRva, roomRefreshRva, detailTimerRva,
    0x62EC7D4, 0x62EC85C, 0x7CB4E78, 0x97DF3EC, 0x8149224, 0xA2FB474,
    lobbyFxRva, detailFxRva, detailMpIconRva, detailBrIconRva, detailInitRva, 0x337C0F0, 0xD616708, detailRewardsRva,
    entranceSetterRva, selfSetterRva, 0x67FE310, 0xAB8C560, 0xABA93B8, 0xB8E7810, selfListRva,
    arcadeMpRva, arcadeBrRva, memberSetterRva, memberUpdateRva, 0x67FE7D4, 0x829DF24, 0x829E924,
    memberNameRva, memberFxEligibilityRva, 0x5F65390, 0x516BC24, 0x341A19C, 0x33F0164, 0xA2DE368,
    listUpdateRva, encodingRva, encodeRva, rankParamRva, labelRva, smallBadgeRva, spriteRva, portraitRva};

std::atomic<Request> requested[2]{};
std::atomic<Request> applied[2]{};
std::atomic<Request> unavailable[2]{};
std::atomic<Status> status{Status::Waiting};
std::atomic<bool> ready{false};
std::mutex installationMutex;
Address verifiedBase = 0;
Functions functions;
Getter originalLocalStore = nullptr, originalMpStore = nullptr, originalBrStore = nullptr;
Refresh originalLobbyMp = nullptr, originalLobbyBr = nullptr;
Refresh originalDetailMp = nullptr, originalDetailBr = nullptr;
Refresh originalRoomRefresh = nullptr, originalDetailTimer = nullptr;
Refresh originalLobbyFx = nullptr, originalDetailFx = nullptr;
IconSetter originalDetailMpIcon = nullptr, originalDetailBrIcon = nullptr;
InitializeView originalDetailInit = nullptr;
Refresh originalDetailRewards = nullptr;
EntranceSetter originalEntranceSetter = nullptr;
SelfSetter originalSelfSetter = nullptr;
Refresh originalSelfList = nullptr;
Refresh originalArcadeMp = nullptr, originalArcadeBr = nullptr, originalMemberUpdate = nullptr;
MemberSetter originalMemberSetter = nullptr;
NameSetter originalMemberName = nullptr;
FxEligibility originalMemberFxEligibility = nullptr;
Refresh originalListUpdate = nullptr;
bool fullyInstalled = false;
constexpr std::size_t coreHookCount = 18;
std::array<bool, 25> installed{};

Request EffectiveRequest(int mode) {
    if (mode < 0 || mode > 1) return 0;
    return ready.load(std::memory_order_acquire) && license::Allows(license::Capability::Features)
        ? requested[mode].load(std::memory_order_acquire) : 0;
}
bool AnyEnabled() { return (EffectiveRequest(0) | EffectiveRequest(1)) & 1u; }
int Points(Request key) { return static_cast<int>(static_cast<unsigned>(key) >> 2); }

struct RankPair {
    int rank;
    int score;
    bool operator==(const RankPair& other) const { return rank == other.rank && score == other.score; }
};
static_assert(sizeof(RankPair) == 2 * sizeof(int));

class Projection;
thread_local Projection* current = nullptr;

class Projection {
    struct Saved {
        Address address = 0;
        RankPair native{}, shown{};
    };
    std::array<Saved, 4> saved{};
    std::size_t count = 0;
    Projection* previous;
    Address ladderStore = 0;
    Address configuration = 0;
    int resolvedRank = 0;
    bool resolving = false;
public:
    const int mode;
    const Request key;
    const bool enabled;
    const bool readOnly;
    bool projected = false;

    explicit Projection(int targetMode, bool resolveOnly = false)
        : previous(current), mode(targetMode),
          key(previous && previous->mode == targetMode ? previous->key : EffectiveRequest(targetMode)),
          enabled((key & 1u) && static_cast<int>((key >> 1) & 1u) == targetMode),
          readOnly(resolveOnly) {
        if (previous && previous->mode == mode && previous->projected) {
            ladderStore = previous->ladderStore;
            configuration = previous->configuration;
            resolvedRank = previous->resolvedRank;
            projected = true;
        }
        current = this;
    }
    ~Projection() {
        for (std::size_t i = count; i > 0; --i) {
            const auto& field = saved[i - 1];
            RankPair value{};
            if (managed_read::Read(field.address, 0, value) && value == field.shown)
                managed_read::Copy(reinterpret_cast<Address>(&field.native),
                    reinterpret_cast<void*>(field.address), sizeof(value));
        }
        current = previous;
        if (enabled && projected) {
            applied[mode].store(key, std::memory_order_release);
            unavailable[mode].store(0, std::memory_order_release);
        } else if (enabled) {
            auto previousApplied = key;
            applied[mode].compare_exchange_strong(previousApplied, 0, std::memory_order_release);
        }
    }
    bool Save(Address object, std::size_t offset, const RankPair* replacement = nullptr) {
        if (readOnly || !object || !resolvedRank) return false;
        for (std::size_t i = 0; i < count; ++i) {
            auto& field = saved[i];
            if (field.address != object + offset) continue;
            RankPair value{};
            if (!managed_read::Read(field.address, 0, value)) return false;
            if (value == field.shown) return true;
            field.native = value;
            return managed_read::Copy(reinterpret_cast<Address>(&field.shown),
                reinterpret_cast<void*>(field.address), sizeof(value));
        }
        if (count == saved.size()) return false;
        RankPair native{};
        if (!managed_read::Read(object, offset, native)) return false;
        const RankPair shown = replacement ? *replacement : RankPair{resolvedRank, Points(key)};
        if (!managed_read::Copy(reinterpret_cast<Address>(&shown),
                reinterpret_cast<void*>(object + offset), sizeof(shown))) return false;
        saved[count++] = {object + offset, native, shown};
        return true;
    }
    void Ladder(Address store) {
        if (!enabled || !store || resolving) return;
        if (store != ladderStore) {
            const auto seasonGetter = mode == 1 ? functions.brSeason : functions.mpSeason;
            const auto lookup = mode == 1 ? functions.brLookup : functions.mpLookup;
            if (!seasonGetter || !lookup) return;
            resolving = true;
            const unsigned season = seasonGetter(store, nullptr);
            if (!season || season > 0x7FFFFFFFu) {
                resolving = false;
                unavailable[mode].store(key, std::memory_order_release);
                return;
            }
            const Address config = lookup(0, Points(key), static_cast<int>(season), nullptr);
            resolving = false;
            int rank = 0;
            if (!managed_read::Read(config, mode == 1 ? 0x24 : 0x28, rank) || rank <= 0) {
                unavailable[mode].store(key, std::memory_order_release);
                return;
            }
            ladderStore = store;
            configuration = config;
            resolvedRank = rank;
        }
        projected = readOnly || Save(store, mode == 1 ? 0x18 : 0x38);
    }
    void Local(Address store) {
        if (enabled && projected && !readOnly) Save(store, mode == 1 ? 0x27C : 0x26C);
    }
    void Manager(Address manager, Address local = 0) {
        if (!enabled) return;
        Address ladder = 0;
        managed_read::Read(manager, mode == 1 ? 0x168 : 0x310, ladder);
        Ladder(ladder);
        if (!local) managed_read::Read(manager, 0x70, local);
        Local(local);
    }
    bool History() {
        if (!enabled || !projected || !ladderStore) return false;
        const auto offset = mode == 1 ? 0x2Cu : 0xA0u;
        RankPair native{};
        if (!managed_read::Read(ladderStore, offset, native)) return false;
        const RankPair shown{
            native.rank > resolvedRank ? native.rank : resolvedRank,
            native.score > Points(key) ? native.score : Points(key)};
        return Save(ladderStore, offset, &shown);
    }
    int Rank() const { return projected ? resolvedRank : 0; }
    Address Config() const { return projected ? configuration : 0; }
    void Reapply() {
        for (std::size_t i = 0; i < count; ++i)
            if (!Save(saved[i].address, 0)) projected = false;
    }
};

std::atomic<Address> observedManager{0};
void ObserveManager(Address manager) {
    if (manager) observedManager.store(manager, std::memory_order_release);
}
Address CurrentManager() {
    const auto seen = observedManager.load(std::memory_order_acquire);
    return seen ? seen : functions.manager ? functions.manager(0, nullptr) : 0;
}

Address LocalStore(Address manager, Method method) {
    ObserveManager(manager);
    const Address store = originalLocalStore ? originalLocalStore(manager, method) : 0;
    if (current) current->Manager(manager, store);
    return store;
}
Address MpStore(Address manager, Method method) {
    ObserveManager(manager);
    const Address store = originalMpStore ? originalMpStore(manager, method) : 0;
    if (current && current->mode == 0) {
        current->Ladder(store);
        current->Manager(manager);
    }
    return store;
}
Address BrStore(Address manager, Method method) {
    ObserveManager(manager);
    const Address store = originalBrStore ? originalBrStore(manager, method) : 0;
    if (current && current->mode == 1) {
        current->Ladder(store);
        current->Manager(manager);
    }
    return store;
}

struct Stamp {
    Address instance = 0;
    Request key = 0;
    int mode = -1;
    bool Dirty(Address object, int target, Request desired) const {
        return instance != object || mode != target || key != desired;
    }
};
thread_local Stamp lobbyStamp, arcadeStamp, detailStamp, rewardStamp;

struct EffectStamp {
    Stamp view;
    Address config = 0, animator = 0, effect = 0;
    bool Dirty(Address instance, const Projection& projection) const {
        Address nextAnimator = 0, nextEffect = 0;
        const Address nextConfig = projection.Config();
        if (nextConfig) {
            managed_read::Read(nextConfig, 0x40, nextAnimator);
            managed_read::Read(nextConfig, 0x50, nextEffect);
        }
        return view.Dirty(instance, projection.mode, projection.enabled ? projection.key : 0) ||
            config != nextConfig || animator != nextAnimator || effect != nextEffect;
    }
    void Record(Address instance, const Projection& projection) {
        if (projection.enabled && !projection.projected) { *this = {}; return; }
        view = {instance, projection.enabled ? projection.key : 0, projection.mode};
        config = projection.Config();
        animator = effect = 0;
        if (config) {
            managed_read::Read(config, 0x40, animator);
            managed_read::Read(config, 0x50, effect);
        }
    }
};
thread_local EffectStamp lobbyEffects, detailEffects;
thread_local unsigned lobbyEffectDepth = 0, detailEffectDepth = 0, rewardDepth = 0, selfDepth = 0;

struct EffectCall {
    unsigned& depth;
    explicit EffectCall(unsigned& value) : depth(value) { ++depth; }
    ~EffectCall() { --depth; }
};

void PrepareDetail(Projection& projection, Address instance) {
    if (!projection.enabled || !instance) return;
    const auto getter = projection.mode == 1 ? functions.detailBrStore : functions.detailMpStore;
    projection.Ladder(getter ? getter(instance, nullptr) : 0);
    Address local = 0;
    managed_read::Read(instance, 0x108, local);
    projection.Local(local);
}

void RefreshEffects(Address instance, Projection& projection, Refresh original,
                    EffectStamp& stamp, unsigned& depth) {
    if (depth || !original || (projection.enabled && !projection.projected) ||
        (!projection.enabled && !stamp.view.key) || !stamp.Dirty(instance, projection)) return;
    projection.Reapply();
    if (projection.enabled && !projection.projected) return;
    EffectCall call(depth);
    original(instance, nullptr);
    stamp.Record(instance, projection);
}

void PrepareLobby(Projection& projection) {
    if (!projection.enabled) return;
    const Address manager = CurrentManager();
    if (!manager) return;
    const auto getter = projection.mode == 1 ? originalBrStore : originalMpStore;
    projection.Ladder(getter ? getter(manager, nullptr) : 0);
    projection.Local(originalLocalStore ? originalLocalStore(manager, nullptr) : 0);
}

void LobbyFx(Address instance, Method method) {
    EffectCall call(lobbyEffectDepth);
    int type = 0;
    if (!managed_read::Read(instance, 0xB0, type) || (type != 1 && type != 2)) {
        lobbyEffects = {};
        if (originalLobbyFx) originalLobbyFx(instance, method);
        return;
    }
    Projection projection(type - 1);
    PrepareLobby(projection);
    if (originalLobbyFx) originalLobbyFx(instance, method);
    lobbyEffects.Record(instance, projection);
}
void DetailFx(Address instance, Method method) {
    EffectCall call(detailEffectDepth);
    int type = 0;
    if (!managed_read::Read(instance, 0x98, type) || (type != 1 && type != 2)) {
        detailEffects = {};
        if (originalDetailFx) originalDetailFx(instance, method);
        return;
    }
    Projection projection(type - 1);
    PrepareDetail(projection, instance);
    if (originalDetailFx) originalDetailFx(instance, method);
    detailEffects.Record(instance, projection);
}

void DetailIcon(Address instance, Address nativeConfig, Method method, int mode, IconSetter original) {
    Projection projection(mode);
    PrepareDetail(projection, instance);
    const auto shownConfig = projection.enabled ? projection.Config() : 0;
    if (original) original(instance, shownConfig ? shownConfig : nativeConfig, method);
}
void DetailMpIcon(Address instance, Address config, Method method) {
    DetailIcon(instance, config, method, 0, originalDetailMpIcon);
}
void DetailBrIcon(Address instance, Address config, Method method) {
    DetailIcon(instance, config, method, 1, originalDetailBrIcon);
}
bool CurrentRewardSeason(Address instance, int mode) {
    unsigned season = 0;
    int state = 0;
    if (!managed_read::Read(instance, mode == 1 ? 0xA4 : 0x9C, season) ||
        !managed_read::Read(instance, mode == 1 ? 0xA8 : 0xA0, state) ||
        !season || state == 2) return false;
    const auto getter = mode == 1 ? functions.detailBrStore : functions.detailMpStore;
    const auto seasonGetter = mode == 1 ? functions.brSeason : functions.mpSeason;
    const Address store = getter ? getter(instance, nullptr) : 0;
    return store && seasonGetter && seasonGetter(store, nullptr) == season;
}

void DetailRewards(Address instance, Method method) {
    EffectCall call(rewardDepth);
    int type = 0;
    if (!managed_read::Read(instance, 0x98, type) || (type != 1 && type != 2) ||
        !CurrentRewardSeason(instance, type - 1)) {
        rewardStamp = {};
        if (originalDetailRewards) originalDetailRewards(instance, method);
        return;
    }
    Projection projection(type - 1);
    PrepareDetail(projection, instance);
    const bool history = projection.History();
    if (originalDetailRewards) originalDetailRewards(instance, method);
    if (!projection.enabled || (projection.projected && history))
        rewardStamp = {instance, projection.enabled ? projection.key : 0, type - 1};
    else rewardStamp = {};
}

void RefreshRewards(Address instance, Projection& projection) {
    int type = 0;
    if (!managed_read::Read(instance, 0x98, type) || type != projection.mode + 1) return;
    const bool currentSeason = CurrentRewardSeason(instance, projection.mode);
    const bool restore = rewardStamp.instance == instance && rewardStamp.key &&
        (!projection.enabled || !currentSeason);
    if (rewardDepth || !originalDetailRewards ||
        (!restore && ((projection.enabled && !projection.projected) ||
            (!projection.enabled && !rewardStamp.key) ||
            !rewardStamp.Dirty(instance, projection.mode, projection.enabled ? projection.key : 0) ||
            !currentSeason))) return;
    projection.Reapply();
    if (restore || !projection.enabled || projection.projected) DetailRewards(instance, nullptr);
}

void DetailInit(Address instance, int type, Method method) {
    if (type != 1 && type != 2) {
        if (originalDetailInit) originalDetailInit(instance, type, method);
        return;
    }
    Projection projection(type - 1);
    PrepareDetail(projection, instance);
    {
        EffectCall initializing(rewardDepth);
        if (originalDetailInit) originalDetailInit(instance, type, method);
    }
    RefreshRewards(instance, projection);
}

Request Desired(int mode) {
    const auto key = EffectiveRequest(mode);
    return (key & 1u) && static_cast<int>((key >> 1) & 1u) == mode ? key : 0;
}

void Lobby(Address instance, Method method, int mode, Refresh original) {
    Projection projection(mode);
    PrepareLobby(projection);
    if (original) original(instance, method);
    int type = 0;
    if (managed_read::Read(instance, 0xB0, type) && type == mode + 1)
        RefreshEffects(instance, projection, originalLobbyFx, lobbyEffects, lobbyEffectDepth);
    if (!projection.enabled || projection.projected)
        lobbyStamp = {instance, projection.enabled ? projection.key : 0, mode};
    else lobbyStamp = {};
}
void LobbyMp(Address instance, Method method) { Lobby(instance, method, 0, originalLobbyMp); }
void LobbyBr(Address instance, Method method) { Lobby(instance, method, 1, originalLobbyBr); }

void Arcade(Address instance, Method method, int mode, Refresh original) {
    Projection projection(mode);
    Address store = 0, local = 0;
    if (projection.enabled) {
        managed_read::Read(instance, mode == 1 ? 0x1B8 : 0x1B0, store);
        managed_read::Read(instance, 0x1E8, local);
        projection.Ladder(store);
        projection.Local(local);
        PrepareLobby(projection);
    }
    if (original) original(instance, method);
    if (!projection.enabled || projection.projected)
        arcadeStamp = {instance, projection.enabled ? projection.key : 0, mode};
    else arcadeStamp = {};
}
void ArcadeMp(Address instance, Method method) { Arcade(instance, method, 0, originalArcadeMp); }
void ArcadeBr(Address instance, Method method) { Arcade(instance, method, 1, originalArcadeBr); }

void SetEntrance(Address instance, int type, Address callback, Method method) {
    if (type != 1 && type != 2) {
        if (originalEntranceSetter) originalEntranceSetter(instance, type, callback, method);
        return;
    }
    Projection projection(type - 1);
    PrepareLobby(projection);
    if (originalEntranceSetter) originalEntranceSetter(instance, type, callback, method);
    int actualType = 0;
    if (managed_read::Read(instance, 0xB0, actualType) && actualType == type)
        RefreshEffects(instance, projection, originalLobbyFx, lobbyEffects, lobbyEffectDepth);
    if (!projection.enabled || projection.projected)
        lobbyStamp = {instance, projection.enabled ? projection.key : 0, type - 1};
    else lobbyStamp = {};
}

int RankMode(int rankId) {
    switch (rankId) {
        case 2: case 10002: case 20002: return 0;
        case 1: case 10001: case 20001: return 1;
        default: return -1;
    }
}

template<class T> class ScopedField {
    Address address = 0;
    T native{}, shown{};
public:
    bool Set(Address object, std::size_t offset, T value) {
        if (!managed_read::Read(object, offset, native)) return false;
        shown = value;
        if (!managed_read::Copy(reinterpret_cast<Address>(&shown),
                reinterpret_cast<void*>(object + offset), sizeof(shown))) return false;
        address = object + offset;
        return true;
    }
    void Restore() {
        T value{};
        if (address && managed_read::Read(address, 0, value) && value == shown)
            managed_read::Copy(reinterpret_cast<Address>(&native),
                reinterpret_cast<void*>(address), sizeof(native));
        address = 0;
    }
    ~ScopedField() { Restore(); }
};

struct SelfSource {
    int rankId = 0, mode = -1;
    std::uint32_t level = 0, position = 0, percent = 0;
    std::uint64_t score = 0, player = 0, effectExpiry = 0;
};
bool ReadSelfSource(Address info, SelfSource& source, int contextId = 0) {
    if (!managed_read::Read(info, 0x24, source.rankId) ||
        !managed_read::Read(info, 0xA8, source.player) ||
        !managed_read::Read(info, 0xC0, source.score)) return false;
    source.mode = RankMode(source.rankId ? source.rankId : contextId);
    return source.mode < 0 ||
        (managed_read::Read(info, source.mode == 1 ? 0x58 : 0x5C, source.level) &&
         managed_read::Read(info, source.mode == 1 ? 0xC8 : 0xB0, source.effectExpiry) &&
         managed_read::Read(info, 0x68, source.position) &&
         managed_read::Read(info, 0x64, source.percent));
}

bool SameLadder(int rankId, int category) {
    return !rankId || rankId == category || (RankMode(rankId) >= 0 && RankMode(rankId) == RankMode(category));
}

struct Board {
    Address list = 0, items = 0;
    int count = 0, version = 0;
    bool operator==(const Board& other) const {
        return list == other.list && count == other.count && version == other.version;
    }
};
Board ReadBoard(Address protocol) {
    Board board;
    Address capacity = 0;
    if (!managed_read::Read(protocol, 0x40, board.list) || !managed_read::Read(board.list, 0x10, board.items) ||
        !managed_read::Read(board.list, 0x18, board.count) || board.count < 1 || board.count > 10000 ||
        !managed_read::Read(board.list, 0x1C, board.version) ||
        !managed_read::Read(board.items, 0x18, capacity) || capacity < static_cast<Address>(board.count)) return {};
    return board;
}

constexpr auto unknownPosition = std::numeric_limits<std::uint32_t>::max();

struct LeaderboardPreview {
    std::uint32_t position = unknownPosition;
    std::uint64_t effectExpiry = 0;
    bool copied = false;
    bool operator==(const LeaderboardPreview& other) const {
        return position == other.position && effectExpiry == other.effectExpiry && copied == other.copied;
    }
};

LeaderboardPreview PreviewLeaderboard(Address protocol, const SelfSource& self, std::uint64_t own, int points) {
    const Board board = ReadBoard(protocol);
    int category = 0;
    if (!board.list || !managed_read::Read(protocol, 0x18, category) || RankMode(category) != self.mode ||
        !SameLadder(self.rankId, category) || !functions.rankId || functions.rankId(0, nullptr) != category) return {};
    const int copyMode = profile_copy::Requested()
        ? profile_copy::targetMode.load(std::memory_order_acquire) : -1;
    const int copyRank = copyMode == self.mode ? profile_copy::targetRank.load(std::memory_order_acquire) : 0;
    const std::uint64_t copyPlayer = copyMode == self.mode
        ? profile_copy::targetPlayer.load(std::memory_order_acquire) : 0;
    bool copyFound = false;
    std::uint64_t copyExpiry = 0;
    std::uint32_t upper = unknownPosition, lower = unknownPosition, previousRank = 0;
    std::uint64_t previousScore = std::numeric_limits<std::uint64_t>::max(), lowerExpiry = 0;
    bool startsAtTop = false, removed = false;
    for (int index = 0; index < board.count; ++index) {
        Address record = 0;
        int rankId = 0;
        std::uint32_t rank = 0;
        std::uint64_t score = 0, player = 0, expiry = 0;
        if (!managed_read::Read(board.items, 0x20 + sizeof(Address) * index, record) ||
            !managed_read::Read(record, 0x24, rankId) || !SameLadder(rankId, category) ||
            !managed_read::Read(record, 0x68, rank) || rank == unknownPosition ||
            !managed_read::Read(record, 0xC0, score) ||
            !managed_read::Read(record, 0xA8, player) ||
            !managed_read::Read(record, self.mode == 1 ? 0xC8 : 0xB0, expiry))
            return {};
        if (index == 0) startsAtTop = rank == 1;
        if (copyPlayer && copyRank > 0 && player == copyPlayer &&
            rank == static_cast<std::uint32_t>(copyRank)) {
            copyFound = true;
            copyExpiry = expiry;
            continue;
        }
        if (own && player == own) {
            removed = true;
            continue;
        }
        if (removed) --rank;
        if (rank <= previousRank || score > previousScore) return {};
        previousRank = rank;
        previousScore = score;
        if (score >= static_cast<std::uint64_t>(points)) upper = rank;
        else if (lower == unknownPosition) {
            lower = rank;
            lowerExpiry = expiry;
        }
    }
    if (!(ReadBoard(protocol) == board)) return {};
    if (copyFound) return {static_cast<std::uint32_t>(copyRank), copyExpiry, true};
    if (lower != unknownPosition &&
        ((upper == unknownPosition && startsAtTop) ||
         (upper != unknownPosition && upper + 1 == lower))) return {lower, lowerExpiry};
    return {};
}

struct SelfStamp {
    Stamp view;
    Address info = 0, tab = 0;
    SelfSource source;
    Board board;
    std::uint64_t profileKey = 0;
    bool realName = false;
    static std::uint64_t ProfileKey() {
        const std::uint64_t room = profile_display::RoomRequested() ? profile_display::RoomRevision() : 0;
        if (!profile_copy::Requested()) return room;
        const int mode = profile_copy::targetMode.load(std::memory_order_acquire);
        const int rank = profile_copy::targetRank.load(std::memory_order_acquire);
        const auto player = profile_copy::targetPlayer.load(std::memory_order_acquire);
        std::uint64_t copy = 0x9E3779B97F4A7C15ull ^ static_cast<std::uint64_t>(mode + 2);
        copy ^= static_cast<std::uint64_t>(rank) * 0xBF58476D1CE4E5B9ull;
        copy ^= player * 0x94D049BB133111EBull;
        return room ^ copy;
    }
    bool Dirty(Address instance, Address record, Address config, Request key, const SelfSource& next,
               const Board& loaded) const {
        return view.Dirty(instance, next.mode, key) || info != record || tab != config ||
            source.rankId != next.rankId || source.level != next.level ||
            source.score != next.score || source.player != next.player ||
            source.effectExpiry != next.effectExpiry || source.position != next.position ||
            source.percent != next.percent || !(board == loaded) || profileKey != ProfileKey();
    }
};
thread_local SelfStamp selfStamp;
thread_local bool selfListed = false;
thread_local Address selfItem = 0;
thread_local int selfIndex = 0;
thread_local Address hiddenSelf = 0;

Address LocalAccount() {
    const Address manager = CurrentManager();
    return manager && originalLocalStore ? originalLocalStore(manager, nullptr) : 0;
}
bool IsLocalPlayer(std::uint64_t player) {
    std::uint64_t localId = 0;
    return player && managed_read::Read(LocalAccount(), 0x78, localId) && player == localId;
}
struct LocalPlayer {
    std::uint64_t id = 0;
    Address name = 0, picture = 0;
    int level = 0;
    bool Owns(const SelfSource& source) const { return !id || !source.player || source.player == id; }
};
LocalPlayer ReadLocalPlayer() {
    LocalPlayer self;
    const Address store = LocalAccount();
    Address levels = 0;
    managed_read::Read(store, 0x78, self.id);
    managed_read::Read(store, 0x68, self.name);
    managed_read::Read(store, 0x1F0, self.picture);
    if (managed_read::Read(store, 0x250, levels)) managed_read::Read(levels, 0x14, self.level);
    return self;
}

template<class T> bool WriteField(Address object, std::size_t offset, T value) {
    return object && managed_read::Copy(reinterpret_cast<Address>(&value),
        reinterpret_cast<void*>(object + offset), sizeof(value));
}
bool WriteReference(Address object, std::size_t offset, Address value) {
    if (!functions.writeBarrier || !WriteField(object, offset, value)) return false;
    functions.writeBarrier(object + offset);
    return true;
}
Address Duplicate(Address object) {
    const Address copy = object && functions.clone ? functions.clone(object, nullptr) : 0;
    return copy == object ? 0 : copy;
}
bool Personalize(Address copy) {
    unsigned level = 0;
    Address nickname = 0;
    if (!profile_display::RoomRequested()) return true;
    if (!managed_read::Read(copy, 0x60, level) || !managed_read::Read(copy, 0x80, nickname)) return false;
    const auto name = profile_display::RoomNameBytes(nickname);
    return WriteField(copy, 0x60, static_cast<unsigned>(profile_display::RoomLevel(static_cast<int>(level)))) &&
        (name == nickname || WriteReference(copy, 0x80, name));
}

void DecodeManagedName(Address text, char (&out)[40]) {
    out[0] = 0;
    if (!text) return;
    int length = 0;
    if (!managed_read::Read(text, 0x10, length) || length <= 0) return;
    if (length > 48) length = 48;
    char16_t units[48]{};
    if (!managed_read::Copy(text + 0x14, units, static_cast<std::size_t>(length) * sizeof(char16_t))) return;
    std::size_t used = 0;
    for (int index = 0; index < length; ++index) {
        unsigned code = units[index];
        if (code >= 0xD800u && code <= 0xDBFFu) {
            if (index + 1 >= length) break;
            const unsigned low = units[index + 1];
            if (low < 0xDC00u || low > 0xDFFFu) break;
            code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
            ++index;
        } else if (code >= 0xDC00u && code <= 0xDFFFu) continue;
        if (code < 0x20u || code == 0x7Fu) continue;
        if (code < 0x80u) {
            if (used + 1 >= sizeof(out)) break;
            out[used++] = static_cast<char>(code);
        } else if (code < 0x800u) {
            if (used + 2 >= sizeof(out)) break;
            out[used++] = static_cast<char>(0xC0u | (code >> 6));
            out[used++] = static_cast<char>(0x80u | (code & 0x3Fu));
        } else if (code < 0x10000u) {
            if (used + 3 >= sizeof(out)) break;
            out[used++] = static_cast<char>(0xE0u | (code >> 12));
            out[used++] = static_cast<char>(0x80u | ((code >> 6) & 0x3Fu));
            out[used++] = static_cast<char>(0x80u | (code & 0x3Fu));
        } else {
            if (used + 4 >= sizeof(out)) break;
            out[used++] = static_cast<char>(0xF0u | (code >> 18));
            out[used++] = static_cast<char>(0x80u | ((code >> 12) & 0x3Fu));
            out[used++] = static_cast<char>(0x80u | ((code >> 6) & 0x3Fu));
            out[used++] = static_cast<char>(0x80u | (code & 0x3Fu));
        }
    }
    out[used] = 0;
}

void CaptureLeaderboard(Address protocol, int category) {
    const int mode = RankMode(category);
    if (mode < 0) return;
    const Board board = ReadBoard(protocol);
    if (!board.list) return;
    profile_copy::Entry buffer[profile_copy::MaxEntries];
    int found = 0;
    for (int index = 0; index < board.count && found < profile_copy::MaxEntries; ++index) {
        Address record = 0;
        int rankId = 0;
        std::uint32_t position = 0, level = 0;
        std::uint64_t score = 0, player = 0;
        if (!managed_read::Read(board.items, 0x20 + sizeof(Address) * index, record) || !record) continue;
        if (!managed_read::Read(record, 0x24, rankId) || (rankId && !SameLadder(rankId, category))) continue;
        if (!managed_read::Read(record, 0x68, position) || position < 1 || position > 100) continue;
        if (!managed_read::Read(record, 0xA8, player) || !player ||
            !managed_read::Read(record, 0xC0, score) || !managed_read::Read(record, 0x60, level)) continue;
        bool duplicate = false;
        for (int previous = 0; previous < found; ++previous)
            if (buffer[previous].player == player) { duplicate = true; break; }
        if (duplicate) continue;
        if (score > static_cast<std::uint64_t>(profile_visual::MaxPoints)) score = profile_visual::MaxPoints;
        auto& entry = buffer[found];
        entry = {};
        entry.mode = mode;
        entry.rank = static_cast<int>(position);
        entry.level = level > 9999u ? 9999u : level;
        entry.points = static_cast<int>(score);
        entry.player = player;
        Address nickname = 0;
        if (managed_read::Read(record, 0x80, nickname)) DecodeManagedName(nickname, entry.name);
        ++found;
    }
    if (!(ReadBoard(protocol) == board)) return;
    profile_copy::PublishEntries(mode, buffer, found);
}

Address OwnRecord(Address info, const SelfSource& source, const Projection& projection,
                  const LeaderboardPreview& preview, const LocalPlayer& self, int category) {
    const bool ranked = projection.enabled && projection.projected, blank = !source.player;
    if (!ranked && (blank || !profile_display::RoomRequested())) return 0;
    const auto copy = Duplicate(info);
    if (!copy) return 0;
    if (blank) {
        const auto name = functions.encode && self.name ? functions.encode(self.name, nullptr) : 0;
        if (!WriteField(copy, 0x24, category) || !WriteField(copy, 0x60, static_cast<std::uint32_t>(self.level)) ||
            !WriteField(copy, 0xA8, self.id) || !WriteReference(copy, 0x80, name) ||
            !WriteReference(copy, 0xA0, self.picture)) return 0;
    }
    if (ranked) {
        const bool br = projection.mode == 1;
        if (!WriteField(copy, br ? 0x58 : 0x5C, static_cast<std::uint32_t>(projection.Rank())) ||
            !WriteField(copy, 0xC0, static_cast<std::uint64_t>(Points(projection.key)))) return 0;
        if (preview.position != unknownPosition &&
            (!WriteField(copy, 0x68, preview.position) || !WriteField(copy, 0x64, 0u) ||
             !WriteField(copy, br ? 0xC8 : 0xB0, preview.effectExpiry))) return 0;
    }
    return Personalize(copy) ? copy : 0;
}

int LabelText(Address label, char16_t (&units)[64]) {
    Address text = 0;
    int length = 0;
    return managed_read::Read(label, 0x158, text) && managed_read::Read(text, 0x10, length) &&
        length > 0 && length <= 64 &&
        managed_read::Copy(text + 0x14, units, length * sizeof(char16_t)) ? length : 0;
}
bool ShowsScore(Address row, Address record) {
    Address label = 0;
    std::uint64_t score = 0, shown = 0;
    char16_t units[64]{};
    if (!managed_read::Read(record, 0xC0, score) || !managed_read::Read(row, 0x180, label)) return false;
    const int length = LabelText(label, units);
    for (int index = 0; index < length; ++index) {
        if (units[index] < u'0' || units[index] > u'9') return false;
        shown = shown * 10 + (units[index] - u'0');
    }
    return length && shown == score;
}
bool ShowsRealName(Address row, const LocalPlayer& self) {
    Address label = 0;
    int length = 0;
    char16_t units[64]{}, real[64]{};
    return profile_display::RoomRequested() && managed_read::Read(row, 0x138, label) &&
        managed_read::Read(self.name, 0x10, length) && length > 0 && LabelText(label, units) == length &&
        managed_read::Copy(self.name + 0x14, real, length * sizeof(char16_t)) &&
        std::memcmp(units, real, sizeof(units)) == 0;
}
void FinishName(Address row, const LocalPlayer& self) {
    Address label = 0;
    if (functions.label && ShowsRealName(row, self) && managed_read::Read(row, 0x138, label)) {
        functions.label(0, label, profile_display::RoomName(self.name), nullptr);
        const auto level = profile_display::RoomLevelText(self.level);
        if (level && managed_read::Read(row, 0x150, label) && label) functions.label(0, label, level, nullptr);
    }
    selfStamp.realName = ShowsRealName(row, self);
}
void FinishRow(Address row, Address record, bool copied, const LocalPlayer& self) {
    Address target = 0, picture = 0;
    std::uint64_t player = 0;
    if (record && functions.rankParam && !ShowsScore(row, record)) {
        functions.rankParam(row, record, true, nullptr);
        if (functions.smallBadge && functions.sprite && managed_read::Read(row, 0x148, target) && target)
            functions.sprite(0, target, functions.smallBadge(0, record, nullptr), nullptr);
    }
    if (record && copied && functions.portrait && ShowsRealName(row, self) &&
        managed_read::Read(row, 0x130, target) && target && managed_read::Read(record, 0xA8, player) &&
        managed_read::Read(record, 0xA0, picture) && picture)
        functions.portrait(target, picture, player, nullptr);
    FinishName(row, self);
}

Address VisibleItem(Address controller, int index) {
    Address easy = 0, model = 0, items = 0, item = 0;
    int count = 0;
    return managed_read::Read(controller, 0xA8, easy) && managed_read::Read(easy, 0xB0, model) &&
        managed_read::Read(model, 0x18, count) && index < count && managed_read::Read(model, 0x10, items) &&
        managed_read::Read(items, 0x20 + index * sizeof(Address), item) ? item : 0;
}

bool SortVisibleList(Address controller, Address protocol, Address ownInfo, const SelfSource& source,
                     const Projection& projection, const LocalPlayer& self, int category) {
    if (!projection.enabled || !projection.projected || !functions.newArray || !functions.setListData) return false;
    const auto own = source.player ? source.player : self.id;
    const auto preview = PreviewLeaderboard(protocol, source, own, Points(projection.key));
    const Board board = ReadBoard(protocol);
    Address easy = 0, model = 0, array = 0, arrayClass = 0, capacity = 0;
    int userContext = 0;
    if (preview.position == unknownPosition || !board.list || !managed_read::Read(controller, 0xA8, easy) ||
        !managed_read::Read(easy, 0xB0, model) || !managed_read::Read(model, 0x10, array) ||
        !managed_read::Read(array, 0, arrayClass) || !arrayClass ||
        !managed_read::Read(easy, 0xB8, userContext)) return false;
    const auto copy = Duplicate(model);
    const auto backing = functions.newArray(arrayClass, board.count + 1);
    if (!copy || !backing || !managed_read::Read(backing, 0x18, capacity) ||
        capacity < static_cast<Address>(board.count + 1) || !WriteReference(copy, 0x10, backing) ||
        !WriteField(copy, 0x18, 0) || !WriteField(copy, 0x1C, 0)) return false;
    const auto ownCopy = OwnRecord(ownInfo, source, projection, preview, self, category);
    if (!ownCopy) return false;
    const int copyMode = profile_copy::Requested()
        ? profile_copy::targetMode.load(std::memory_order_acquire) : -1;
    const bool copyReplaces = preview.copied && copyMode == source.mode;
    const std::uint64_t copyPlayer = copyReplaces
        ? profile_copy::targetPlayer.load(std::memory_order_acquire) : 0;
    bool inserted = false, removed = false;
    int written = 0;
    const auto append = [&](Address record) {
        if (!WriteReference(backing, 0x20 + written * sizeof(Address), record)) return false;
        ++written;
        return true;
    };
    for (int index = 0; index < board.count; ++index) {
        Address record = 0;
        std::uint64_t player = 0;
        unsigned position = 0;
        if (!managed_read::Read(board.items, 0x20 + index * sizeof(Address), record) ||
            !managed_read::Read(record, 0xA8, player) || !managed_read::Read(record, 0x68, position)) return false;
        const unsigned nativePosition = position;
        if (own && player == own) {
            removed = true;
            continue;
        }
        if (removed) --position;
        if (copyReplaces) {
            if (player == copyPlayer && nativePosition == preview.position) {
                selfIndex = written;
                if (!append(ownCopy)) return false;
                inserted = true;
                continue;
            }
            const auto peer = Duplicate(record);
            if (!peer || !WriteField(peer, 0x68, position) || !append(peer)) return false;
            continue;
        }
        if (!inserted && position == preview.position) {
            selfIndex = written;
            if (!append(ownCopy)) return false;
            inserted = true;
        }
        const auto peer = Duplicate(record);
        if (!peer || !WriteField(peer, 0x68, position + (inserted ? 1u : 0u)) || !append(peer)) return false;
    }
    if (!inserted || !(ReadBoard(protocol) == board) || !WriteField(copy, 0x18, written) ||
        !WriteField(copy, 0x1C, 1)) return false;
    functions.setListData(easy, copy, userContext, false, false, nullptr);
    selfItem = VisibleItem(controller, selfIndex) == ownCopy ? ownCopy : 0;
    return true;
}

thread_local unsigned listDepth = 0;

struct MemberStamp {
    Stamp view;
    Address info = 0, handler = 0;
    std::uint64_t player = 0;
    int position = 0, context = 0;
    int type = 0;
    bool dynamic = false;
    std::uint64_t profileKey = 0;
};
thread_local MemberStamp memberStamp;
thread_local unsigned memberDepth = 0;
thread_local const Projection* drawingMember = nullptr;
thread_local Address drawingMemberItem = 0;
struct MemberRender {
    const Projection* previous = drawingMember;
    Address previousItem = drawingMemberItem;
    MemberRender(Address item, const Projection* projection) { drawingMemberItem=item; drawingMember=projection; }
    ~MemberRender() { drawingMember=previous; drawingMemberItem=previousItem; }
};

void MemberName(Address instance, Address name, bool subscriptions, Method method) {
    if (drawingMemberItem == instance) name = profile_display::RoomName(name);
    if (originalMemberName) originalMemberName(instance, name, subscriptions, method);
}

bool MemberFxEligibility(Address config, std::uint64_t now, std::uint64_t expiry, Method method) {
    if (drawingMember && drawingMember->enabled && drawingMember->projected)
        return Points(drawingMember->key) >= 10000;
    return originalMemberFxEligibility ? originalMemberFxEligibility(config, now, expiry, method) : false;
}

void SetMember(Address instance, Address info, int type, Address handler, int position,
               bool dynamic, int context, Method method) {
    EffectCall call(memberDepth);
    std::uint64_t player = 0;
    if (!managed_read::Read(info, 0x1B0, player) || !IsLocalPlayer(player)) {
        MemberRender render(0, nullptr);
        if (memberStamp.view.instance == instance) memberStamp = {};
        if (originalMemberSetter) originalMemberSetter(instance, info, type, handler, position, dynamic, context, method);
        return;
    }
    const auto profileKey = profile_display::RoomRevision();
    Projection projection(type == 1 || type == 2 ? type - 1 : -1);
    MemberRender render(instance, &projection);
    PrepareLobby(projection);
    ScopedField<std::uint32_t> shownRank;
    ScopedField<int> shownScore;
    ScopedField<int> shownLevel;
    int nativeLevel = 0;
    if (managed_read::Read(info, 0x5C, nativeLevel)) {
        const auto level = profile_display::RoomLevel(nativeLevel);
        if (level != nativeLevel) shownLevel.Set(info, 0x5C, level);
    }
    bool changed = false;
    if (projection.enabled && projection.projected) {
        changed = shownRank.Set(info, type == 1 ? 0x9C : 0xC0,
            static_cast<std::uint32_t>(projection.Rank())) &&
            shownScore.Set(info, type == 1 ? 0x70 : 0x28, Points(projection.key));
        if (!changed) { shownRank.Restore(); shownScore.Restore(); }
    }
    if (originalMemberSetter) originalMemberSetter(instance, info, type, handler, position, dynamic, context, method);
    if (changed && Points(projection.key) >= 10000 && functions.memberFx &&
        memberStamp.view.Dirty(instance, projection.mode, projection.key))
        functions.memberFx(instance, nullptr);
    memberStamp = {{instance, changed ? projection.key : 0, projection.mode},
        info, handler, player, position, context, type, dynamic, profileKey};
}

Address LobbyOf(Address item) {
    Address names = 0, lobby = 0, linked = 0;
    return managed_read::Read(item, 0x218, names) && managed_read::Read(names, 0x48, lobby) &&
        managed_read::Read(lobby, 0x1F0, linked) && names && linked == names ? lobby : 0;
}

void AdoptMember(Address instance) {
    Address info = 0, handler = 0;
    std::uint64_t player = 0;
    int context = 0;
    bool dynamic = false;
    if ((!AnyEnabled() && !profile_display::RoomRequested()) ||
        !managed_read::Read(instance, 0x210, info) || !info ||
        !managed_read::Read(instance, 0x218, handler) ||
        !managed_read::Read(instance, 0x224, context) ||
        !managed_read::Read(instance, 0x318, dynamic) ||
        !managed_read::Read(info, 0x1B0, player) || !IsLocalPlayer(player)) return;
    const Address lobby = LobbyOf(instance);
    if (lobby && functions.ladderType)
        SetMember(instance, info, functions.ladderType(lobby, nullptr), handler, 0, dynamic, context, nullptr);
}

void RefreshLobby(Address room);

void MemberUpdate(Address instance, Method method) {
    if (originalMemberUpdate) originalMemberUpdate(instance, method);
    if (memberDepth) return;
    if (!memberStamp.view.instance) AdoptMember(instance);
    if (memberStamp.view.instance != instance) return;
    thread_local Request followed[2]{};
    if (followed[0] != Desired(0) || followed[1] != Desired(1)) {
        followed[0] = Desired(0);
        followed[1] = Desired(1);
        RefreshLobby(LobbyOf(instance));
    }
    Address info = 0, handler = 0;
    std::uint64_t player = 0;
    int context = 0;
    bool dynamic = false;
    if (!managed_read::Read(instance, 0x210, info) || info != memberStamp.info ||
        !managed_read::Read(instance, 0x218, handler) || handler != memberStamp.handler ||
        !managed_read::Read(instance, 0x224, context) || context != memberStamp.context ||
        !managed_read::Read(instance, 0x318, dynamic) || dynamic != memberStamp.dynamic ||
        !managed_read::Read(info, 0x1B0, player) || player != memberStamp.player) {
        memberStamp = {};
        return;
    }
    if (!IsLocalPlayer(player) || Desired(memberStamp.view.mode) != memberStamp.view.key ||
        profile_display::RoomRevision() != memberStamp.profileKey)
        SetMember(instance, info, memberStamp.type, handler, memberStamp.position,
            memberStamp.dynamic, memberStamp.context, nullptr);
}

Address CurrentProtocol() {
    const Address manager = functions.rankManager ? functions.rankManager(0, nullptr) : 0;
    Address protocol = 0;
    return managed_read::Read(manager, 0x18, protocol) ? protocol : 0;
}

void SetSelf(Address instance, Address info, Address tab, Method method) {
    EffectCall call(selfDepth);
    const auto profileKey = SelfStamp::ProfileKey();
    const int category = functions.rankId ? functions.rankId(0, nullptr) : 0;
    SelfSource source;
    hiddenSelf = info ? 0 : instance;
    if (!ReadSelfSource(info, source, category)) {
        if (originalSelfSetter) originalSelfSetter(instance, info, tab, method);
        selfStamp = {};
        selfListed = selfListed && info;
        return;
    }
    const auto self = ReadLocalPlayer();
    const Address protocol = CurrentProtocol();
    const Board board = ReadBoard(protocol);
    int loaded = 0;
    managed_read::Read(protocol, 0x18, loaded);
    const bool mine = self.Owns(source);
    const bool ladder = mine && tab && source.mode >= 0 && SameLadder(source.rankId, category) &&
        (source.rankId || loaded == category);
    Projection projection(ladder ? source.mode : -1, true);
    PrepareLobby(projection);
    const bool ranked = projection.enabled && projection.projected;
    LeaderboardPreview preview;
    if (ranked) preview = PreviewLeaderboard(protocol, source, source.player ? source.player : self.id, Points(projection.key));
    const Address shown = mine ? OwnRecord(info, source, projection, preview, self, category) : 0;
    const Address record = shown && ranked ? Duplicate(shown) : 0;
    if (!shown) projection.projected = false;
    if (originalSelfSetter) originalSelfSetter(instance, shown ? shown : info, tab, method);
    selfStamp = {{instance, shown && ranked ? projection.key : 0, source.mode}, info, tab, source, board, profileKey};
    Address row = 0;
    if (mine && managed_read::Read(instance, 0x1B0, row) && row) FinishRow(row, record, false, self);
}

void ShowSelfList(Address controller, Method method) {
    EffectCall drawing(listDepth);
    if (originalSelfList) originalSelfList(controller, method);
    Address protocol = 0, info = 0;
    int category = 0;
    if (profile_copy::Requested() && license::Allows(license::Capability::Features) &&
        managed_read::Read(controller, 0xA0, protocol) && protocol &&
        managed_read::Read(protocol, 0x18, category) && functions.rankId &&
        functions.rankId(0, nullptr) == category) CaptureLeaderboard(protocol, category);
    if (listDepth != 1) return;
    selfListed = false;
    SelfSource source;
    const auto self = ReadLocalPlayer();
    if (!managed_read::Read(controller, 0xA0, protocol) || !managed_read::Read(protocol, 0x18, category) ||
        !functions.rankId || functions.rankId(0, nullptr) != category ||
        !managed_read::Read(protocol, 0x28, info) || !ReadSelfSource(info, source, category) ||
        !SameLadder(source.rankId, category) || !self.Owns(source)) return;
    Projection projection(source.mode, true);
    PrepareLobby(projection);
    selfListed = SortVisibleList(controller, protocol, info, source, projection, self, category);
}

void RefreshSelf(Address detail) {
    if (selfDepth || listDepth || (!AnyEnabled() && !profile_copy::Requested() && !selfStamp.view.key &&
        !profile_display::RoomRequested() && !selfStamp.profileKey)) return;
    Address controller = 0, view = 0, model = 0, protocol = 0, info = 0;
    int category = 0;
    if (!managed_read::Read(detail, 0x118, controller) ||
        !managed_read::Read(controller, 0x90, view) || !view || view == hiddenSelf ||
        !managed_read::Read(controller, 0x98, model) ||
        !managed_read::Read(controller, 0xA0, protocol) ||
        !managed_read::Read(protocol, 0x18, category) ||
        !functions.rankId || functions.rankId(0, nullptr) != category ||
        !managed_read::Read(protocol, 0x28, info)) return;
    SelfSource source;
    if (!ReadSelfSource(info, source, category) || !SameLadder(source.rankId, category)) return;
    const Address manager = functions.rankManager ? functions.rankManager(0, nullptr) : 0;
    int mode = 0, tabIndex = 0;
    if (!managed_read::Read(manager, 0x38, mode) ||
        !managed_read::Read(manager, 0x34, tabIndex) || !functions.rankTab) return;
    const Address tab = functions.rankTab(model, mode, tabIndex, nullptr);
    if (!tab) return;
    const auto self = ReadLocalPlayer();
    const bool mine = self.Owns(source);
    Projection projection(mine ? source.mode : -1, true);
    PrepareLobby(projection);
    const Request key = projection.enabled && projection.projected ? projection.key : 0;
    const bool replaced = selfListed && selfItem && VisibleItem(controller, selfIndex) != selfItem;
    if (!replaced && !selfStamp.Dirty(view, info, tab, key, source, ReadBoard(protocol))) {
        Address row = 0;
        if (mine && !selfStamp.realName && managed_read::Read(view, 0x1B0, row) && ShowsRealName(row, self))
            FinishName(row, self);
        return;
    }
    const bool listed = selfListed;
    selfListed = SortVisibleList(controller, protocol, info, source, projection, self, category);
    if (listed && !selfListed) ShowSelfList(controller, nullptr);
    else SetSelf(view, info, tab, nullptr);
}

void ListUpdate(Address instance, Method method) {
    if (originalListUpdate) originalListUpdate(instance, method);
    Address owner = 0, node = 0, board = 0, list = 0, window = 0, open = 0;
    if (!managed_read::Read(instance, 0x40, owner) || !managed_read::Read(owner, 0x40, node) || node != instance ||
        !managed_read::Read(owner, 0x48, board) || !managed_read::Read(board, 0xA8, list) || list != owner ||
        !managed_read::Read(board, 0x48, window) || !managed_read::Read(window, 0x118, open) || open != board) return;
    thread_local unsigned frames = 0;
    if (++frames % refreshFrames == 0) RefreshSelf(window);
}

void Detail(Address instance, Method method, int mode, Refresh original) {
    Projection projection(mode);
    PrepareDetail(projection, instance);
    if (original) original(instance, method);
    RefreshRewards(instance, projection);
    int type = 0;
    if (managed_read::Read(instance, 0x98, type) && type == mode + 1)
        RefreshEffects(instance, projection, originalDetailFx, detailEffects, detailEffectDepth);
    if (!projection.enabled || projection.projected)
        detailStamp = {instance, projection.enabled ? projection.key : 0, mode};
    else detailStamp = {};
}
void DetailMp(Address instance, Method method) { Detail(instance, method, 0, originalDetailMp); }
void DetailBr(Address instance, Method method) { Detail(instance, method, 1, originalDetailBr); }

void RoomRefresh(Address instance, Method method) {
    if (originalRoomRefresh) originalRoomRefresh(instance, method);
    RefreshLobby(instance);
}

void RefreshLobby(Address room) {
    if (!AnyEnabled() && !lobbyStamp.key && !lobbyEffects.view.key && !arcadeStamp.key) return;
    Address view = 0;
    if (!managed_read::Read(room, 0x98, view) || !view) return;
    const auto entrance = functions.lobbyEntrance ? functions.lobbyEntrance(view, nullptr) : 0;
    int type = 0;
    if (managed_read::Read(entrance, 0xB0, type) && (type == 1 || type == 2)) {
        const int mode = type - 1;
        const auto desired = Desired(mode);
        if (lobbyStamp.Dirty(entrance, mode, desired) ||
            (desired && lobbyEffects.view.Dirty(entrance, mode, desired)) ||
            (!desired && lobbyEffects.view.key)) {
            if (mode == 1) LobbyBr(entrance, nullptr);
            else LobbyMp(entrance, nullptr);
        }
    }
    const auto arcade = functions.lobbyArcadeEntrance ? functions.lobbyArcadeEntrance(view, nullptr) : 0;
    if (!arcade) return;
    int mode = -1;
    if (functions.arcadeIsMpRoom && functions.arcadeIsMpRoom(arcade, nullptr)) mode = 0;
    else if (functions.arcadeIsBrRoom && functions.arcadeIsBrRoom(arcade, nullptr)) mode = 1;
    if (mode >= 0 && arcadeStamp.Dirty(arcade, mode, Desired(mode))) {
        if (mode == 1) ArcadeBr(arcade, nullptr);
        else ArcadeMp(arcade, nullptr);
    }
}

void DetailTimer(Address instance, Method method) {
    if (originalDetailTimer) originalDetailTimer(instance, method);
    RefreshSelf(instance);
    if (!AnyEnabled() && !detailStamp.key && !detailEffects.view.key && !rewardStamp.key) return;
    int type = 0;
    if (!managed_read::Read(instance, 0x98, type)) return;
    if (type != 1 && type != 2) {
        if (rewardStamp.instance == instance && rewardStamp.key)
            DetailRewards(instance, nullptr);
        return;
    }
    const int mode = type - 1;
    const auto desired = Desired(mode);
    if (detailStamp.Dirty(instance, mode, desired) ||
        (desired && detailEffects.view.Dirty(instance, mode, desired)) ||
        (!desired && detailEffects.view.key) ||
        (CurrentRewardSeason(instance, mode)
            ? ((desired && rewardStamp.Dirty(instance, mode, desired)) || (!desired && rewardStamp.key))
            : (rewardStamp.instance == instance && rewardStamp.key))) {
        if (mode == 1) DetailBr(instance, nullptr);
        else DetailMp(instance, nullptr);
    }
}

Address LiveManager(Address, Method) {
    Address usage = 0, metadataSlot = 0, metadata = 0;
    unsigned usageId = 0;
    if (!managed_read::Read(verifiedBase, 0xECE23D8, usage) ||
        !managed_read::Read(usage, 0, usageId)) return 0;
    using InitializeMetadata = void(*)(unsigned);
    reinterpret_cast<InitializeMetadata>(verifiedBase + 0x337C0F0)(usageId);
    if (!managed_read::Read(verifiedBase, 0xEA26340, metadataSlot) ||
        !managed_read::Read(metadataSlot, 0, metadata) || !metadata) return 0;
    return reinterpret_cast<Getter>(verifiedBase + 0xD616708)(
        0, reinterpret_cast<Method>(metadata));
}
Address LiveEncode(Address text, Method) {
    const auto encoding = reinterpret_cast<Getter>(verifiedBase + encodingRva)(0, nullptr);
    return encoding ? reinterpret_cast<Address(*)(Address, Address, Method)>(verifiedBase + encodeRva)(
        encoding, text, nullptr) : 0;
}
void LivePortrait(Address head, Address picture, std::uint64_t player, Method) {
    using SetHeadIcon = void(*)(Address, Address, bool, unsigned, bool, std::uint64_t, bool, Address,
        bool, bool, bool, bool, bool, bool, bool, bool, bool, Method);
    reinterpret_cast<SetHeadIcon>(verifiedBase + portraitRva)(head, picture, true, 0, true, player, true, 0,
        false, false, false, true, true, true, false, false, false, nullptr);
}
int LiveLadderType(Address lobby, Method) {
    Address type = 0, method = 0, metadata = 0;
    if (!managed_read::Read(lobby, 0, type) || !managed_read::Read(type, 0x630, method) ||
        !managed_read::Read(type, 0x638, metadata) || method < verifiedBase + codeBegin ||
        method >= verifiedBase + codeEnd) return 0;
    return reinterpret_cast<int(*)(Address, Method)>(method)(lobby, reinterpret_cast<Method>(metadata));
}

Functions Resolve(Address base) {
    return {reinterpret_cast<Getter>(base + 0x62EC7D4), reinterpret_cast<Getter>(base + 0x62EC85C),
        reinterpret_cast<Functions::Season>(base + 0x7CB4E78),
        reinterpret_cast<Functions::Season>(base + 0x97DF3EC),
        reinterpret_cast<Functions::Lookup>(base + 0x8149224),
        reinterpret_cast<Functions::Lookup>(base + 0xA2FB474), LiveManager,
        reinterpret_cast<Getter>(base + 0x67FE310),
        reinterpret_cast<Getter>(base + 0xAB8C560),
        reinterpret_cast<Functions::TabGetter>(base + 0xABA93B8),
        reinterpret_cast<Functions::IdGetter>(base + 0xB8E7810),
        reinterpret_cast<Getter>(base + 0x67FE7D4),
        reinterpret_cast<Functions::Predicate>(base + 0x829DF24),
        reinterpret_cast<Functions::Predicate>(base + 0x829E924),
        reinterpret_cast<Functions::Refresh>(base + 0x5F65390),
        reinterpret_cast<Getter>(base + 0x516BC24),
        reinterpret_cast<Address(*)(Address, int)>(base + 0x341A19C),
        reinterpret_cast<void(*)(Address)>(base + 0x33F0164),
        reinterpret_cast<void(*)(Address, Address, int, bool, bool, Method)>(base + 0xA2DE368), LiveLadderType,
        reinterpret_cast<void(*)(Address, Address, bool, Method)>(base + rankParamRva),
        reinterpret_cast<void(*)(Address, Address, Address, Method)>(base + labelRva), LiveEncode,
        reinterpret_cast<Address(*)(Address, Address, Method)>(base + smallBadgeRva),
        reinterpret_cast<void(*)(Address, Address, Address, Method)>(base + spriteRva), LivePortrait};
}
}

static void PublishMode(bool enabled, int mode, int points) noexcept {
    const auto settings = (static_cast<unsigned>(profile_visual::ClampPoints(points)) << 2) |
        (static_cast<unsigned>(profile_visual::ClampMode(mode)) << 1) | (enabled ? 1u : 0u);
    auto previous = requested[mode].load(std::memory_order_relaxed);
    while (static_cast<unsigned>(previous) != settings) {
        const Request next = ((previous >> 32) + 1) << 32 | settings;
        if (requested[mode].compare_exchange_weak(previous, next,
                std::memory_order_release, std::memory_order_relaxed)) break;
    }
}
void Publish(bool mp, int mpPoints, bool br, int brPoints) noexcept {
    PublishMode(mp, 0, mpPoints);
    PublishMode(br, 1, brPoints);
}
bool Requested() noexcept {
    return (requested[0].load(std::memory_order_acquire) |
            requested[1].load(std::memory_order_acquire)) & 1u;
}
bool ReadInviteSelection(std::uint64_t player, InviteSelection& selection) noexcept {
    selection = {};
    const auto key = EffectiveRequest(0);
    if (!(key & 1u) || !player || !originalLocalStore || !originalMpStore) return false;
    const auto manager = CurrentManager();
    const auto local = manager ? originalLocalStore(manager, nullptr) : 0;
    std::uint64_t own = 0;
    if (!managed_read::Read(local, 0x78, own) || own != player) return false;
    const auto store = originalMpStore(manager, nullptr);
    if (!store || EffectiveRequest(0) != key) return false;
    selection = {key, store, Points(key)};
    return true;
}
Status State() noexcept { return status.load(std::memory_order_acquire); }
const char* StatusText() noexcept {
    switch (State()) {
        case Status::Unsupported: return "This game build is not supported.";
        case Status::HookFailed: return "Native rank display hook failed.";
        case Status::Ready: {
            if (!Requested()) return "Native rank display.";
            if (!license::Allows(license::Capability::Features)) return "Rank display inactive.";
            for (int mode = 0; mode < 2; ++mode) {
                const auto key = requested[mode].load(std::memory_order_acquire);
                if (!(key & 1u)) continue;
                if (unavailable[mode].load(std::memory_order_acquire) == key)
                    return "Waiting for current-season rank data.";
                if (applied[mode].load(std::memory_order_acquire) != key)
                    return "Waiting for the selected rank view to refresh.";
            }
            return "Native rank display applied locally.";
        }
        default: return "Waiting for the game to load.";
    }
}

bool Install(Address base, const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installationMutex);
    if (fullyInstalled) return base == verifiedBase;
    if (!base || (!Requested() && !profile_copy::Requested() && !profile_display::RoomRequested()) ||
        (verifiedBase && verifiedBase != base)) return false;
    if (!verifiedBase) {
        const char* failure = nullptr;
        if (!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base, entrypoints,
                sizeof(entrypoints) / sizeof(entrypoints[0]), failure)) {
            status.store(failure && std::strcmp(failure, "Unsupported game library build ID") == 0
                ? Status::Unsupported : Status::Waiting, std::memory_order_release);
            return false;
        }
        functions = bindings ? *bindings : Resolve(base);
        if (!functions.detailMpStore || !functions.detailBrStore || !functions.mpSeason ||
            !functions.brSeason || !functions.mpLookup || !functions.brLookup || !functions.manager ||
            !functions.lobbyEntrance || !functions.rankManager || !functions.rankTab || !functions.rankId ||
            !functions.lobbyArcadeEntrance || !functions.arcadeIsMpRoom || !functions.arcadeIsBrRoom ||
            !functions.memberFx) return false;
        verifiedBase = base;
    }
    struct Hook { Address rva; void* replacement; void** original; };
    const Hook hooks[]{
        {localStoreRva, reinterpret_cast<void*>(&LocalStore), reinterpret_cast<void**>(&originalLocalStore)},
        {mpStoreRva, reinterpret_cast<void*>(&MpStore), reinterpret_cast<void**>(&originalMpStore)},
        {brStoreRva, reinterpret_cast<void*>(&BrStore), reinterpret_cast<void**>(&originalBrStore)},
        {lobbyMpRva, reinterpret_cast<void*>(&LobbyMp), reinterpret_cast<void**>(&originalLobbyMp)},
        {lobbyBrRva, reinterpret_cast<void*>(&LobbyBr), reinterpret_cast<void**>(&originalLobbyBr)},
        {detailMpRva, reinterpret_cast<void*>(&DetailMp), reinterpret_cast<void**>(&originalDetailMp)},
        {detailBrRva, reinterpret_cast<void*>(&DetailBr), reinterpret_cast<void**>(&originalDetailBr)},
        {roomRefreshRva, reinterpret_cast<void*>(&RoomRefresh), reinterpret_cast<void**>(&originalRoomRefresh)},
        {detailTimerRva, reinterpret_cast<void*>(&DetailTimer), reinterpret_cast<void**>(&originalDetailTimer)},
        {lobbyFxRva, reinterpret_cast<void*>(&LobbyFx), reinterpret_cast<void**>(&originalLobbyFx)},
        {detailFxRva, reinterpret_cast<void*>(&DetailFx), reinterpret_cast<void**>(&originalDetailFx)},
        {detailMpIconRva, reinterpret_cast<void*>(&DetailMpIcon), reinterpret_cast<void**>(&originalDetailMpIcon)},
        {detailBrIconRva, reinterpret_cast<void*>(&DetailBrIcon), reinterpret_cast<void**>(&originalDetailBrIcon)},
        {detailInitRva, reinterpret_cast<void*>(&DetailInit), reinterpret_cast<void**>(&originalDetailInit)},
        {detailRewardsRva, reinterpret_cast<void*>(&DetailRewards), reinterpret_cast<void**>(&originalDetailRewards)},
        {entranceSetterRva, reinterpret_cast<void*>(&SetEntrance), reinterpret_cast<void**>(&originalEntranceSetter)},
        {selfSetterRva, reinterpret_cast<void*>(&SetSelf), reinterpret_cast<void**>(&originalSelfSetter)},
        {selfListRva, reinterpret_cast<void*>(&ShowSelfList), reinterpret_cast<void**>(&originalSelfList)},
        {arcadeMpRva, reinterpret_cast<void*>(&ArcadeMp), reinterpret_cast<void**>(&originalArcadeMp)},
        {arcadeBrRva, reinterpret_cast<void*>(&ArcadeBr), reinterpret_cast<void**>(&originalArcadeBr)},
        {memberSetterRva, reinterpret_cast<void*>(&SetMember), reinterpret_cast<void**>(&originalMemberSetter)},
        {memberUpdateRva, reinterpret_cast<void*>(&MemberUpdate), reinterpret_cast<void**>(&originalMemberUpdate)},
        {memberNameRva, reinterpret_cast<void*>(&MemberName), reinterpret_cast<void**>(&originalMemberName)},
        {memberFxEligibilityRva, reinterpret_cast<void*>(&MemberFxEligibility), reinterpret_cast<void**>(&originalMemberFxEligibility)},
        {listUpdateRva, reinterpret_cast<void*>(&ListUpdate), reinterpret_cast<void**>(&originalListUpdate)}
    };
    bool complete = true, coreComplete = true;
    for (std::size_t i = 0; i < installed.size(); ++i) {
        if (!installed[i]) installed[i] = DobbyHook(reinterpret_cast<void*>(base + hooks[i].rva),
            hooks[i].replacement, hooks[i].original) == 0 && *hooks[i].original;
        complete = complete && installed[i];
        if (i < coreHookCount) coreComplete = coreComplete && installed[i];
    }
    fullyInstalled = complete;
    ready.store(coreComplete, std::memory_order_release);
    status.store(complete ? Status::Ready : coreComplete ? Status::Waiting : Status::HookFailed,
        std::memory_order_release);
    return complete;
}
}

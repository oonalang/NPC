#include "../src/main/jni/System/Hooks/ProfileRank.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
#include <unordered_map>
#include <sys/mman.h>
#include <unistd.h>

using profile_rank::Address;
using profile_rank::Method;
using Refresh = void(*)(Address, Method);
using Getter = profile_rank::Functions::Getter;
using IconSetter = void(*)(Address, Address, Method);
using InitializeView = void(*)(Address, int, Method);
constexpr Address base = 0x100000;
constexpr Address localRva = 0x6F94FF4, mpRva = 0x6F99990, brRva = 0x6F96A7C;
constexpr Address lobbyMpRva = 0x72601DC, lobbyBrRva = 0x7260B0C;
constexpr Address detailMpRva = 0x62FCAD8, detailBrRva = 0x62FE4A4;
constexpr Address roomRva = 0x67E60C4, timerRva = 0x62EE6D4;
constexpr Address lobbyFxRva = 0x72614B8, detailFxRva = 0x6303330;
constexpr Address detailMpIconRva = 0x63029BC, detailBrIconRva = 0x63048A8, detailInitRva = 0x62F9344;

namespace {
std::unordered_map<Address, void*> hooks;
bool verified = false, unsupported = false, failHook = true, configReady = true;
bool concurrentServerUpdate = false, nested = false;
bool lobbyUsesCachedStores = false;
bool publishDuringRender = false;
bool nativeUiInvokesFx = false;
bool nativeFxInvokesBadge = false;
int hookCalls = 0, lookupCalls = 0, lobbyCalls = 0, detailCalls = 0, pulses = 0;
int lobbyFxCalls = 0, detailFxCalls = 0, iconCalls = 0, initCalls = 0;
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
std::array<unsigned char, 0xA0> room{};
std::array<unsigned char, 0x300> view{};
std::array<unsigned char, 0xE8> entrance{};
std::array<unsigned char, 0x80> mpConfig{}, brConfig{}, staleConfig{};
std::array<unsigned char, 32> nativeAssets{};
struct Pair { int rank, score; } rendered{}, renderedLocal{};
Pair fxRank{}, entranceRank{};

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
    // Distinct per-season/per-mode values expose stale caches and mixed modes.
    const int level = (isBr ? 70 : 30) + season + (score >= 10000 ? 1 : 0);
    Put(At(config), isBr ? 0x24 : 0x28, level);
    Put(At(config), 0x40, Animator(isBr, score, static_cast<unsigned>(season)));
    Put(At(config), 0x50, Animator(isBr, score, static_cast<unsigned>(season)) + 1);
    return At(config);
}
Address MpLookup(Address unused, int score, int season, Method method) { assert(!unused); return Lookup(score, season, method, false); }
Address BrLookup(Address unused, int score, int season, Method method) { assert(!unused); return Lookup(score, season, method, true); }
Address LiveManager(Address unused, Method method) { assert(!unused && !method); return At(manager); }

void Observe(Address store, int mode, Method method) {
    rendered = Get<Pair>(store, mode == 1 ? 0x18 : 0x38);
    renderedLocal = Get<Pair>(At(local), mode == 1 ? 0x27C : 0x26C);
    lastMethod = method;
    if (publishDuringRender) {
        publishDuringRender = false;
        profile_rank::Publish(true, 0, 24000);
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
void DetailMp(Address object, Method method) {
    ++detailCalls; Observe(Get<Address>(object, 0x128), 0, method);
    if (nativeUiInvokesFx) UiHook(detailFxRva)(object, nullptr);
}
void DetailBr(Address object, Method method) {
    ++detailCalls; Observe(Get<Address>(object, 0x130), 1, method);
    if (nativeUiInvokesFx) UiHook(detailFxRva)(object, nullptr);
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
void DetailInit(Address object, int type, Method method) {
    ++initCalls; lastInitMethod = method;
    Put(object, 0x98, type);
    if (type == 1 || type == 2) {
        // The game computes the entrance animation's parameters from its own
        // stores. Observe them before invoking any badge/FX refresh.
        entranceRank = Get<Pair>(Get<Address>(object, type == 1 ? 0x128 : 0x130), type == 1 ? 0x38 : 0x18);
        UiHook(type == 1 ? detailMpRva : detailBrRva)(object, method);
    }
}
void Pulse(Address object, Method method) {
    assert(object == At(room) || object == At(detail));
    ++pulses; lastMethod = method;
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
    Put(At(room), 0x98, At(view));
    Put(At(view), 0x2E8, At(entrance));
    Put(At(entrance), 0xB0, 1);
    Put(At(mp), 0x38, Pair{20, 5087});
    Put(At(br), 0x18, Pair{10, 2800});
    Put(At(local), 0x26C, Pair{20, 5087});
    Put(At(local), 0x27C, Pair{10, 2800});
    Put(At(mp), 0x88, 4u);
    Put(At(br), 0x20, 7u);
}
void AssertNativeStores() {
    assert(Get<Pair>(At(mp), 0x38).rank == 20 && Get<Pair>(At(mp), 0x38).score == 5087);
    assert(Get<Pair>(At(br), 0x18).rank == 10 && Get<Pair>(At(br), 0x18).score == 2800);
    assert(Get<Pair>(At(local), 0x26C).score == 5087 && Get<Pair>(At(local), 0x27C).score == 2800);
}
void Publish(bool enabled, int mode, int score) {
    profile_display::Publish(enabled, mode, score, false, 1, false, "");
}
}

namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(Address address, const Address* rvas, std::size_t count, const char*& failure) noexcept {
    assert(address == base && count == 22 && rvas[0] == localRva && rvas[14] == 0xA2FB474 &&
        rvas[15] == lobbyFxRva && rvas[16] == detailFxRva && rvas[17] == detailMpIconRva &&
        rvas[18] == detailBrIconRva && rvas[19] == detailInitRva);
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
        default: assert(false && "Do not patch the tiny getters or the level getter for rank-only display");
    }
    if (rva == detailBrRva && failHook) return -1;
    hooks[rva] = replacement;
    return 0;
}

int main() {
    using profile_display::Status;
    const profile_rank::Functions functions{DetailMpStore, DetailBrStore, MpSeason, BrSeason, MpLookup, BrLookup, LiveManager};
    ResetStores();
    assert(!profile_rank::Install(base, &functions) && hookCalls == 0);
    Publish(true, 0, 10000);
    assert(profile_display::NeedsInstall() && profile_display::State() == Status::Waiting);
    assert(!profile_rank::Install(base, &functions) && hookCalls == 0);
    unsupported = true;
    assert(!profile_rank::Install(base, &functions) && profile_display::State() == Status::Unsupported);
    unsupported = false; verified = true;
    assert(!profile_rank::Install(base, &functions) && hookCalls == 14 && profile_display::State() == Status::HookFailed);
    assert(!profile_rank::Install(base + 4096, &functions) && hookCalls == 14);
    failHook = false;
    assert(profile_rank::Install(base, &functions) && hookCalls == 15);
    assert(profile_display::Install(base) && profile_display::State() == Status::Ready && hookCalls == 15);
    assert(!profile_display::Install(base + 4096) && hookCalls == 15);
    assert(std::strstr(profile_display::StatusText(), "Waiting") && hooks.size() == 14);

    const Method metadata = &functions;
    const auto nativeLocal = local;
    const auto nativeMp = mp;
    const auto nativeBr = br;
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

    // A settings change refreshes an already-open view on its native timer.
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

    // A read-only or missing rank store must leave both score and badge native.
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
    Publish(true, 99, -8);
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

    // A previously loaded low-rank config must not drive the Legendary
    // sprite/animator/effect setter. Pass the actual selected season object.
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

    // FX initialization can occur separately from the badge refresh.
    // Turning off an FX-only override must still repaint on the native timer.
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

    // Initial entrance parameters are computed under the same projection;
    // timer refreshes must not replay the entrance animation.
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

    Publish(false, 0, 0);
    std::thread publisher([] {
        for (int i = 0; i < 1000; ++i) {
            profile_rank::Publish(true, 0, 11111);
            profile_rank::Publish(true, 1, 22222);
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
}

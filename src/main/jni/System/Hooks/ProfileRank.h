#pragma once
#include "ProfileDisplay.h"

namespace profile_rank {
using profile_display::Address;
using profile_display::Status;
using Method = const void*;

struct Functions {
    using Getter = Address(*)(Address, Method);
    using Season = unsigned(*)(Address, Method);
    using TabGetter = Address(*)(Address, int, int, Method);
    using IdGetter = int(*)(Address, Method);
    using Predicate = bool(*)(Address, Method);
    using Lookup = Address(*)(Address, int, int, Method);
    Getter detailMpStore = nullptr;
    Getter detailBrStore = nullptr;
    Season mpSeason = nullptr;
    Season brSeason = nullptr;
    Lookup mpLookup = nullptr;
    Lookup brLookup = nullptr;
    Getter manager = nullptr;
    Getter lobbyEntrance = nullptr;
    Getter rankManager = nullptr;
    TabGetter rankTab = nullptr;
    IdGetter rankId = nullptr;
    Getter lobbyArcadeEntrance = nullptr;
    Predicate arcadeIsMpRoom = nullptr;
    Predicate arcadeIsBrRoom = nullptr;
    using Refresh = void(*)(Address, Method);
    Refresh memberFx = nullptr;
    Getter clone = nullptr;
    Address (*newArray)(Address, int) = nullptr;
    void (*writeBarrier)(Address) = nullptr;
    void (*setListData)(Address, Address, int, bool, bool, Method) = nullptr;
    int (*ladderType)(Address, Method) = nullptr;
    void (*rankParam)(Address, Address, bool, Method) = nullptr;
    void (*label)(Address, Address, Address, Method) = nullptr;
    Getter encode = nullptr;
    Address (*smallBadge)(Address, Address, Method) = nullptr;
    void (*sprite)(Address, Address, Address, Method) = nullptr;
    void (*portrait)(Address, Address, std::uint64_t, Method) = nullptr;
};

// No. 1 of the last opened server leaderboard, shown as the local player on this device only.
struct TopPlayer {
    int points[2]{};
    int level = 0;
    char name[40]{};
};
void PublishCopyTop(bool enabled) noexcept;
bool CopyTopRequested() noexcept;
bool ReadCopiedTop(TopPlayer& top) noexcept;
const char* CopyStatusText() noexcept;

void Publish(bool mp, int mpPoints, bool br, int brPoints) noexcept;
bool Requested() noexcept;
Status State() noexcept;
const char* StatusText() noexcept;
bool Install(Address base, const Functions* functions = nullptr) noexcept;

struct InviteSelection {
    std::uint64_t revision = 0;
    Address store = 0;
    int points = 0;
};
bool ReadInviteSelection(std::uint64_t player, InviteSelection& selection) noexcept;
}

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
    // This build retains the unused first argument on static IL2CPP calls.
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
};

void Publish(bool mp, int mpPoints, bool br, int brPoints) noexcept;
bool Requested() noexcept;
Status State() noexcept;
const char* StatusText() noexcept;
bool Install(Address base, const Functions* functions = nullptr) noexcept;

// Read-only input for the invite card's local presentation. This does not
// project a score/rank pair into a datastore or alter invitation data.
struct InviteSelection {
    std::uint64_t revision = 0;
    Address store = 0;
    int points = 0;
};
bool ReadInviteSelection(std::uint64_t player, InviteSelection& selection) noexcept;
}

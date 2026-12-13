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
}

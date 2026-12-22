#pragma once
#include "ProfileRank.h"

namespace profile_invite {
using Address = profile_rank::Address;
using Method = const void*;

struct Functions {
    bool (*selection)(std::uint64_t, profile_rank::InviteSelection&) noexcept = nullptr;
    unsigned (*season)(Address, Method) = nullptr;
    Address (*byPoints)(Address, int, int, Method) = nullptr;
    Address (*byLevel)(Address, int, int, Method) = nullptr;
    Address (*assist)(Address, Method) = nullptr;
    Address (*limits)(Address, int, Method) = nullptr;
    Address (*rankName)(Address, Method) = nullptr;
    Address (*spriteName)(Address, Method) = nullptr;
    bool (*active)(Address, Method) = nullptr;
    void (*label)(Address, Address, Address, Method) = nullptr;
    void (*sprite)(Address, Address, Address, Method) = nullptr;
    void (*reflow)(Address, Method) = nullptr;
};

bool Ready() noexcept;
const char* StatusText() noexcept;
bool Install(Address base, const Functions* bindings = nullptr) noexcept;
}

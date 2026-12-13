#pragma once
#include <cstdint>

namespace profile_display {
using Address=std::uintptr_t;
enum class Status {Waiting,Ready,Unsupported,HookFailed};
inline constexpr int MaxPoints=9999999;
void Publish(bool rank,int mode,int points,bool level,int value,bool name,const char* text) noexcept;
Status State() noexcept;
bool NeedsInstall() noexcept;
const char* StatusText() noexcept;
bool Install(Address base) noexcept;
}

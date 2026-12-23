#pragma once
#include <cstdint>
#include "ProfileStreak.h"
#include "ProfileCopy.h"

namespace profile_display {
using Address=std::uintptr_t;
enum class Status {Waiting,Ready,Unsupported,HookFailed};
inline constexpr int MaxPoints=9999999;
void Publish(bool mp,int mpPoints,bool br,int brPoints,bool level,int value,bool name,const char* text) noexcept;
Status State() noexcept;
bool NeedsInstall() noexcept;
const char* StatusText() noexcept;
using StringAllocator = void*(*)(void*,int,const void*);
using ByteEncoder = Address(*)(Address,const void*);
bool Install(Address base,StringAllocator allocator=nullptr,ByteEncoder encoder=nullptr) noexcept;
bool RoomRequested() noexcept;
std::uint64_t RoomRevision() noexcept;
int RoomLevel(int native) noexcept;
Address RoomName(Address native);
Address RoomNameBytes(Address native);
Address RoomLevelText(int native);
inline void PublishWinStreak(bool enabled,int count) noexcept { profile_streak::Publish(enabled,count); }
}

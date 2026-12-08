#pragma once
#include "../Runtime/ManagedRead.h"
#include "../Trigger/NativeProfile.h"
#include "../Security/Access.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>

namespace kill_icon {
inline int Captured(const void* weaponConf) noexcept {
    std::uint32_t raw=0;
    return managed_read::Read(reinterpret_cast<std::uintptr_t>(weaponConf),0x78,raw) &&
        raw/10000000u==60u?static_cast<int>(raw):0;
}

#if defined(__ANDROID__) && defined(__aarch64__) && !defined(STUDIO_STANDALONE_PREVIEW)

namespace native {

using Metadata = void*;
using Getter = void* (*)(void*, Metadata);

inline constexpr std::size_t pawnPlayerInfo = 0x5c8;
inline constexpr std::uintptr_t localPawnRva = 0x8012A6C;
inline constexpr std::uintptr_t currentInventoryRva = 0xA0BBAF8;

inline constexpr std::array<PhantomTrigger::NativeProfileDetail::CodeCheck, 2> profile{{
    {"Kill icon local player differs", localPawnRva,
     {0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xb0,0x68,0xce,0x50,0x39,0xe8,0x00,0x00,0x37}},
    {"Kill icon inventory differs", currentInventoryRva,
     {0x00,0xe8,0x41,0xf9,0xc0,0x03,0x5f,0xd6,0x00,0xec,0x41,0xf9,0xc0,0x03,0x5f,0xd6}}
}};

inline std::atomic<bool> available{false};
inline std::atomic<bool> attempted{false};
inline std::mutex installMutex;
inline std::uintptr_t library = 0;
inline Getter localPawn = nullptr;
inline Getter currentInventory = nullptr;

inline bool Install(std::uintptr_t base) noexcept {
    if (!base) return false;
    std::lock_guard<std::mutex> lock(installMutex);
    if (available.load(std::memory_order_acquire)) return library==base;
    if (library && library != base) return false;
    if (!license::Allows(license::Capability::Features)) return false;
    attempted.store(true, std::memory_order_release);
    const char* failure = nullptr;
    if (!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(
            base, profile.data(), profile.size(), failure)) return false;
    localPawn = reinterpret_cast<Getter>(base + localPawnRva);
    currentInventory = reinterpret_cast<Getter>(base + currentInventoryRva);
    library = base;
    available.store(true, std::memory_order_release);
    return true;
}

inline void* LocalInventory(void*& pawn) {
    pawn=nullptr;
    if (!available.load(std::memory_order_acquire)) return nullptr;
    if (!localPawn || !currentInventory) return nullptr;
    pawn = localPawn(nullptr, nullptr);
    if (!pawn) return nullptr;
    void* info = nullptr;
    if(!managed_read::Read(reinterpret_cast<std::uintptr_t>(pawn),pawnPlayerInfo,info) || !info) return nullptr;
    return currentInventory(info, nullptr);
}

}

#else

namespace native {

inline bool Install(std::uintptr_t) noexcept { return false; }
inline void* LocalInventory(void*& pawn) noexcept { pawn=nullptr;return nullptr; }

}

#endif

}

#pragma once
#include <atomic>
#include <cstdint>

namespace profile_streak {
using Address = std::uintptr_t;
using Method = const void*;
inline std::atomic<std::uint64_t> request{0};
inline void Publish(bool enabled, int count) noexcept {
    if (count < 1) count = 1;
    if (count > 9999999) count = 9999999;
    request.store((static_cast<std::uint64_t>(count) << 1) | (enabled ? 1u : 0u), std::memory_order_release);
}
inline bool Requested() noexcept { return request.load(std::memory_order_acquire) & 1u; }
struct Functions {
    Address (*room)(Address, Method) = nullptr;
    int (*module)(Address, Method) = nullptr;
    void (*setData)(Address, int, int, bool, int, Method) = nullptr;
    Address (*node)(Address, Method) = nullptr;
    Address (*transform)(Address, Method) = nullptr;
    void (*firstSibling)(Address, Method) = nullptr;
    int (*siblingIndex)(Address, Method) = nullptr;
    void (*setSiblingIndex)(Address, int, Method) = nullptr;
    void (*reposition)(Address, Method) = nullptr;
};
bool Ready() noexcept;
bool Install(Address base, const Functions* bindings = nullptr) noexcept;
}

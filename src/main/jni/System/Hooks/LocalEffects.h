#pragma once
#include <atomic>
#include <cstdint>

namespace local_effects {
using Address=std::uintptr_t;
using Method=const void*;
struct Vec3 {float x,y,z;};
inline std::atomic<unsigned> requested{0};
inline void Publish(bool flash,bool smoke,bool oxygen) noexcept {
    requested.store((flash?1u:0u)|(smoke?2u:0u)|(oxygen?4u:0u),std::memory_order_release);
}
struct Functions {
    Address (*localPawn)(Address,Method)=nullptr;
    Address (*transform)(Address,Method)=nullptr;
    Vec3 (*scale)(Address,Method)=nullptr;
    void (*setScale)(Address,Vec3,Method)=nullptr;
    float (*maxOxygen)(Address,Method)=nullptr;
    void (*setOxygen)(Address,float,Method)=nullptr;
};
bool Install(Address base,const Functions* functions=nullptr) noexcept;
bool Ready() noexcept;
}

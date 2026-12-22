#pragma once
#include <cstdint>
#include <vector>
namespace gunsmith_camos {
using Address=std::uintptr_t;
using Method=const void*;
struct Choice {
    std::uint32_t base=0,weapon=0,camo=0;
    bool active=false;
};
struct Functions {
    Address (*clone)(Address,Method)=nullptr;
    void (*barrier)(Address)=nullptr;
    void (*weaponIds)(Address,std::uint32_t*,std::uint32_t*,Method)=nullptr;
    bool (*usesCamoId)(Address,Method)=nullptr;
    void (*refresh)(Address,Method)=nullptr;
};
void Enable(bool value) noexcept;
bool Enabled() noexcept;
bool Requested() noexcept;
std::uint64_t Revision() noexcept;
std::vector<Choice> Choices();
bool Restore(const std::vector<Choice>& choices);
bool Install(Address base,const Functions* bindings=nullptr) noexcept;
bool Ready() noexcept;
}

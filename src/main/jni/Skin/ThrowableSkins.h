#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace throwable_skins {
using Address=std::uintptr_t;
using Method=const void*;
struct Choice {
    std::uint32_t id=0,base=0,appearance=0;
    unsigned rarity=0;
    Address object=0,klass=0;
};
struct Functions {Address (*name)(Address,Method)=nullptr;};
bool Install(Address base,const Functions* functions=nullptr) noexcept;
void Refresh();
const char* StatusText() noexcept;
std::shared_ptr<const std::vector<Choice>> Catalog();
std::string Label(const Choice& choice);
bool Enabled() noexcept;
void SetEnabled(bool enabled) noexcept;
bool Select(std::uint32_t base,std::uint32_t config);
std::uint32_t Selection(std::uint32_t base);
std::vector<std::pair<std::uint32_t,std::uint32_t>> Selections();
void Clear();
inline bool ParseId(const std::string& text,std::uint32_t& result) {
    if(text.empty() || text.size()>10) return false;
    std::uint64_t value=0;
    for(unsigned char c:text) {
        if(c<'0'||c>'9') return false;
        value=value*10+c-'0';if(value>UINT32_MAX) return false;
    }
    result=static_cast<std::uint32_t>(value);return value!=0;
}
}

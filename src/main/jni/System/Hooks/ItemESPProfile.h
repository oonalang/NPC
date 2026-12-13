#pragma once
#include "../../Runtime/ManagedRead.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

// Adapted from the supplied ESPItems.h / ItemNames.h (@Veltrixzx).
// Dump 1.6.59 uses Equip=3, Medicine=5 and Throwing=6. These are not
// throwable/armor/bag respectively. ItemConfigType is at +0xA0, not +0xB0.
namespace item_esp {
using Address=std::uintptr_t;
constexpr std::size_t slotLimit=2048;
constexpr float defaultDistance=200.f;
struct Schema {int kind;std::size_t id;Address name;const char* fallback;};
inline constexpr Schema schemas[]{
    {1,0x4C,0xA304CA0,"Weapon"},{2,0x2C,0xA2F30E0,"Ammo"},
    {3,0x38,0xA2F883C,"Equipment"},{4,0x50,0xA2F9E5C,"Attachment"},
    {5,0x50,0xA2FD028,"Medicine"},{6,0x38,0xA303500,"Throwable"},
    {7,0x30,0xA301CFC,"Skill item"},{8,0x34,0xA2FE438,"Perk"},
    {12,0x24,0xA2F3B5C,"Consumable"},{21,0x24,0x80E8C28,"Armor"}};
inline const Schema* Kind(int kind) {
    for(const auto& schema:schemas) if(schema.kind==kind) return &schema;
    return nullptr;
}
inline float DistanceLimit(float value) {
    return std::isfinite(value)?std::clamp(value,10.f,500.f):defaultDistance;
}
struct Record {Address item=0,config=0;const Schema* schema=nullptr;std::uint32_t id=0,weapon=0;};
inline bool Describe(Address item,Record& record) {
    record={};int kind=0;Address config=0;
    if(!managed_read::Read(item,0xA0,kind)) return false;
    const auto schema=Kind(kind);
    if(!schema || !managed_read::Read(item,0xD8,config) || !config) return false;
    std::uint32_t id=0;
    if(!managed_read::Read(config,schema->id,id) || !id) return false;
    record={item,config,schema,id,0};
    Address weapon=0;
    if(kind==1 && managed_read::Read(item,0xE0,weapon))
        managed_read::Read(weapon,0x40,record.weapon);
    return true;
}
inline bool ReadItems(Address manager,std::array<Address,slotLimit>& items,std::size_t& count) {
    count=0;Address dictionary=0,values=0,capacity=0;int generation=0,latest=0;
    if(!managed_read::Read(manager,0x118,dictionary) ||
        !managed_read::Read(dictionary,0x28,values) ||
        !managed_read::Read(dictionary,0x40,generation) ||
        !managed_read::Read(values,0x18,capacity) || !capacity || capacity>1048576) return false;
    const auto size=std::min<std::size_t>(capacity,slotLimit);
    for(std::size_t at=0;at<size;) {
        const auto batch=std::min<std::size_t>(size-at,4096/sizeof(Address));
        const auto offset=0x20+at*sizeof(Address);
        if(values>UINTPTR_MAX-offset || !managed_read::Copy(values+offset,items.data()+at,batch*sizeof(Address))) return false;
        at+=batch;
    }
    if(!managed_read::Read(dictionary,0x40,latest) || generation!=latest) return false;
    count=size;return true;
}
inline std::string NativeText(Address value) {
    int length=0;
    if(!managed_read::Read(value,0x10,length) || length<=0 || length>512) return {};
    std::array<char16_t,129> units{};
    const auto count=std::min(length,128);
    if(value>UINTPTR_MAX-0x14 || !managed_read::Copy(value+0x14,units.data(),count*sizeof(char16_t))) return {};
    std::string text;
    for(int i=0;i<count;++i) {
        std::uint32_t code=units[i];
        if(code>=0xD800 && code<=0xDBFF) {
            if(i+1>=count || units[i+1]<0xDC00 || units[i+1]>0xDFFF) continue;
            code=0x10000+((code-0xD800)<<10)+(units[++i]-0xDC00);
        } else if(code>=0xDC00 && code<=0xDFFF) continue;
        if(code<32 || code==127) {text+=' ';continue;}
        if(code<0x80) text+=static_cast<char>(code);
        else if(code<0x800) {text+=static_cast<char>(0xC0|(code>>6));text+=static_cast<char>(0x80|(code&63));}
        else if(code<0x10000) {text+=static_cast<char>(0xE0|(code>>12));text+=static_cast<char>(0x80|((code>>6)&63));text+=static_cast<char>(0x80|(code&63));}
        else {text+=static_cast<char>(0xF0|(code>>18));text+=static_cast<char>(0x80|((code>>12)&63));text+=static_cast<char>(0x80|((code>>6)&63));text+=static_cast<char>(0x80|(code&63));}
    }
    return text;
}
}

#pragma once
#include "ItemESPProfile.h"
#include "ItemNames.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include <cstdio>
#include <unordered_map>

namespace item_esp {
inline bool Supported(Address base) {
    static Address verified=0;
    if(verified) return base==verified;
    constexpr Address rvas[]{0x5BDC4C8,0xA304CA0,0xA2F30E0,0xA2F883C,0xA2F9E5C,
        0xA2FD028,0xA303500,0xA301CFC,0xA2FE438,0xA2F3B5C,0x80E8C28};
    const char* failure=nullptr;
    if(!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base,rvas,std::size(rvas),failure)) return false;
    verified=base;return true;
}
inline std::string Name(const Record& record,Address base,Address owner) {
    struct Label {Address config;std::string value;};
    static std::unordered_map<std::uint64_t,Label> cache;
    static Address match=0;
    if(match!=owner) {cache.clear();match=owner;}
    const auto key=(std::uint64_t(record.schema->kind)<<32)|record.id;
    const auto found=cache.find(key);
    if(found!=cache.end() && found->second.config==record.config) return found->second.value;
    using Getter=Address(*)(Address,const void*);
    auto name=NativeText(reinterpret_cast<Getter>(base+record.schema->name)(record.config,nullptr));
    if(!name.empty()) {
        if(cache.size()>=1024) cache.clear();
        cache[key]={record.config,name};return name;
    }
    if(record.schema->kind==1 && record.weapon) {
        name=EWeaponConfigIDToString(static_cast<int>(record.weapon));
        if(!name.empty()) return name;
    }
    return record.schema->fallback;
}
inline ImU32 Color(int kind) {
    switch(kind) {
        case 1:return IM_COL32(255,215,0,255);
        case 2:return IM_COL32(144,238,144,255);
        case 4:return IM_COL32(255,130,100,255);
        case 5:return IM_COL32(130,240,200,255);
        case 6:return IM_COL32(255,160,40,255);
        case 21:return IM_COL32(135,206,250,255);
        default:return IM_COL32(205,190,255,255);
    }
}
}
inline void DrawWeaponItemESP(ImDrawList* draw,int width,int height,MatchGame* match,Pawn* local,Vector3 origin) {
    if(!draw || !Config.ESPMenu.WeaponItem || !license::Allows(license::Capability::Features) ||
        !match || !Tools::IsPtrValid(local) || !item_esp::Supported(static_cast<std::uintptr_t>(m_unity))) return;
    const auto manager=match->get_DroppedPickUpMgr();
    std::array<item_esp::Address,item_esp::slotLimit> items{};
    std::size_t count=0;
    if(!item_esp::ReadItems(reinterpret_cast<std::uintptr_t>(manager),items,count)) return;
    const auto camera=Camera::get_main();
    if(!Tools::IsPtrValid(camera)) return;
    const float range=item_esp::DistanceLimit(Config.ESPMenu.WeaponItemDistance);
    const auto font=ImGui::GetFont();
    int labels=0;
    for(std::size_t i=0;i<count && labels<256;++i) {
        item_esp::Record record;
        if(!item_esp::Describe(items[i],record)) continue;
        item_esp::Address native=0;
        if(!managed_read::Read(items[i],0x10,native) || !native) continue;
        auto* item=reinterpret_cast<BRDroppedPickUpNormal*>(items[i]);
        const auto transform=item->get_transform();
        if(!Tools::IsPtrValid(transform)) continue;
        const auto position=transform->get_position();
        const float distance=Vector3::Distance(origin,position);
        if(!std::isfinite(distance) || distance>range) continue;
        const auto screen=camera->WorldToScreenPoint(position);
        if(!std::isfinite(screen.x) || !std::isfinite(screen.y) || !std::isfinite(screen.z) || screen.z<=0.f ||
            screen.x<0.f || screen.x>width || screen.y<0.f || screen.y>height) continue;
        const auto name=item_esp::Name(record,static_cast<std::uintptr_t>(m_unity),reinterpret_cast<std::uintptr_t>(match));
        char label[560];std::snprintf(label,sizeof(label),"%s [%dm]",name.c_str(),static_cast<int>(distance));
        const auto measured=font->CalcTextSizeA(15.f,10000.f,0.f,label);
        const ImVec2 at{std::clamp(screen.x-measured.x*.5f,0.f,std::max(0.f,width-measured.x)),height-screen.y};
        draw->AddText(font,15.f,at+ImVec2{1.f,1.f},IM_COL32(0,0,0,230),label);
        draw->AddText(font,15.f,at,item_esp::Color(record.schema->kind),label);
        ++labels;
    }
}

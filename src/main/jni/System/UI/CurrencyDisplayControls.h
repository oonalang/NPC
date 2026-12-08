#pragma once
#include "../../Lite/Widgets.h"
#include "../../ImGui/custom_widgets.hpp"
#include "../../ImGui/imgui_internal.h"
#include "../Hooks/CurrencyDisplay.h"
#include <cstring>

namespace currency_display::ui {
static void CurrencyDisplayControls() {
    static char field[21]{},digits[21]{};
    static bool editing=false;
    const auto apply=[](const char* text) {
        std::uint64_t value=0;
        if(*text && !currency_display::Parse(text,value)) return false;
        currency_display::Publish(*text!='\0',value);
        return true;
    };
    if(!editing) {
        const auto current=currency_display::Decimal(currency_display::amount.load(std::memory_order_relaxed));
        std::memcpy(field,current.data(),current.size());
        if(!currency_display::requested.load(std::memory_order_acquire)) field[0]='\0';
    }
    ImGui::SetNextItemWidth(-1);
    const float height=std::max(48.f,38.f*c::scale);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(ImGui::GetStyle().FramePadding.x,
        std::max(ImGui::GetStyle().FramePadding.y,(height-ImGui::GetFontSize())*.5f)));
    if(Comic::InputText("##cod_points",field,sizeof(field),ImVec2(0,height),ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank,"")) apply(field);
    editing=ImGui::IsItemActive();
    if(ImGui::IsItemHovered() && ImGui::IsMouseReleased(0) &&
        ImGui::GetIO().MouseSource==ImGuiMouseSource_TouchScreen &&
        (!custom::touch::Applies() || custom::touch::Tap())) {
        std::memcpy(digits,field,sizeof(digits));
        ImGui::ClearActiveID();editing=false;ImGui::OpenPopup("##cp_amount");
    }
    ImGui::PopStyleVar();
    const auto display=ImGui::GetIO().DisplaySize;
    const float modalWidth=std::min(340.f*c::scale,display.x-24.f);
    ImGui::SetNextWindowPos(ImVec2(display.x*.5f,display.y*.5f),ImGuiCond_Always,ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(modalWidth,0),ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(modalWidth,0),ImVec2(modalWidth,std::max(48.f,display.y-16.f)));
    if(ImGui::BeginPopupModal("##cp_amount",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize|
        ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextUnformatted("Cod Points");
        ImGui::SetNextItemWidth(-1);
        Comic::InputText("##cp_digits",digits,sizeof(digits),ImVec2(0,height),ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank,"");
        const float gap=ImGui::GetStyle().ItemSpacing.x;
        const float width=(ImGui::GetContentRegionAvail().x-gap*2)/3;
        constexpr const char* keys[]{"1","2","3","4","5","6","7","8","9","Clear","0","Delete"};
        for(int i=0;i<12;++i) {
            if(custom::Button(keys[i],ImVec2(width,height))) {
                const auto length=std::strlen(digits);
                if(i==9) digits[0]='\0';
                else if(i==11) {if(length) digits[length-1]='\0';}
                else if(length<sizeof(digits)-1) {digits[length]=keys[i][0];digits[length+1]='\0';}
            }
            if(i%3!=2) ImGui::SameLine();
        }
        const float half=(ImGui::GetContentRegionAvail().x-gap)*.5f;
        if(custom::Button("Cancel",ImVec2(half,height))) ImGui::CloseCurrentPopup();
        ImGui::SameLine();
        std::uint64_t parsed=0;
        ImGui::BeginDisabled(*digits && !currency_display::Parse(digits,parsed));
        if(custom::Button("Apply",ImVec2(half,height)) && apply(digits)) {
            std::memcpy(field,digits,sizeof(field));ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();ImGui::EndPopup();
    }
}
}

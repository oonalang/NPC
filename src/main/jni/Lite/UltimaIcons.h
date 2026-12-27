#pragma once
#include "../ImGui/imgui_internal.h"
#include "Horizon.h"
namespace ultima_icons {
enum class Icon { Home, Eye, Focus, Chip, Layers, Display, Lock, Sliders, Clock, Bolt, Minimize, Chevron };
inline shai_lite::Canvas Ink(ImDrawList* draw) {
    return {draw,shai_lite::artwork,ImGui::GetFont(),ImGui::GetFont(),{0,0},1.f};
}
inline void Draw(ImDrawList* draw,Icon icon,ImVec2 center,float scale,ImU32 ink) {
    if(icon==Icon::Minimize) {draw->AddRectFilled(center-ImVec2(9,1.5f)*scale,center+ImVec2(9,1.5f)*scale,ink);return;}
    if(icon==Icon::Chevron) {
        const ImVec2 v[]={center+ImVec2(-4,-2)*scale,center+ImVec2(0,2)*scale,center+ImVec2(4,-2)*scale};
        draw->AddPolyline(v,3,ink,0,2.f*scale);return;
    }
    constexpr int symbols[]={0,1,2,4,5,7,9,6,0,3,0,0};
    Ink(draw).icon(symbols[static_cast<int>(icon)],center.x,center.y,24.f*scale,ink);
}
inline void DrawMark(ImDrawList* draw,ImVec2 center,float scale,ImU32 ink,ImU32) {
    Ink(draw).logo(center.x,center.y,32.f*scale,ink);
}
}


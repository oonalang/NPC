#pragma once
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include "StudioFonts.h"
#include "ControlDescriptions.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>

namespace StudioUI {
static ImFont* BodyFont = nullptr;
static ImFont* TitleFont = nullptr;
static float Scale = 1.0f;
static float BottomInset = 0;
static ImVec2 UsableDisplaySize() {
    const ImVec2 size=ImGui::GetIO().DisplaySize;
    return ImVec2(size.x,std::max(0.f,size.y-std::max(0.f,BottomInset)));
}
static bool GridOpen = false;
static bool ExclusiveDrag = false;
static int CurrentIcon = 0;
static const char* PendingSection = nullptr;
static ImGuiID ScrollOwner = 0;
static ImVec2 ScrollStart, ScrollLast;
static bool ScrollDragging = false;
static float S(float n) { return n * Scale; }
static ImVec2 V(float x, float y) { return ImVec2(S(x), S(y)); }
static ImVec2 Add(ImVec2 a, ImVec2 b) { return ImVec2(a.x+b.x, a.y+b.y); }
static float Clamp(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
static ImU32 Ink() { return IM_COL32(248,250,255,255); }
static ImU32 Muted() { return IM_COL32(187,196,212,255); }
static ImU32 Accent(int alpha=255) {
    ImVec4 c=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    c.w=alpha/255.f;
    return ImGui::ColorConvertFloat4ToU32(c);
}
static void ResetGestures() {
    ScrollOwner=0; ScrollDragging=false; ExclusiveDrag=false;
}
static void Initialize(ImGuiIO& io) {
    ImFontConfig config;
    config.FontDataOwnedByAtlas=false;
    config.OversampleH=2; config.OversampleV=1;
    BodyFont=io.Fonts->AddFontFromMemoryTTF((void*)RegularFontData,sizeof(RegularFontData),22,&config);
    TitleFont=io.Fonts->AddFontFromMemoryTTF((void*)HeadingFontData,sizeof(HeadingFontData),30,&config);
    if(!BodyFont) BodyFont=io.Fonts->AddFontDefault();
    if(!TitleFont) TitleFont=BodyFont;
    io.FontDefault=BodyFont;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    GridOpen=false;
    ResetGestures();
}
struct Theme {
    ImGuiStyle previous;
    explicit Theme(const float* accent) : previous(ImGui::GetStyle()) {
        const ImVec2 display=ImGui::GetIO().DisplaySize;
        const bool portrait=display.y>display.x;
        Scale=Clamp(portrait?std::min(display.x/440.f,display.y/900.f):
                    std::min(display.x/1040.f,display.y/700.f),.65f,2.5f);
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        style.WindowPadding=ImVec2(12,12);
        style.FramePadding=ImVec2(9,7);
        style.ItemSpacing=ImVec2(8,6);
        style.ItemInnerSpacing=ImVec2(7,5);
        style.CellPadding=ImVec2(5,5);
        style.WindowRounding=8; style.ChildRounding=5;
        style.FrameRounding=4; style.PopupRounding=5;
        style.ScrollbarSize=7; style.ScrollbarRounding=4;
        style.GrabMinSize=11; style.GrabRounding=3;
        style.WindowBorderSize=1; style.ChildBorderSize=1;
        style.WindowMenuButtonPosition=ImGuiDir_None;
        auto* c=style.Colors;
        const ImVec4 a(.69f,.60f,.98f,1.f);
        c[ImGuiCol_Text]=ImVec4(.94f,.94f,.96f,1.f);
        c[ImGuiCol_TextDisabled]=ImVec4(.49f,.50f,.55f,1.f);
        c[ImGuiCol_WindowBg]=ImVec4(.075f,.075f,.085f,.98f);
        c[ImGuiCol_ChildBg]=ImVec4(.10f,.10f,.115f,.98f);
        c[ImGuiCol_PopupBg]=ImVec4(.12f,.12f,.14f,1.f);
        c[ImGuiCol_Border]=ImVec4(.25f,.25f,.29f,.85f);
        c[ImGuiCol_FrameBg]=ImVec4(.15f,.15f,.17f,1.f);
        c[ImGuiCol_FrameBgHovered]=ImVec4(.21f,.20f,.25f,1.f);
        c[ImGuiCol_FrameBgActive]=ImVec4(.28f,.25f,.35f,1.f);
        c[ImGuiCol_Button]=ImVec4(.15f,.15f,.17f,1.f);
        c[ImGuiCol_ButtonHovered]=ImVec4(.22f,.21f,.27f,1.f);
        c[ImGuiCol_ButtonActive]=ImVec4(.31f,.27f,.41f,1.f);
        c[ImGuiCol_Header]=ImVec4(.25f,.23f,.34f,1.f);
        c[ImGuiCol_HeaderHovered]=ImVec4(.29f,.26f,.38f,1.f);
        c[ImGuiCol_HeaderActive]=ImVec4(.34f,.29f,.46f,1.f);
        c[ImGuiCol_CheckMark]=a; c[ImGuiCol_SliderGrab]=a;
        c[ImGuiCol_SliderGrabActive]=a; c[ImGuiCol_NavHighlight]=a;
        c[ImGuiCol_TextSelectedBg]=ImVec4(a.x,a.y,a.z,.32f);
        c[ImGuiCol_ScrollbarBg]=ImVec4(.08f,.08f,.10f,1.f);
        c[ImGuiCol_ScrollbarGrab]=ImVec4(.30f,.30f,.34f,1.f);
        c[ImGuiCol_ScrollbarGrabHovered]=ImVec4(.40f,.39f,.45f,1.f);
        c[ImGuiCol_ScrollbarGrabActive]=a;
        style.ScaleAllSizes(Scale);
        ImGui::GetStyle()=style;
        ImGui::PushFont(BodyFont);
    }
    ~Theme() { ImGui::PopFont(); ImGui::GetStyle()=previous; }
};
static void Text(ImDrawList* d, ImVec2 p, float size, ImU32 color, const char* value,
                 float wrap=0, bool heading=false) {
    d->AddText(heading?TitleFont:BodyFont,S(size),p,color,value,nullptr,wrap);
}
static float TextHeight(const char* value,float size,float width,bool heading=false) {
    return (heading?TitleFont:BodyFont)->CalcTextSizeA(S(size),FLT_MAX,width,value).y;
}

static void Glass(ImDrawList* d,ImVec2 p,ImVec2 size,float radius=26,bool active=false,bool hovered=false) {
    const ImVec2 end=Add(p,size);
    const float r=S(radius);
    d->AddRectFilled(Add(p,V(0,3)),Add(end,V(0,3)),IM_COL32(0,0,0,105),r);
    d->AddRectFilled(p,end,active?IM_COL32(43,35,103,248):IM_COL32(9,15,37,246),r);
    if(hovered) d->AddRectFilled(p,end,IM_COL32(88,70,190,34),r);
    d->AddRect(p,end,active?IM_COL32(132,116,255,245):IM_COL32(51,65,111,220),r,0,S(active?1.6f:1.f));
    if(active) d->AddRect(p,end,IM_COL32(115,98,255,75),r+S(3),0,S(3));
    d->AddLine(ImVec2(p.x+r,p.y+S(1)),ImVec2(end.x-r,p.y+S(1)),
               active?IM_COL32(192,184,255,185):IM_COL32(83,94,145,115),S(1));
}
static bool Tap(const char* id,ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,ImVec4(0,0,0,0));
    const bool pressed=ImGui::Selectable(id,false,ImGuiSelectableFlags_DontClosePopups,size);
    ImGui::PopStyleColor(2);
    
    return pressed && !(ImGui::IsMouseReleased(0) &&
        ImGui::GetIO().MouseDragMaxDistanceSqr[0]>S(8)*S(8));
}
static bool Button(const char* label,ImVec2 size=ImVec2(0,0),bool primary=false) {
    if(primary) ImGui::PushStyleColor(ImGuiCol_Button,ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    const bool clicked=ImGui::Button(label,size);
    if(primary) ImGui::PopStyleColor();
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    return clicked && !(ImGui::IsMouseReleased(0) && ImGui::GetIO().MouseDragMaxDistanceSqr[0]>S(8)*S(8));
}
static void Icon(ImDrawList* d, ImVec2 p, float size, int kind, ImU32 color) {
    const float u=size/24.f;
    auto v=[&](float x,float y){return ImVec2(p.x+x*u,p.y+y*u);};
    const float line=std::max(1.f,2*u);
    if(kind==0) { 
        d->AddBezierCubic(v(2,12),v(7,3),v(17,3),v(22,12),color,line);
        d->AddBezierCubic(v(2,12),v(7,21),v(17,21),v(22,12),color,line);
        d->AddCircle(v(12,12),4*u,color,16,line);
    } else if(kind==1) { 
        d->AddCircleFilled(v(14,4),2*u,color,12);
        d->AddLine(v(13,8),v(10,14),color,line);
        d->AddLine(v(13,8),v(7,9),color,line);
        d->AddLine(v(13,8),v(18,13),color,line);
        d->AddLine(v(10,14),v(5,21),color,line);
        d->AddLine(v(10,14),v(16,16),color,line);
        d->AddLine(v(16,16),v(19,22),color,line);
    } else if(kind==2) { 
        d->AddCircle(v(12,12),7*u,color,20,line);
        d->AddCircleFilled(v(12,12),2*u,color,12);
        d->AddLine(v(12,1),v(12,6),color,line); d->AddLine(v(12,18),v(12,23),color,line);
        d->AddLine(v(1,12),v(6,12),color,line); d->AddLine(v(18,12),v(23,12),color,line);
    } else if(kind==3) { 
        for(int i=0;i<3;++i) {
            const float x=i==0?12.f:(i==1?6.f:18.f), y=i==0?3.f:12.f;
            ImVec2 points[]={v(x,y),v(x+5,y+3),v(x+5,y+9),v(x,y+12),v(x-5,y+9),v(x-5,y+3)};
            d->AddPolyline(points,6,color,ImDrawFlags_Closed,line);
            d->AddLine(v(x-5,y+3),v(x,y+6),color,line);
            d->AddLine(v(x+5,y+3),v(x,y+6),color,line);
            d->AddLine(v(x,y+6),v(x,y+12),color,line);
        }
    } else { 
        d->AddCircle(v(12,12),6*u,color,16,line*1.6f);
        d->AddCircle(v(12,12),2*u,color,12,line);
        for(int i=0;i<8;++i) {
            const float a=i*3.14159265f/4;
            d->AddLine(v(12+7*cosf(a),12+7*sinf(a)),v(12+10*cosf(a),12+10*sinf(a)),color,line*1.8f);
        }
    }
}
static void EndGrid() {
    if(GridOpen) { ImGui::EndTable(); GridOpen=false; }
}
static void NextCell(bool fullWidth=false) {
    if(!GridOpen) {
        const int columns=!fullWidth && ImGui::GetContentRegionAvail().x>=S(570)?2:1;
        GridOpen=ImGui::BeginTable("##glass_grid",columns,ImGuiTableFlags_SizingStretchSame);
    }
    if(GridOpen) ImGui::TableNextColumn();
}
static void Section(const char* title) {
    EndGrid();
    ImGui::PushID(title);
    const ImVec2 p=ImGui::GetCursorScreenPos();
    Text(ImGui::GetWindowDrawList(),Add(p,V(6,12)),12,Muted(),title);
    ImGui::Dummy(V(1,38));
    if(PendingSection && std::strcmp(PendingSection,title)==0) {
        ImGui::SetScrollHereY(0); PendingSection=nullptr;
    }
    ImGui::PopID();
}
static bool Toggle(const char* label,bool* value) {
    const bool master=std::strcmp(label,"Enable ESP")==0 || std::strcmp(label,"Aimlock")==0;
    if(master) EndGrid();
    NextCell(master); ImGui::PushID(label);
    const ImVec2 p=ImGui::GetCursorScreenPos();
    const float width=std::max(S(1),ImGui::GetContentRegionAvail().x);
    const float textWidth=std::max(S(20),width-S(69));
    const float labelHeight=TextHeight(label,15,textWidth);
    const float height=std::max(S(38),labelHeight+S(16));
    const bool pressed=Tap("##toggle",ImVec2(width,height));
    if(pressed && value) *value=!*value;
    const bool enabled=value && *value;
    auto* d=ImGui::GetWindowDrawList();
    if(ImGui::IsItemHovered()) d->AddRectFilled(p,Add(p,ImVec2(width,height)),IM_COL32(42,40,50,255),S(4));
    d->AddLine(ImVec2(p.x,p.y+height),ImVec2(p.x+width,p.y+height),IM_COL32(52,52,60,255));
    const ImVec2 track(p.x+std::max(S(0),width-S(42)),p.y+(height-S(18))*.5f);
    auto* storage=ImGui::GetStateStorage();
    const ImGuiID animation=ImGui::GetID("##knob");
    float t=storage->GetFloat(animation,enabled?1.f:0.f);
    t+=((enabled?1.f:0.f)-t)*std::min(1.f,ImGui::GetIO().DeltaTime*18.f);
    storage->SetFloat(animation,t);
    d->AddRectFilled(track,Add(track,V(34,18)),enabled?Accent():IM_COL32(67,67,76,255),S(9));
    d->AddCircleFilled(Add(track,V(9+16*t,9)),S(6),enabled?IM_COL32(27,25,35,255):Ink(),20);
    Text(d,ImVec2(p.x+S(7),p.y+(height-labelHeight)*.5f),15,Ink(),label,textWidth);
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    ImGui::PopID();
    if(master) EndGrid();
    return pressed;
}
static void Sun(ImDrawList* d,ImVec2 center,float radius,ImU32 color) {
    d->AddCircleFilled(center,radius*.42f,color,24);
    for(int i=0;i<8;++i) {
        const float a=i*3.14159265f/4;
        d->AddLine(ImVec2(center.x+std::cos(a)*radius*.69f,center.y+std::sin(a)*radius*.69f),
                   ImVec2(center.x+std::cos(a)*radius,center.y+std::sin(a)*radius),color,S(2));
    }
}
static bool Slider(const char* label,float* value,float low,float high,const char* format="%.1f") {
    NextCell(); ImGui::PushID(label);
    ImGui::TextWrapped("%s",label);
    ImGui::SetNextItemWidth(-1);
    const bool changed=ImGui::SliderFloat("##value",value,low,high,format,ImGuiSliderFlags_AlwaysClamp);
    ExclusiveDrag |= ImGui::IsItemActive();
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    ImGui::PopID(); return changed;
}
template<class Enum> static void Choice(const char* label,Enum& value,const char* const* items,int count) {
    NextCell(); ImGui::PushID(label);
    ImGui::TextWrapped("%s",label);
    ImGui::SetNextItemWidth(-1);
    int selected=static_cast<int>(value);
    if(ImGui::Combo("##value",&selected,items,count)) value=static_cast<Enum>(selected);
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    ImGui::PopID();
}
static void Color(const char* label,float* value) {
    NextCell(); ImGui::PushID(label);
    const ImVec2 p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const float height=std::max(S(92),S(51)+TextHeight(Description(label),13,width-S(95)));
    Glass(ImGui::GetWindowDrawList(),p,ImVec2(width,height),26);
    Text(ImGui::GetWindowDrawList(),Add(p,V(15,18)),16,Ink(),label,width-S(95),true);
    Text(ImGui::GetWindowDrawList(),Add(p,V(15,44)),13,Muted(),Description(label),width-S(95));
    ImGui::SetCursorScreenPos(ImVec2(p.x+width-S(62),p.y+S(21)));
    float rgb[3]={0,0,0};
    if(value) {
        const bool byteRange=value[0]>1 || value[1]>1 || value[2]>1;
        for(int i=0;i<3;++i) rgb[i]=Clamp(value[i]/(byteRange?255.f:1.f),0,1);
    }
    ImGui::BeginDisabled(value==nullptr);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,V(10,10));
    if(ImGui::ColorEdit3("##value",rgb,ImGuiColorEditFlags_NoInputs|ImGuiColorEditFlags_NoLabel) && value)
        for(int i=0;i<3;++i) value[i]=rgb[i];
    ImGui::PopStyleVar(); ImGui::EndDisabled();
    ImGui::SetCursorScreenPos(p); ImGui::Dummy(ImVec2(width,height));
    ImGui::PopID();
}
static void Heading(const char* title,const char* subtitle) {
    const ImVec2 p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const float titleHeight=TextHeight(title,28,width,true);
    const float subHeight=TextHeight(subtitle,14,width);
    Text(ImGui::GetWindowDrawList(),p,28,Ink(),title,width,true);
    Text(ImGui::GetWindowDrawList(),ImVec2(p.x,p.y+titleHeight+S(8)),14,Muted(),subtitle,width);
    ImGui::Dummy(ImVec2(width,titleHeight+subHeight+S(18)));
}

static void ContentScroll() {
    auto* window=ImGui::GetCurrentWindow();
    auto& io=ImGui::GetIO();
    if(ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && !ExclusiveDrag) {
        ScrollOwner=window->ID; ScrollStart=ScrollLast=io.MousePos; ScrollDragging=false;
    }
    if(ScrollOwner==window->ID) {
        if(ExclusiveDrag || GImGui->ActiveId==ImGui::GetWindowScrollbarID(window,ImGuiAxis_Y)) {
            ScrollOwner=0; ScrollDragging=false;
        } else if(ImGui::IsMouseDown(0)) {
            if(std::fabs(io.MousePos.y-ScrollStart.y)>S(8)) ScrollDragging=true;
            if(ScrollDragging) {
                ImGui::ClearActiveID();
                const float scroll=window->ScrollTarget.y<FLT_MAX?window->ScrollTarget.y:window->Scroll.y;
                ImGui::SetScrollY(window,Clamp(scroll+ScrollLast.y-io.MousePos.y,0,window->ScrollMax.y));
            }
            ScrollLast=io.MousePos;
        } else { ScrollOwner=0; ScrollDragging=false; }
    }
}
} // namespace StudioUI

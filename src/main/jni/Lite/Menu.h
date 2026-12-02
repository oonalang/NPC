#pragma once
#include "Widgets.h"
#include "ComicDraw.h"
#include "LogoVideo.h"
#include "RestoreGesture.h"
#include "WindowPlacement.h"
#include "StartupView.h"
#include "../System/UI/MemoryTab.h"
#include "../System/UI/Keyboard.h"
#include "../System/Hooks/FrameRate.h"
#include "../System/Hooks/RedWallhack.h"
#include "../Trigger/TriggerRuntime.h"
#include "../Trigger/TriggerDotStyle.h"
#include <cstdint>

namespace lite_ui {

using lite_widgets::Fade;

enum class Tab { Home, Esp, Aim, Trigger, Memory, Skins, Settings };
struct State {
    Tab tab = Tab::Aim;
    int navigation = 0;
    bool compactNavigation = false;
    char search[96]{};
    int section = 0;
    bool minimized = false, music = false, hideRecord = false, handcam = false;
    float zoom = 1.f;
    float resizeZoom = 1.f;
    ImVec2 resizeDisplay{};
    bool sizing = false;
    int skinCategory = 0;
    int accentIndex = 0;
    float visibility = 1.f;
    int visibilityFrame = -1;
    lite_restore::Swipe restore;
    lite_placement::Placement placement;
    char configName[64] = "lite";
};
struct View {
    bool authorized = false, pending = false, ready = false, interactive = true;
    ImTextureID sidebarTexture = nullptr;
    ImVec2 sidebarUv0{0,1},sidebarUv1{1,0};
    lite_startup::Frame startup;
    float preparation = 0.f, fps = 0.f;
    std::uint64_t uptime = 0;
    const char* error = "";
    const char* expiry = "";
    const char* plan = "";
    ImFont* titleFont = nullptr;
    void (*skins)(int) = nullptr;
    void (*music)() = nullptr;
};
struct Actions {
    bool submit = false, paste = false, loadKey = false;
    bool saveConfig = false, loadConfig = false, retryTrigger = false;
};
struct Layout {
    ImVec2 size;
    float scale = 1.f, rail = 300.f, header = 94.f, gap = 0.f;
    float zoom = 1.f, maximumZoom = 1.35f;
    bool narrow = false;
};
struct Route { const char* label; Tab tab; int section; };
inline const Route aimRoutes[]{{"Aimbot",Tab::Aim,0},{"Weapon",Tab::Memory,2},
    {"Movement",Tab::Memory,0},{"Player",Tab::Aim,1}};
inline const Route visualRoutes[]{{"ESP",Tab::Esp,0},{"Display",Tab::Esp,1},{"Extra",Tab::Esp,2}};
inline const Route miscRoutes[]{{"Triggerbot",Tab::Trigger,0},{"Crosshair",Tab::Trigger,1},
    {"Tuning",Tab::Memory,1},{"World",Tab::Memory,3},{"Blueprints",Tab::Skins,0},{"Skins",Tab::Skins,2}};
inline const Route settingsRoutes[]{{"Menu",Tab::Settings,0},{"Configs",Tab::Settings,1},{"FPS",Tab::Settings,2}};
inline const Route aboutRoutes[]{{"Session",Tab::Home,0},{"Music",Tab::Home,1}};
inline const Route* Routes(int navigation,int& count) {
    switch (navigation) {
        case 0: count=4; return aimRoutes;
        case 1: count=3; return visualRoutes;
        case 2: count=6; return miscRoutes;
        case 3: count=3; return settingsRoutes;
        default: count=2; return aboutRoutes;
    }
}
inline void SelectNavigation(State& state,int navigation) {
    state.navigation=ImClamp(navigation,0,4);
    int count=0;
    const Route* routes=Routes(state.navigation,count);
    state.tab=routes[0].tab;
    state.section=routes[0].section;
}
inline const char* const navigationLabels[]{"Aimbot","Visuals","Misc","Settings","About"};

inline Layout Fit(ImVec2 display,float zoom=1.f) {
    Layout layout;
    display.x=std::isfinite(display.x)?ImMax(1.f,display.x):1.f;
    display.y=std::isfinite(display.y)?ImMax(1.f,display.y):1.f;
    layout.narrow = display.x < 620.f;
    const ImVec2 available(ImMax(1.f,display.x-24.f),ImMax(1.f,display.y-24.f));
    if (layout.narrow) {
        layout.size = available;
        layout.scale = ImMin(1.f,available.x/440.f);
    } else {
        layout.scale = ImMin(1.f,ImMin(available.x/1280.f,available.y/720.f));
        layout.size = ImVec2(1280,720)*layout.scale;
    }
    layout.maximumZoom=ImMin(1.35f,ImMax(1.f,ImMin(available.x/layout.size.x,available.y/layout.size.y)));
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.85f,layout.maximumZoom);
    layout.size=layout.size*layout.zoom;
    layout.scale*=layout.zoom;
    layout.rail=(layout.narrow?72.f:300.f)*layout.scale;
    layout.header=(layout.narrow?148.f:94.f)*layout.scale;
    layout.gap=0.f;
    return layout;
}
inline Layout MenuLayout(const State& state,ImVec2 display) {
    auto layout=Fit(display,state.sizing?state.resizeZoom:state.zoom);
    if(state.compactNavigation) layout.rail=72.f*layout.scale;
    return layout;
}
inline char* editBuffer = nullptr;
inline std::size_t editCapacity = 0;
inline bool keyboard = false;
inline int delayEditing = -1;
inline char delayBuffer[8]{};

inline void CloseDelayEdit() {
    if (editBuffer == delayBuffer) {
        keyboard = false;
        editBuffer = nullptr;
        editCapacity = 0;
    }
    delayEditing = -1;
}

inline void ApplyDelayValue(PhantomTrigger::Settings& settings, int field, int value) {
    if (field == 0) {
        settings.delayMinMs = value;
        if (value > settings.delayMaxMs) settings.delayMaxMs = value;
    } else {
        settings.delayMaxMs = value;
        if (settings.delayMinMs > value) settings.delayMinMs = value;
    }
    PhantomTrigger::NormalizeDelay(settings);
}

inline void DelaySlider(const char* label, PhantomTrigger::Settings& settings, int field) {
    if (!lite_widgets::MatchesSearch(label)) return;
    const int current = field == 0 ? settings.delayMinMs : settings.delayMaxMs;
    float value = static_cast<float>(current < 0 ? 0 : current);
    const bool editing = keyboard && delayEditing == field && editBuffer == delayBuffer;
    bool request = false;
    lite_widgets::ConfigureComic();
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    const bool changed = Comic::FancySlider(label, &value, 0.f,
        static_cast<float>(PhantomTrigger::MaxDelayMs), "%.0f ms", &request,
        editing ? delayBuffer : current < 0 ? "Unset" : nullptr, editing);
    ImGui::PopItemWidth();
    if (changed) ApplyDelayValue(settings, field, static_cast<int>(std::lround(value)));
    if (request && !editing) {
        delayEditing = field;
        if (current < 0) delayBuffer[0] = 0;
        else std::snprintf(delayBuffer, sizeof(delayBuffer), "%d", current);
        editBuffer = delayBuffer;
        editCapacity = sizeof(delayBuffer);
        keyboard = true;
    }
}

inline void CommitDelayEdit() {
    auto settings = PhantomTrigger::GetSettings();
    int value = 0;
    bool valid = true;
    for (const char* at = delayBuffer; *at; ++at) {
        if (*at < '0' || *at > '9') { valid = false; break; }
        value = ImMin(PhantomTrigger::MaxDelayMs, value * 10 + (*at - '0'));
    }
    if (delayEditing == 0 && delayBuffer[0] == 0) value = PhantomTrigger::UnsetDelayMin;
    if (valid && (delayBuffer[0] != 0 || delayEditing == 0) &&
        settings.enabled && settings.delayMode == PhantomTrigger::DelayMode::Custom) {
        ApplyDelayValue(settings, delayEditing, value);
        PhantomTrigger::SetSettings(settings);
    }
    CloseDelayEdit();
}

inline void EnableHandcam(State& state) {
    state.handcam = true;
    state.hideRecord = true;
    state.minimized = true;
    keyboard = false;
}

inline void Input(const char* label, char* buffer, std::size_t capacity, ImGuiInputTextFlags flags = 0) {
    ImGui::TextUnformatted(label, ImGui::FindRenderedTextEnd(label));
    ImGui::PushID(label);
    ImGui::SetNextItemWidth(-1);
    Comic::InputText("##value",buffer,capacity,{0,0},flags,"");
    if (ImGui::IsItemHovered() && ImGui::IsMouseReleased(0) &&
        (!custom::touch::Applies() || custom::touch::Tap())) {
        editBuffer = buffer;
        editCapacity = capacity;
        keyboard = true;
    }
    ImGui::PopID();
}

inline void Theme() {
    const auto& comic=Comic::GetTheme();
    lite_colors::Accent=lite_colors::Primary=lite_colors::CbBorderHov=comic.accent;
    lite_colors::AccentHover=Comic::Detail::Mix(comic.accent,comic.cream,.16f);
    lite_colors::AccentDown=lite_colors::AccentDark=comic.accent_dark;
    lite_colors::DropdownGradTop=lite_colors::BindItemBg=comic.accent_soft;
    lite_colors::ButtonHeldTop=lite_colors::ButtonHeldBot=comic.accent_dark;
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 10.f;
    style.ChildRounding = 12.f;
    style.FrameRounding = 8.f;
    style.PopupRounding = 8.f;
    style.WindowBorderSize = 0.f;
    style.ChildBorderSize = style.FrameBorderSize = 1.f;
    style.ScrollbarSize = 8.f;
    style.ScrollbarRounding = 0.f;
    style.GrabRounding = 10.f;
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;
    style.ItemSpacing = {0, 6};
    style.FramePadding = {10, 6};
    style.Colors[ImGuiCol_WindowBg] = ImGui::ColorConvertU32ToFloat4(lite_colors::Bg);
    style.Colors[ImGuiCol_ChildBg] = ImGui::ColorConvertU32ToFloat4(lite_colors::Bg);
    style.Colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(lite_colors::Text);
    style.Colors[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(lite_colors::TextDim);
    style.Colors[ImGuiCol_FrameBg] = ImGui::ColorConvertU32ToFloat4(lite_colors::InputBg);
    style.Colors[ImGuiCol_FrameBgHovered] = ImGui::ColorConvertU32ToFloat4(lite_colors::Card);
    style.Colors[ImGuiCol_FrameBgActive] = ImGui::ColorConvertU32ToFloat4(lite_colors::DropdownGradTop);
    style.Colors[ImGuiCol_Border] = ImGui::ColorConvertU32ToFloat4(lite_colors::CardBorder);
    style.Colors[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(lite_colors::DropdownBg);
    style.Colors[ImGuiCol_Header] = ImGui::ColorConvertU32ToFloat4(lite_colors::BindItemBg);
    style.Colors[ImGuiCol_HeaderHovered] = ImGui::ColorConvertU32ToFloat4(lite_colors::DropdownGradTop);
    style.Colors[ImGuiCol_HeaderActive] = ImGui::ColorConvertU32ToFloat4(lite_colors::AccentDark);
    style.Colors[ImGuiCol_Button] = ImGui::ColorConvertU32ToFloat4(lite_colors::ButtonBgBot);
    style.Colors[ImGuiCol_ButtonHovered] = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
    style.Colors[ImGuiCol_ButtonActive] = ImGui::ColorConvertU32ToFloat4(lite_colors::AccentHover);
    style.Colors[ImGuiCol_PlotHistogram] = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
    style.Colors[ImGuiCol_SliderGrab] = ImGui::ColorConvertU32ToFloat4(lite_colors::Section);
    style.Colors[ImGuiCol_SliderGrabActive] = ImGui::ColorConvertU32ToFloat4(lite_colors::AccentHover);
    style.Colors[ImGuiCol_TextSelectedBg] = ImGui::ColorConvertU32ToFloat4(lite_colors::AccentDark);
    style.Colors[ImGuiCol_CheckMark] = ImGui::ColorConvertU32ToFloat4(lite_colors::Section);
    style.Colors[ImGuiCol_ScrollbarBg]=ImGui::ColorConvertU32ToFloat4(lite_colors::ScrollbarTrack);
    style.Colors[ImGuiCol_ScrollbarGrab]=ImGui::ColorConvertU32ToFloat4(lite_colors::ScrollbarGrab);
    style.Colors[ImGuiCol_ScrollbarGrabHovered]=ImGui::ColorConvertU32ToFloat4(lite_colors::ScrollbarGrabHover);
    style.Colors[ImGuiCol_ScrollbarGrabActive]=ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
    style.Colors[ImGuiCol_ModalWindowDimBg]={0,0,0,0};
    c::accent = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
    c::text::text_active = ImGui::ColorConvertU32ToFloat4(lite_colors::TextBright);
    c::text::text = ImGui::ColorConvertU32ToFloat4(lite_colors::Text);
    c::text::text_hov = ImGui::ColorConvertU32ToFloat4(lite_colors::TextBright);
    c::elements::background = ImGui::ColorConvertU32ToFloat4(lite_colors::InputBg);
    c::elements::background_hovered = ImGui::ColorConvertU32ToFloat4(lite_colors::BindItemBg);
}

template<class Draw>
inline void Panel(const char* label, const char* title, float height, Draw draw) {
    ImGui::TableNextColumn();
    if (lite_widgets::BeginPanel(label, {0, height}, 0, title)) draw();
    lite_widgets::EndPanel();
}

inline void Label(ImDrawList* draw,ImVec2 position,const char* text,float size,ImU32 color) {
    draw->AddText(Comic::Detail::Bold(),size,position,Fade(color),text);
}
inline void CenterLabel(ImDrawList* draw,ImRect rect,const char* text,float size,ImU32 color) {
    auto measured=Comic::Detail::Bold()->CalcTextSizeA(size,FLT_MAX,0,text);
    const float available=ImMax(1.f,rect.GetWidth()-16.f*lite_widgets::scale);
    if(measured.x>available) {
        size*=available/measured.x;
        measured=Comic::Detail::Bold()->CalcTextSizeA(size,FLT_MAX,0,text);
    }
    Label(draw,rect.GetCenter()-measured*.5f,text,size,color);
}
inline void Brand(ImDrawList* draw,ImVec2 origin,float scale,float opacity=1.f) {
    const float size=43.f*scale;
    const auto white=IM_COL32(245,245,245,static_cast<int>(255*opacity));
    const auto accent=IM_COL32(255,153,0,static_cast<int>(255*opacity));
    const auto ink=IM_COL32(5,5,5,static_cast<int>(255*opacity));
    const auto shai=Comic::Detail::Bold()->CalcTextSizeA(size,FLT_MAX,0,"SHAI");
    Label(draw,origin,"SHAI",size,white);
    const ImRect badge(origin+ImVec2(shai.x+3.f*scale,-1.f*scale),
        origin+ImVec2(shai.x+102.f*scale,51.f*scale));
    draw->AddRectFilled(badge.Min,badge.Max,Fade(accent),6.f*scale);
    CenterLabel(draw,badge,"HUB",size,ink);
}
inline void NavIcon(ImDrawList* draw,ImVec2 center,int icon,float scale,ImU32 color) {
    const ImU32 stroke=Fade(color);
    const float r=15.f*scale,line=2.8f*scale;
    if(icon==0) {
        draw->AddCircle(center,r*.78f,stroke,24,line);
        draw->AddLine(center-ImVec2(r*1.2f,0),center+ImVec2(r*1.2f,0),stroke,line);
        draw->AddLine(center-ImVec2(0,r*1.2f),center+ImVec2(0,r*1.2f),stroke,line);
        draw->AddCircleFilled(center,3.f*scale,stroke);
    } else if(icon==1) {
        const ImVec2 points[]{center+ImVec2(-r*1.2f,0),center+ImVec2(-r*.5f,-r*.65f),center+ImVec2(r*.5f,-r*.65f),
            center+ImVec2(r*1.2f,0),center+ImVec2(r*.5f,r*.65f),center+ImVec2(-r*.5f,r*.65f)};
        draw->AddPolyline(points,6,stroke,ImDrawFlags_Closed,line);
        draw->AddCircle(center,r*.35f,stroke,20,line);
    } else if(icon==2) {
        const ImVec2 points[]{center+ImVec2(0,-r),center+ImVec2(r,-r*.5f),center+ImVec2(r,r*.5f),
            center+ImVec2(0,r),center+ImVec2(-r,r*.5f),center+ImVec2(-r,-r*.5f)};
        draw->AddPolyline(points,6,stroke,ImDrawFlags_Closed,line);
        draw->AddLine(center+ImVec2(-r,-r*.5f),center,stroke,line);
        draw->AddLine(center+ImVec2(r,-r*.5f),center,stroke,line);
        draw->AddLine(center,center+ImVec2(0,r),stroke,line);
    } else if(icon==3) {
        for(int index=0;index<3;++index) {
            const float y=center.y+(index-1)*10.f*scale;
            draw->AddLine({center.x-r,y},{center.x+r,y},stroke,line);
            draw->AddCircleFilled({center.x+(index==1?-7.f:6.f)*scale,y},4.f*scale,stroke);
        }
    } else {
        draw->AddCircle(center,r,stroke,28,line);
        draw->AddCircleFilled(center-ImVec2(0,7.f)*scale,1.8f*scale,stroke);
        draw->AddLine(center-ImVec2(0,1.f)*scale,center+ImVec2(0,8.f)*scale,stroke,line);
    }
}
inline ImRect NavigationRect(ImVec2 origin,float width,int index,float scale) {
    return {origin+ImVec2(0,index*82.f*scale),origin+ImVec2(width,(index*82.f+68.f)*scale)};
}
inline void Rail(State& state,const View&) {
    const float scale=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const bool collapsed=width<150.f*scale;
    auto* draw=ImGui::GetWindowDrawList();
    for(int index=0;index<5;++index) {
        const ImRect rect=NavigationRect(origin,width,index,scale);
        ImGui::SetCursorScreenPos(rect.Min);
        ImGui::PushID(index);
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##navigation",rect.GetSize()));
        if(pressed) { SelectNavigation(state,index);keyboard=false; }
        const bool selected=state.navigation==index;
        const bool hovered=ImGui::IsItemHovered();
        if(selected || hovered) draw->AddRectFilled(rect.Min,rect.Max,
            Fade(selected?lite_colors::Accent:IM_COL32(20,20,20,255)),11.f*scale);
        const auto color=selected?IM_COL32(8,8,8,255):lite_colors::TextBright;
        NavIcon(draw,{rect.Min.x+(collapsed?width*.5f:42.f*scale),rect.GetCenter().y},index,scale,color);
        if(!collapsed) Label(draw,{rect.Min.x+86.f*scale,rect.GetCenter().y-13.f*scale},navigationLabels[index],25.f*scale,color);
        if(collapsed && hovered) ImGui::SetTooltip("%s",navigationLabels[index]);
        ImGui::PopID();
    }
}
inline float Header(State& state,const Layout& layout) {
    const float scale=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    int count=0;
    const auto* routes=Routes(state.navigation,count);
    auto* draw=ImGui::GetWindowDrawList();
    const float gap=8.f*scale;
    const int columns=layout.narrow?ImMin(count,2):count;
    const int rows=(count+columns-1)/columns;
    const float pitch=(width+gap)/columns;
    for(int index=0;index<count;++index) {
        const int column=index%columns,row=index/columns;
        const ImVec2 offset(column*pitch,row*66.f*scale);
        const ImRect rect(origin+offset,origin+offset+ImVec2(pitch-gap,58.f*scale));
        ImGui::SetCursorScreenPos(rect.Min);
        ImGui::PushID(index);
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##section",rect.GetSize()));
        if(pressed) {state.tab=routes[index].tab;state.section=routes[index].section;keyboard=false;}
        const bool active=state.tab==routes[index].tab && state.section==routes[index].section;
        draw->AddRectFilled(rect.Min,rect.Max,Fade(active?lite_colors::Accent:IM_COL32(19,19,19,255)),11.f*scale);
        const float textSize=count>4?18.f:23.f;
        CenterLabel(draw,rect,routes[index].label,textSize*scale,active?IM_COL32(5,5,5,255):lite_colors::TextBright);
        ImGui::PopID();
    }
    return (rows*66.f+10.f)*scale;
}
inline bool HeaderControl(const char* id,ImRect rect) {
    ImGui::SetCursorScreenPos(rect.Min);
    return lite_widgets::Tap(ImGui::InvisibleButton(id,rect.GetSize()));
}
inline void FloatingHeader(State& state,const View&,const Layout& layout,Actions& actions) {
    auto* draw=ImGui::GetWindowDrawList();
    const ImVec2 pos=ImGui::GetWindowPos();
    const float scale=layout.scale;
    const ImVec2 size=ImGui::GetWindowSize();
    draw->AddRectFilled(pos,pos+size,Fade(IM_COL32(8,8,8,255)));
    draw->AddLine(pos+ImVec2(0,size.y-1),pos+size-ImVec2(0,1),Fade(IM_COL32(30,30,30,255)),scale);
    const ImRect hamburger(pos+ImVec2(17,23)*scale,pos+ImVec2(73,72)*scale);
    if(HeaderControl("##toggle_navigation",hamburger)) state.compactNavigation=!state.compactNavigation;
    for(int y=-1;y<=1;++y) draw->AddLine(hamburger.GetCenter()+ImVec2(-14,y*9.f)*scale,
        hamburger.GetCenter()+ImVec2(14,y*9.f)*scale,Fade(lite_colors::TextBright),3.f*scale);
    Brand(draw,pos+ImVec2(layout.narrow?88.f:107.f,21)*scale,(layout.narrow?.76f:1.f)*scale);
    const float controlsY=layout.narrow?24.f*scale:22.f*scale;
    const float controlsSize=50.f*scale;
    const ImRect close(pos+ImVec2(size.x-62.f*scale,controlsY),pos+ImVec2(size.x-12.f*scale,controlsY+controlsSize));
    if(HeaderControl("##hide_lite",close)) {state.minimized=true;keyboard=false;}
    const auto closeCenter=close.GetCenter();
    draw->AddLine(closeCenter-ImVec2(11,11)*scale,closeCenter+ImVec2(11,11)*scale,Fade(lite_colors::TextBright),3.f*scale);
    draw->AddLine(closeCenter+ImVec2(-11,11)*scale,closeCenter+ImVec2(11,-11)*scale,Fade(lite_colors::TextBright),3.f*scale);
    ImRect settings=close;settings.Translate(ImVec2(-76.f*scale,0));
    if(HeaderControl("##open_settings",settings)) {SelectNavigation(state,3);keyboard=false;}
        const auto gearCenter=settings.GetCenter();
        const auto color=Fade(lite_colors::TextBright);
        draw->AddCircle(gearCenter,11.f*scale,color,24,7.f*scale);
        for(int tooth=0;tooth<8;++tooth) {
            const float angle=tooth*IM_PI*.25f;
            const ImVec2 direction(std::cos(angle),std::sin(angle));
            draw->AddLine(gearCenter+direction*12.f*scale,gearCenter+direction*17.f*scale,color,6.f*scale);
        }
    ImRect save=settings;save.Translate(ImVec2(-76.f*scale,0));
    const bool showSave=!layout.narrow;
    if(showSave && HeaderControl("##save_config",save)) actions.saveConfig=true;
    const auto center=save.GetCenter();
    if(showSave) {
        const auto orange=Fade(lite_colors::Accent);
        draw->AddLine(center+ImVec2(0,8)*scale,center-ImVec2(0,12)*scale,orange,3.f*scale);
        draw->AddLine(center-ImVec2(0,12)*scale,center+ImVec2(-8,-4)*scale,orange,3.f*scale);
        draw->AddLine(center-ImVec2(0,12)*scale,center+ImVec2(8,-4)*scale,orange,3.f*scale);
        draw->AddLine(center+ImVec2(-13,10)*scale,center+ImVec2(-13,16)*scale,orange,3.f*scale);
        draw->AddLine(center+ImVec2(-13,16)*scale,center+ImVec2(13,16)*scale,orange,3.f*scale);
        draw->AddLine(center+ImVec2(13,16)*scale,center+ImVec2(13,10)*scale,orange,3.f*scale);
    }
    const float searchLeft=layout.narrow?20.f*scale:ImMax(410.f*scale,size.x*.51f);
    const float searchRight=layout.narrow?size.x-20.f*scale:save.Min.x-30.f*scale;
    const float searchTop=(layout.narrow?92.f:20.f)*scale;
    if(searchRight>searchLeft+40.f*scale) {
        const ImRect box(pos+ImVec2(searchLeft,searchTop),pos+ImVec2(searchRight,searchTop+52.f*scale));
        draw->AddRectFilled(box.Min,box.Max,Fade(IM_COL32(17,17,17,255)),12.f*scale);
        draw->AddRect(box.Min,box.Max,Fade(IM_COL32(54,54,54,255)),12.f*scale,0,1.2f*scale);
        ImGui::SetCursorScreenPos(box.Min);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(18,12)*scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,12.f*scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.f);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
        ImGui::SetNextItemWidth(searchRight-searchLeft-44.f*scale);
        ImGui::InputTextWithHint("##search_features","Search features...",state.search,sizeof(state.search));
        if(ImGui::IsItemHovered() && ImGui::IsMouseReleased(0) && (!custom::touch::Applies() || custom::touch::Tap())) {
            editBuffer=state.search;editCapacity=sizeof(state.search);keyboard=true;
        }
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);
        const ImVec2 magnifier(box.Max.x-28.f*scale,box.GetCenter().y-2.f*scale);
        draw->AddCircle(magnifier,8.f*scale,Fade(lite_colors::TextDim),20,2.5f*scale);
        draw->AddLine(magnifier+ImVec2(6,6)*scale,magnifier+ImVec2(13,13)*scale,Fade(lite_colors::TextDim),2.5f*scale);
    }
}

inline void StatusPanel(const View& view) {
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "%.0f FPS", view.fps);
    lite_widgets::InfoRow("Framerate", buffer, lite_colors::TextBright);
    std::snprintf(buffer, sizeof(buffer), "%02llu:%02llu:%02llu",
        static_cast<unsigned long long>(view.uptime / 3600),
        static_cast<unsigned long long>(view.uptime / 60 % 60),
        static_cast<unsigned long long>(view.uptime % 60));
    lite_widgets::InfoRow("Uptime", buffer, lite_colors::TextBright);
    lite_widgets::InfoRow("Plan", view.plan && *view.plan ? view.plan : "Free", lite_colors::Accent);
    lite_widgets::InfoRow("Expires", view.expiry && *view.expiry ? view.expiry : "No active license",
        lite_colors::Text);
}

inline void Combo(const char* label, int& value, const char* const* items, int count) {
    ImGui::PushID(label);
    value = ImClamp(value, 0, count - 1);
    if(lite_widgets::MatchesSearch(label)) custom::Combo(label, &value, items, count);
    ImGui::PopID();
}

inline void EspColors(const char* label, float* line, float* box, float* name, float* health, float* distance, float* skeleton) {
    if (!line) return;
    const auto normalize = [](float value) { return ImClamp(value <= 1.f ? value : value / 255.f,0.f,1.f); };
    float color[]{normalize(line[0]), normalize(line[1]), normalize(line[2])};
    if (ImGui::ColorEdit3(label, color, ImGuiColorEditFlags_NoInputs)) {
        float* targets[]{line,box,name,health,distance,skeleton};
        for (auto* target : targets) if (target) {
            for (int channel = 0; channel < 3; ++channel) target[channel] = color[channel]*255.f;
            target[3] = 255.f;
        }
    }
}

inline void PreparePlacement(State& state,const View& view) {
    const auto& io=ImGui::GetIO();
    const auto limits=Fit(io.DisplaySize);
    state.zoom=ImClamp(std::isfinite(state.zoom)?state.zoom:1.f,.85f,limits.maximumZoom);
    if(state.sizing && (!view.ready || !view.interactive || state.minimized || state.tab!=Tab::Settings ||
        (!io.MouseDown[0] && !io.MouseReleased[0]) ||
        state.resizeDisplay.x!=io.DisplaySize.x || state.resizeDisplay.y!=io.DisplaySize.y)) state.sizing=false;
    const auto layout=MenuLayout(state,io.DisplaySize);
    const auto pos=state.placement.Position(io.DisplaySize,layout.size);
    const ImRect header(pos+ImVec2(80,8)*layout.scale,
        pos+ImVec2(ImMin(390.f*layout.scale,layout.size.x-240.f*layout.scale),82.f*layout.scale));
    state.placement.Update(ImGui::GetFrameCount(),view.ready && view.interactive && !state.minimized && !state.restore.Captures(),
        io.DisplaySize,layout.size,header,io.MousePos,io.MouseClicked[0],io.MouseDown[0],ImMax(7.f,7.f*layout.scale));
    if(state.placement.Tracking()) custom::CancelTouchScroll();
}

inline Actions Draw(State& state, const View& view, char* key, std::size_t capacity) {
    Actions actions;
    lite_widgets::SetSearch("");
    if (!view.ready) sakuga::ClearEffects();
    Theme();
    PreparePlacement(state,view);
    const auto layout = MenuLayout(state,ImGui::GetIO().DisplaySize);
    lite_widgets::scale = layout.scale;
    sakuga::scale = layout.scale;
    sakuga::opacity = ImClamp(view.startup.reveal, 0.f, 1.f);
    c::scale = lite_widgets::scale;
    Comic::GetTheme().scale=layout.scale;
    Comic::GetTheme().animate=!view.startup.reducedMotion;
    Comic::GetTheme().comic_font=view.titleFont;
    const auto& pointer=ImGui::GetIO();
    const auto restore=lite_restore::Fit(pointer.DisplaySize,layout.scale);
    if(state.restore.Update(view.ready && view.interactive && state.minimized,restore,pointer.MousePos,
        pointer.MouseClicked[0],pointer.MouseDown[0],pointer.MouseReleased[0])) {
        state.minimized=false;keyboard=false;ImGui::ClearActiveID();
    }
    if(state.visibilityFrame<0) state.visibility=state.minimized?0.f:1.f;
    state.visibilityFrame=ImGui::GetFrameCount();
    if(!Comic::GetTheme().animate || state.handcam) state.visibility=state.minimized?0.f:1.f;
    else state.visibility=ImClamp(state.visibility+(state.minimized?-1.f:1.f)*ImGui::GetIO().DeltaTime/.18f,0.f,1.f);
    if (view.ready && state.minimized && state.visibility<=0.f) {
        ImGui::SetNextWindowPos(restore.hit.Min,ImGuiCond_Always);
        ImGui::SetNextWindowSize(restore.hit.GetSize(),ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0,0});
        ImGui::Begin("##lite_restore", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove);
        ImGui::SetWindowFontScale(1.f);
        if (!state.handcam) {
            const unsigned alpha=static_cast<unsigned>(160.f+95.f*state.restore.Progress());
            ImGui::GetWindowDrawList()->AddRectFilled(restore.line.Min,restore.line.Max,
                IM_COL32(255,255,255,alpha),restore.line.GetHeight()*.5f);
        }
        ImGui::End();
        ImGui::PopStyleVar();
        return actions;
    }

    if (!view.ready) {
        const auto display = ImGui::GetIO().DisplaySize;
        const bool error = view.error && *view.error;
        const ImVec2 size(ImMin(view.authorized?360.f:440.f,display.x-24.f),
            ImMin(view.authorized?300.f:(error?374.f:330.f),display.y-24.f));
        const float alpha = view.authorized && view.startup.active && !view.startup.reducedMotion ?
            lite_startup::Ease(float(view.startup.elapsed/lite_startup::introFadeSeconds))*(1.f-lite_startup::Ease((view.startup.finish-.88f)/.12f)) : 1.f;
        ImGui::SetNextWindowPos(display*.5f, ImGuiCond_Always, {.5f,.5f});
        ImGui::SetNextWindowSize(size, ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {24,22});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*alpha);
        ImGui::Begin("SHAI##login", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground);
        ImGui::SetWindowFontScale(1.f);
        lite_widgets::scale = 1.f;
        lite_widgets::ConfigureComic();
        lite_startup::Card(view.startup.reducedMotion,!view.authorized);
        if (view.authorized) lite_startup::Loading(view.titleFont,view.preparation,view.startup);
        else {
            lite_startup::Header(view.titleFont,view.pending);
            ImGui::SetCursorPos({24,118});
            ImGui::BeginDisabled(view.pending);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{12,10});
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,2.f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.6f);
            Input("Access key",key,capacity);
            ImGui::PopStyleVar(3);
            ImGui::SetCursorPos({24,184});
            const float half = (ImGui::GetContentRegionAvail().x-8.f)*.5f;
            actions.paste = lite_startup::Secondary("Paste key",{half,28});
            ImGui::SameLine(0,8);
            actions.loadKey = lite_startup::Secondary("Load saved",{half,28});
            ImGui::EndDisabled();
            ImGui::SetCursorPos({24,226});
            ImGui::PushItemFlag(ImGuiItemFlags_Disabled,view.pending);
            actions.submit = lite_startup::Primary("Authenticate",view.pending,view.startup.reducedMotion,
                {ImGui::GetContentRegionAvail().x,38});
            ImGui::PopItemFlag();
            if (error) {
                ImGui::SetCursorPos({24,284});
                ImGui::BeginChild("##login_error",{size.x-48,ImMax(20.f,size.y-296)},false,
                    ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);
                ImGui::TextWrapped("%s",view.error);
                ImGui::EndChild();
            }
        }
        ImGui::End();
        ImGui::PopStyleVar(2);
    } else {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled,!view.interactive || state.restore.Captures() || state.minimized || state.visibility<1.f);
        const auto menuPos=state.placement.Position(ImGui::GetIO().DisplaySize,layout.size);
        const float scale=layout.scale;
        const float bodyHeight=ImMax(1.f,layout.size.y-layout.header-layout.gap);
        const ImGuiWindowFlags islandFlags=(state.minimized || state.visibility<1.f?ImGuiWindowFlags_NoMouseInputs:0) | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::SetNextWindowPos(menuPos,ImGuiCond_Always);
        ImGui::SetNextWindowSize({layout.size.x,layout.header},ImGuiCond_Always);
        ImGui::Begin("SHAI##header",nullptr,islandFlags);
        lite_widgets::SetFontScale();
        FloatingHeader(state,view,layout,actions);
        ImGui::End();
        const ImVec2 railPos=menuPos+ImVec2(0,layout.header+layout.gap);
        ImGui::SetNextWindowPos(railPos,ImGuiCond_Always);
        ImGui::SetNextWindowSize({layout.rail,bodyHeight},ImGuiCond_Always);
        ImGui::Begin("SHAI##sidebar",nullptr,islandFlags);
        lite_widgets::SetFontScale();
        auto* railDraw=ImGui::GetWindowDrawList();
        railDraw->AddRectFilled(railPos,railPos+ImVec2(layout.rail,bodyHeight),Fade(IM_COL32(8,8,8,255)));
        railDraw->AddLine(railPos+ImVec2(layout.rail-1.f,0),railPos+ImVec2(layout.rail-1.f,bodyHeight),Fade(IM_COL32(31,31,31,255)),scale);
        const ImVec2 railInset=railPos+ImVec2(15,36)*scale;
        ImGui::SetCursorScreenPos(railInset);
        ImGui::BeginChild("##navigation",{layout.rail-30.f*scale,ImMax(1.f,bodyHeight-144.f*scale)},false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);
        lite_widgets::SetFontScale();
        Rail(state,view);
        ImGui::EndChild();
        if(layout.rail>150.f*scale) {
            const ImVec2 footer=railPos+ImVec2(48.f*scale,bodyHeight-90.f*scale);
            const auto crown=Fade(IM_COL32(105,105,105,255));
            railDraw->AddRectFilled(footer+ImVec2(4,23)*scale,footer+ImVec2(26,33)*scale,crown);
            railDraw->AddTriangleFilled(footer+ImVec2(0,13)*scale,footer+ImVec2(4,27)*scale,footer+ImVec2(13,27)*scale,crown);
            railDraw->AddTriangleFilled(footer+ImVec2(15,6)*scale,footer+ImVec2(7,27)*scale,footer+ImVec2(23,27)*scale,crown);
            railDraw->AddTriangleFilled(footer+ImVec2(30,13)*scale,footer+ImVec2(17,27)*scale,footer+ImVec2(26,27)*scale,crown);
            Brand(railDraw,footer+ImVec2(42,0)*scale,.64f*scale,.42f);
            CenterLabel(railDraw,{footer+ImVec2(0,45)*scale,footer+ImVec2(218,66)*scale},"P R E M I U M",9.f*scale,IM_COL32(110,110,110,255));
        }
        ImGui::End();
        const ImVec2 contentPos=railPos+ImVec2(layout.rail+layout.gap,0);
        const ImVec2 contentSize(layout.size.x-layout.rail-layout.gap,bodyHeight);
        ImGui::SetNextWindowPos(contentPos,ImGuiCond_Always);
        ImGui::SetNextWindowSize(contentSize,ImGuiCond_Always);
        ImGui::Begin("SHAI##menu",nullptr,islandFlags);
        lite_widgets::SetFontScale();
        auto* mainDraw=ImGui::GetWindowDrawList();
        mainDraw->AddRectFilled(contentPos,contentPos+contentSize,Fade(IM_COL32(7,7,7,255)));
        ImGui::SetCursorScreenPos(contentPos+ImVec2(18,24)*scale);
        const float sectionHeight=Header(state,layout);
        ImGui::SetCursorScreenPos(contentPos+ImVec2(18.f*scale,24.f*scale+sectionHeight));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::BeginChild("##content",{contentSize.x-36.f*scale,ImMax(1.f,contentSize.y-46.f*scale-sectionHeight)},false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
        lite_widgets::SetFontScale();
        const float cardHeight=ImMax(1.f,ImGui::GetContentRegionAvail().y);
        const float topHeight=cardHeight;
        const auto fit=[&](float){return topHeight;};
        const int columns=1;
        lite_widgets::SetSearch(state.search);
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls",ImGuiTableColumnFlags_WidthStretch,1.8f);
            switch (state.tab) {
                case Tab::Home:
                    if(state.section==0) Panel("session", "Session", fit(320), [&] {
                        StatusPanel(view);
                        ImGui::Spacing();
                        ImGui::TextWrapped("SHAIHUB");
                    });
                    else Panel("music", "Music", fit(320), [&] {
                        lite_widgets::Checkbox("Music player",&state.music);
                        if (state.music && view.music) view.music();
                        else ImGui::TextWrapped("Enable to browse local or Cloud songs.");
                    });
                    break;
                case Tab::Esp:
                    if (state.section == 0) Panel("players", "ESP", fit(430), [&] {
                        lite_widgets::Checkbox("ESP Line",&Config.ESPMenu.isPlayerLine);
                        lite_widgets::Checkbox("ESP Box",&Config.ESPMenu.Box);
                        lite_widgets::Checkbox("ESP Skeleton",&Config.ESPMenu.Skeleton);
                        lite_widgets::Checkbox("ESP Health",&Config.ESPMenu.Health);
                        lite_widgets::Checkbox("ESP Name",&Config.ESPMenu.Name);
                        lite_widgets::Checkbox("ESP Distance",&Config.ESPMenu.Distance);
                        lite_widgets::Checkbox("ESP Count",&Config.ESPMenu.Count);
                        lite_widgets::Checkbox("360 Alert",&Config.ESPMenu.Alert);
                        lite_widgets::Checkbox("Throwable Alert",&Config.ESPMenu.GrenadeWarn);
                        lite_widgets::Checkbox("BRClass",&Config.ESPMenu.BRClass);
                        lite_widgets::Checkbox("Show AimLine",&Config.ESPMenu.Aimline);
                    });
                    else if (state.section == 1) Panel("display options", "Display", fit(410), [&] {
                        static const char* boxTypes[]{"Fill","Outline","Corner","3D"};
                        static const char* positions[]{"Top","Center","Bottom"};
                        static const char* healthPositions[]{"Top","Side"};
                        static const char* styles[]{"None","3D sphere","Player signal"};
                        int box=static_cast<int>(Config.ESPMenu.BoxType), line=static_cast<int>(Config.ESPMenu.Target);
                        int health=static_cast<int>(Config.ESPMenu.HealthPosition), style=static_cast<int>(Config.ESPMenu.EspStyle);
                        Combo("Box type",box,boxTypes,4); Combo("Line position",line,positions,3);
                        Combo("Health position",health,healthPositions,2); Combo("ESP style",style,styles,3);
                        Config.ESPMenu.BoxType=static_cast<EspBoxType>(box);
                        Config.ESPMenu.Target=static_cast<LineTarget>(line);
                        Config.ESPMenu.HealthPosition=static_cast<EspHealthPosition>(health);
                        Config.ESPMenu.EspStyle=static_cast<EspStyleTarget>(style);
                        EspColors("Player color",Config.sColorsESPPLAYER.LinePLAYER,Config.sColorsESPPLAYER.BoxPLAYER,
                            Config.sColorsESPPLAYER.NamePLAYER,Config.sColorsESPPLAYER.HealthPLAYER,Config.sColorsESPPLAYER.DistancePLAYER,Config.sColorsESPPLAYER.SkeletonPLAYER);
                        EspColors("Bot color",Config.sColorsESPBOT.LineBOT,Config.sColorsESPBOT.BoxBOT,
                            Config.sColorsESPBOT.NameBOT,Config.sColorsESPBOT.HealthBOT,Config.sColorsESPBOT.DistanceBOT,Config.sColorsESPBOT.SkeletonBOT);
                    });
                    else Panel("extras", "Extra", fit(240), [&] {
                        lite_widgets::Checkbox("Yellow Wallhack",&Config.ExtraMenu.WallHack);
                        lite_widgets::Checkbox("Red Wallhack",&Config.ExtraMenu.RedWallhack);
                        if (Config.ExtraMenu.RedWallhack) {
                            lite_widgets::SliderFloat("Red range",&Config.ExtraMenu.RedWallhackRange,5.f,200.f,"%.0f");
                            if (red_wallhack::status.load() != red_wallhack::Status::Ready)
                                ImGui::TextDisabled("%s", red_wallhack::StatusText());
                        }
                    });
                    break;
                case Tab::Aim:
                    if (state.section == 0) Panel("aimbot", "Aimbot", fit(300), [&] {
                        static const char* methods[]{"Distance","Crosshair"};
                        static const char* bones[]{"Head","Chest","Body"};
                        int method=static_cast<int>(Config.Aim.By),bone=static_cast<int>(Config.Aim.Target);
                        lite_widgets::Checkbox("Enable Aimbot",&Config.Aim.Aimbot360);
                        Combo("Aim Type",method,methods,2);
                        lite_widgets::SliderFloat("Aim FOV",&Config.Aim.Cross,0,100,"%.0f");
                        lite_widgets::SliderFloat("Aim Assist Size",&Config.Aim.AimAssistSize,0,100,"%.0f");
                        Combo("Aim Bone",bone,bones,3);
                        Config.Aim.By=static_cast<EAim>(method);
                        Config.Aim.Target=static_cast<EAimTarget>(bone);
                        lite_widgets::Checkbox("Bullet Track",&Config.Aim.AimSilent);
                        lite_widgets::Checkbox("Show FOV",&Config.ESPMenu.ShowFov);
                    });
                    else Panel("combat options", "Combat", fit(300), [&] {
                        static const char* triggers[]{"None","Shooting","Scoping"};
                        static const char* targets[]{"Head","Chest","Body"};
                        static const char* by[]{"Distance","Crosshair"};
                        int trigger=static_cast<int>(Config.Aim.Trigger), target=static_cast<int>(Config.Aim.Target), method=static_cast<int>(Config.Aim.By);
                        Combo("Trigger",trigger,triggers,3); Combo("Target",target,targets,3); Combo("Target by",method,by,2);
                        Config.Aim.Trigger=static_cast<EAimTrigger>(trigger); Config.Aim.Target=static_cast<EAimTarget>(target); Config.Aim.By=static_cast<EAim>(method);
                        lite_widgets::SliderFloat("FOV Size",&Config.Aim.Cross,0,100,"%.0f");
                    });
                    break;
                case Tab::Trigger:
                    if (state.section == 0) Panel("triggerbot", "Triggerbot", fit(210), [&] {
                        auto settings=PhantomTrigger::GetSettings();
                        const bool changed=lite_widgets::Checkbox("Triggerbot",&settings.enabled);
                        static const char* modes[]{"Both","ADS Only"};
                        int mode=settings.mode==PhantomTrigger::Mode::ADSOnly?1:0;
                        Combo("Mode",mode,modes,2); settings.mode=mode?PhantomTrigger::Mode::ADSOnly:PhantomTrigger::Mode::Both;
                        if (settings.enabled) {
                            static const char* delays[]{"Randomized Delay","Custom Delay"};
                            int delayMode = settings.delayMode == PhantomTrigger::DelayMode::Randomized ? 0 : 1;
                            Combo("Delay",delayMode,delays,2);
                            settings.delayMode = delayMode == 0 ? PhantomTrigger::DelayMode::Randomized : PhantomTrigger::DelayMode::Custom;
                            if (settings.delayMode == PhantomTrigger::DelayMode::Custom) {
                                DelaySlider("Min Delay",settings,0);
                                DelaySlider("Max Delay",settings,1);
                                ImGui::TextWrapped("Clear Min for a fixed Max delay. Tap a value to type.");
                            } else {
                                ImGui::TextDisabled("%d-%d ms", PhantomTrigger::RandomDelayMinMs, PhantomTrigger::RandomDelayMaxMs);
                            }
                        }
                        PhantomTrigger::SetSettings(settings);
                        actions.retryTrigger=changed&&settings.enabled;
                    });
                    else Panel("crosshair", "Crosshair", fit(330), [&] {
                        auto settings=PhantomTrigger::GetSettings();
                        lite_widgets::Checkbox("Dot Crosshair",&settings.showDot); PhantomTrigger::SetSettings(settings);
                        auto& dot=TriggerDotStyle::appearance;
                        lite_widgets::SliderFloat("Dot Size",&dot.radius,1,12,"%.1f");
                        lite_widgets::SliderFloat("Outline Size",&dot.outline,0,5,"%.1f");
                        lite_widgets::SliderFloat("Dot Opacity",&dot.opacity,.1f,1,"%.2f");
                        ImGui::ColorEdit3("Dot Color",dot.color,ImGuiColorEditFlags_NoInputs);
                        TriggerDotStyle::Normalize(dot);
                    });
                    break;
                case Tab::Memory:
                    if (state.section == 0) Panel("movement", "Movement", fit(430), [] { memory_tab::Movement(); });
                    else if (state.section == 1) Panel("movement tuning", "Tuning", fit(330), [] { memory_tab::MovementTuning(); });
                    else if (state.section == 2) Panel("weapon", "Weapon", fit(430), [] { memory_tab::WeaponControl(); memory_tab::WeaponHandling(); });
                    else Panel("world", "World", fit(330), [] { memory_tab::Protection(); memory_tab::Camera(); });
                    break;
                case Tab::Skins:
                    if (state.section == 0) Panel("blueprints", "Blueprints", fit(330), [] { memory_tab::Blueprints(); });
                    else if (state.section==1) Panel("category", "Category", fit(220), [&] {
                        static const char* categories[]{"Character","Watch","Deadbox","Plane","Weapon","Camo","Snowboard"};
                        Combo("Skin category",state.skinCategory,categories,7);
                    });
                    else Panel("skin library", "Skin library", cardHeight, [&] {
                        static const char* categories[]{"Character","Watch","Deadbox","Plane","Weapon","Camo","Snowboard"};
                        Combo("Skin category",state.skinCategory,categories,7);
                        if(view.skins) view.skins(state.skinCategory);
                    });
                    break;
                case Tab::Settings:
                    if (state.section == 0) Panel("menu", "Menu", fit(340), [&] {
                        lite_widgets::SliderFloat("Menu size",&state.zoom,.85f,layout.maximumZoom,"%.2fx");
                        if(lite_widgets::MatchesSearch("Menu size") && ImGui::IsItemActive() && ImGui::GetIO().MouseDown[0] && !state.sizing) {
                            state.resizeZoom=layout.zoom;state.resizeDisplay=ImGui::GetIO().DisplaySize;state.sizing=true;
                        }
                        if(!ImGui::GetIO().MouseDown[0]) state.sizing=false;
                        if (lite_widgets::Checkbox("Handcam Mode",&state.handcam) && state.handcam)
                            EnableHandcam(state);
                        ImGui::TextUnformatted("Accent color");
                        for(int index=0;index<5;++index) {
                            ImGui::PushID(index);
                            if(Comic::AccentSwatch(Comic::GetTheme().swatches[index],state.accentIndex==index)) state.accentIndex=index;
                            ImGui::PopID();
                            if(index<4) ImGui::SameLine(0,0);
                        }
                        lite_widgets::Checkbox("Hide Record",&state.hideRecord);
                        lite_widgets::Checkbox("Clear Display",&Config.ExtraMenu.ClearDisplay);
                        lite_widgets::Checkbox("Reset Guest",&Config.ExtraMenu.ResetGuest);
                        ImGui::Dummy({0,6.f*layout.scale});
                        if (lite_widgets::Button("Hide menu",{0,0})) state.minimized=true;
                        ImGui::TextWrapped("Swipe up from the bottom to restore.");
                    });
                    else if (state.section == 1) Panel("configs", "Configs", fit(320), [&] {
                        Input("Configuration name",state.configName,sizeof(state.configName));
                        ImGui::Dummy({0,6.f*layout.scale});
                        actions.saveConfig=lite_widgets::Button("Save configuration",{0,0}) || actions.saveConfig;
                        ImGui::Dummy({0,6.f*layout.scale});
                        actions.loadConfig=lite_widgets::Button("Load configuration",{0,0});
                        if (view.error&&*view.error) ImGui::TextWrapped("%s",view.error);
                    });
                    else Panel("frame rate", "Frame rate", fit(320), [] {
                        Config.Aim.FpsLevel1 = frame_rate::Fps(Config.Aim.FpsLevel1,60);
                        Config.Aim.FpsLevelUltra1 = frame_rate::Fps(Config.Aim.FpsLevelUltra1,240,60);
                        lite_widgets::Checkbox("Custom FPS",&Config.Aim.FpsLevel);
                        if(Config.Aim.FpsLevel) lite_widgets::SliderFloat("FPS",&Config.Aim.FpsLevel1,30,360,"%.0f");
                        lite_widgets::Checkbox("Ultra FPS override",&Config.Aim.FpsLevelUltra);
                        if(Config.Aim.FpsLevelUltra) lite_widgets::SliderFloat("Ultra FPS",&Config.Aim.FpsLevelUltra1,60,360,"%.0f");
                        frame_rate::Publish(frame_rate::Configured(Config.Aim.FpsLevel,Config.Aim.FpsLevel1,Config.Aim.FpsLevelUltra,Config.Aim.FpsLevelUltra1));
                    });
                    break;
            }
            ImGui::EndTable();
        }
        lite_widgets::SetSearch("");
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();
        if (view.startup.reveal < 1.f || state.visibility<1.f) for (auto* window : GImGui->Windows) {
            if (!window->Active) continue;
            const char* root=window->RootWindow->Name;
            if(std::strcmp(root,"SHAI##menu") && std::strcmp(root,"SHAI##header") && std::strcmp(root,"SHAI##sidebar")) continue;
            if(state.visibility<1.f) for(auto& command:window->DrawList->CmdBuffer)
                command.ClipRect.w=ImMin(command.ClipRect.w,window->RootWindow->Pos.y+window->RootWindow->Size.y*Comic::Detail::Ease(state.visibility));
            for (auto& vertex : window->DrawList->VtxBuffer) {
                const unsigned alpha = static_cast<unsigned>((vertex.col>>24)*view.startup.reveal*state.visibility);
                vertex.col = (vertex.col&0x00ffffffu)|(alpha<<24);
            }
        }
    }
    lite_widgets::SetSearch("");
    if (delayEditing >= 0) {
        const auto settings = PhantomTrigger::GetSettings();
        if (!keyboard || editBuffer != delayBuffer || !view.ready || !view.interactive ||
            state.minimized || state.tab != Tab::Trigger || state.section != 0 ||
            !settings.enabled || settings.delayMode != PhantomTrigger::DelayMode::Custom) {
            CloseDelayEdit();
        } else {
#if defined(ETHNIR_LITE) && ETHNIR_LITE
            lite_keyboard::Render("##lite_keyboard",delayBuffer,sizeof(delayBuffer),&keyboard,true);
#else
            RenderVirtualKeyboard("##lite_keyboard",delayBuffer,sizeof(delayBuffer),&keyboard);
#endif
            if (!keyboard) CommitDelayEdit();
        }
    }
    if (keyboard && editBuffer && delayEditing < 0)
        RenderVirtualKeyboard("##lite_keyboard",editBuffer,editCapacity,&keyboard);
    return actions;
}

inline bool EspEnabled() {
    const auto& value=Config.ESPMenu;
    return value.isPlayerLine||value.Box||value.Skeleton||value.Health||value.Name||value.Distance||value.Count||
        value.Alert||value.BRClass||value.Aimline||value.ShowFov||value.Armor||value.GrenadeWarn||value.Vehicle||value.Crosshair||
        value.EspStyle!=EspStyleTarget::EspStyleNone;
}
}

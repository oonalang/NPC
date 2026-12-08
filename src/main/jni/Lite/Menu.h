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
#include "../System/Hooks/LauncherTracking.h"
#include "../System/Hooks/RedWallhack.h"
#include "../Trigger/TriggerRuntime.h"
#include "../Trigger/TriggerDotStyle.h"
#include "../Trigger/TriggerOverlay.h"
#include <cstdint>

namespace lite_ui {

using lite_widgets::Fade;

enum class Tab { Home, Esp, Aim, Trigger, Memory, Skins, Settings };
struct State {
    Tab tab = Tab::Home;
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
    float scale = 1.f, rail = 82.f, header = 70.f, gap = 14.f;
    float zoom = 1.f, maximumZoom = 1.35f;
    bool narrow = false;
};
struct Page { const char* title; const char* subtitle; };
inline const Page pages[]{
    {"Home","Session, licence and music"},
    {"Players","What you see through walls and on screen"},
    {"Aimbot","Aim assistance and targeting"},
    {"Trigger","Automatic fire on target"},
    {"Memory","Movement, weapon and world control"},
    {"Skins","Blueprints and skin categories"},
    {"Settings","Configuration and interface"},
};
inline const char* const sectionsHome[]{"Music"};
inline const char* const sectionsEsp[]{"ESP","Display","Extra"};
inline const char* const sectionsAim[]{"Aimbot","Combat"};
inline const char* const sectionsTrigger[]{"Triggerbot","Crosshair"};
inline const char* const sectionsMemory[]{"Movement","Tuning","Weapon","World"};
inline const char* const sectionsSkins[]{"Blueprints","Category","SKIN"};
inline const char* const sectionsSettings[]{"Menu","Configs","FPS"};
inline const char* const* Sections(Tab tab,int& count) {
    switch(tab) {
        case Tab::Home: count=1; return sectionsHome;
        case Tab::Esp: count=3; return sectionsEsp;
        case Tab::Aim: count=2; return sectionsAim;
        case Tab::Trigger: count=2; return sectionsTrigger;
        case Tab::Memory: count=4; return sectionsMemory;
        case Tab::Skins: count=3; return sectionsSkins;
        default: count=3; return sectionsSettings;
    }
}
inline const char* const icons[]{"\xef\x80\x95","\xef\x94\x80","\xef\x81\x9b","\xef\x83\xa7",
    "\xef\x80\x93","\xef\x87\xbc","\xef\x81\xbb"};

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
        layout.scale = ImMin(1.f,ImMin(available.x/1000.f,available.y/560.f));
        layout.size = ImVec2(1000,560)*layout.scale;
    }
    layout.maximumZoom=ImMin(1.35f,ImMax(1.f,ImMin(available.x/layout.size.x,available.y/layout.size.y)));
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.85f,layout.maximumZoom);
    layout.size=layout.size*layout.zoom;
    layout.scale*=layout.zoom;
    layout.rail=82.f*layout.scale;
    layout.header=70.f*layout.scale;
    layout.gap=14.f*layout.scale;
    return layout;
}
inline Layout MenuLayout(const State& state,ImVec2 display) {
    return Fit(display,state.sizing?state.resizeZoom:state.zoom);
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
    style.WindowRounding = 0.f;
    style.ChildRounding = 0.f;
    style.FrameRounding = 2.f;
    style.PopupRounding = 2.f;
    style.WindowBorderSize = 0.f;
    style.ChildBorderSize = style.FrameBorderSize = 1.f;
    style.ScrollbarSize = 8.f;
    style.ScrollbarRounding = 0.f;
    style.GrabRounding = 0.f;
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

inline void Rail(State& state, const View&) {
    const float scale=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    auto* draw=ImGui::GetWindowDrawList();
    for (int index=0;index<7;++index) {
        const auto tab=static_cast<Tab>(index);
        ImGui::SetCursorScreenPos(origin+ImVec2(0,index*56.f*scale));
        ImGui::PushID(index);
        const auto id=ImGui::GetID("##navigation");
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##navigation",{width,52.f*scale}));
        const bool held=ImGui::IsItemActive();
        if (pressed) { state.tab=tab;state.section=0;keyboard=false; }
        const bool selected=state.tab==tab;
        const float shift=held?scale:0.f;
        if (pressed) Comic::Detail::ImpactStart(id);
        const ImRect rect=Comic::Detail::PressPose(
            ImRect(origin+ImVec2(1,index*56.f*scale+3.f*scale+shift),
            origin+ImVec2(width-1,index*56.f*scale+51.f*scale+shift)),id,held);
        const ImU32 target=selected?lite_colors::Accent:lite_colors::Card;
        const auto fill=Comic::Detail::AnimateColor(id,100,target);
        Comic::Detail::Slanted(draw,rect,Comic::Detail::Darken(fill,held?.24f:0.f));
        if(selected) {
            draw->AddLine(rect.Min+ImVec2(7,8)*scale,rect.Min+ImVec2(17,8)*scale,Fade(lite_colors::Section),2.f*scale);
            draw->AddLine(rect.Min+ImVec2(7,8)*scale,rect.Min+ImVec2(5,18)*scale,Fade(lite_colors::Section),2.f*scale);
            draw->AddLine(rect.Max-ImVec2(7,8)*scale,rect.Max-ImVec2(17,8)*scale,Fade(lite_colors::Section),2.f*scale);
        }
        const float size=22.f*scale;
        const auto measured=ImGui::GetFont()->CalcTextSizeA(size,FLT_MAX,0,icons[index]);
        draw->AddText(ImGui::GetFont(),size,rect.GetCenter()-measured*.5f,
            Fade(selected?lite_colors::Section:lite_colors::TextDim),icons[index]);
        Comic::Detail::Impact(draw,rect,id);
        Comic::Detail::Focus(draw,rect,id);
        if(ImGui::IsItemHovered() && ImGui::GetIO().MouseSource!=ImGuiMouseSource_TouchScreen)
            ImGui::SetTooltip("%s",pages[index].title);
        ImGui::PopID();
    }
}

inline float Header(State& state, const Layout&) {
    const float scale=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    int count=0;
    const char* const* labels=Sections(state.tab,count);
    state.section=ImClamp(state.section,0,count-1);
    auto* draw=ImGui::GetWindowDrawList();
    const float pitch=ImMin(150.f*scale,(width-8.f*scale)/count);
    for(int index=0;index<count;++index) {
        const auto lo=origin+ImVec2(index*pitch,5.f*scale);
        ImGui::SetCursorScreenPos(lo);
        ImGui::PushID(index);
        const auto id=ImGui::GetID("##section");
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##section",{pitch-4.f*scale,40.f*scale}));
        if(pressed){state.section=index;keyboard=false;}
        const bool active=state.section==index;
        const bool held=ImGui::IsItemActive();
        if (pressed) Comic::Detail::ImpactStart(id);
        ImRect rect=Comic::Detail::PressPose(ImRect(lo+ImVec2(0,held?scale:0),
            lo+ImVec2(pitch-4.f*scale,40.f*scale+(held?scale:0))),id,held);
        lite_comic::TabPlate(draw,rect,active,ImGui::IsItemHovered(),held,scale);
        rect.Expand(ImVec2(-11.f*scale,-3.f*scale));
        if(active)lite_comic::OutlinedTitle(draw,rect,labels[index],26,lite_colors::Section,scale);
        else lite_comic::HeaderTitle(draw,rect,labels[index],26,lite_colors::Ink);
        Comic::Detail::Impact(draw,rect,id);
        Comic::Detail::Focus(draw,rect,id);
        ImGui::PopID();
    }
    return 64.f*scale;
}

inline void FloatingHeader(State& state,const View&,const Layout& layout) {
    auto* draw=ImGui::GetWindowDrawList();
    const ImVec2 pos=ImGui::GetWindowPos();
    const float scale=layout.scale;
    const ImRect outer(pos,pos+ImGui::GetWindowSize());
    draw->PushClipRect(outer.Min+ImVec2(1,1),outer.Max-ImVec2(1,1),true);
    lite_comic::Frame(draw,outer,lite_colors::Ink,scale);
    ImRect inner=outer;inner.Expand(-10.f*scale);
    draw->PushClipRect(inner.Min,inner.Max,true);
    const float width=outer.GetWidth();
    const float brandWidth=ImMin(320.f*scale,width*.46f);
    const ImRect brand(inner.Min,{inner.Min.x+brandWidth,inner.Max.y});
    const float controls=65.f*scale;
    draw->AddRectFilled(inner.Min,inner.Max,Fade(lite_colors::Accent));
    const float imageLeft=brand.Max.x-8.f*scale,imageRight=inner.Max.x-controls;
    if(imageRight-imageLeft>24.f*scale){
        const float eyeWidth=ImMin(imageRight-imageLeft,inner.GetHeight()*5.15f),center=(imageLeft+imageRight)*.5f;
        const ImRect eye({center-eyeWidth*.5f,inner.Min.y},{center+eyeWidth*.5f,inner.Max.y});
        const ImRect left({imageLeft,inner.Min.y},{eye.Min.x,inner.Max.y});
        const ImRect right({eye.Max.x,inner.Min.y},{imageRight,inner.Max.y});
        if(left.GetWidth()>0){
            draw->AddTriangleFilled(left.Min,left.Max,{left.Max.x,left.Min.y},Fade(lite_colors::Section));
            lite_comic::HeaderHalftone(draw,left,scale,lite_colors::Ink);
        }
        if(right.GetWidth()>0){
            draw->AddTriangleFilled(right.Min,{right.Max.x,right.Min.y},right.Max,Fade(lite_colors::Section));
            lite_comic::HeaderHalftone(draw,right,scale,lite_colors::Ink,true);
        }
        comic_assets::DrawEye(draw,eye);
        lite_comic::Slash(draw,{imageLeft,inner.Max.y},{eye.Min.x+24.f*scale,inner.Min.y},18.f*scale,lite_colors::Ink);
        lite_comic::Slash(draw,{imageRight,inner.Min.y},{eye.Max.x-27.f*scale,inner.Max.y},17.f*scale,lite_colors::Ink);
        lite_comic::Slash(draw,{imageRight-7.f*scale,inner.Min.y},{eye.Max.x-50.f*scale,inner.Max.y},5.f*scale,lite_colors::Ink);
    }
    lite_comic::HeaderHalftone(draw,{brand.Min,{brand.Min.x+brandWidth*.38f,brand.Max.y}},scale,lite_colors::Ink,true);
    lite_comic::Slash(draw,{brand.Min.x+4.f*scale,brand.Max.y-5.f*scale},{brand.Max.x-4.f*scale,brand.Min.y+2.f*scale},13.f*scale,lite_colors::Ink);
    lite_comic::Slash(draw,{brand.Min.x+10.f*scale,brand.Max.y-2.f*scale},{brand.Max.x-15.f*scale,brand.Min.y+5.f*scale},3.f*scale,lite_colors::Section);
    const ImRect logo(brand.Min+ImVec2(4,0)*scale,{brand.Min.x+brandWidth*.62f,brand.Max.y});
    lite_comic::BrushBrand(draw,logo,scale);
    const ImRect name({logo.Max.x+1.f*scale,brand.Min.y+11.f*scale},{brand.Max.x-10.f*scale,brand.Max.y-10.f*scale});
    if(name.GetWidth()>18.f*scale&&name.GetHeight()>5.f*scale){
        Comic::Detail::HeaderSlanted(draw,name,lite_colors::Ink);
        ImRect label=name;label.Expand(ImVec2(-5.f*scale,0));lite_comic::HeaderTitle(draw,label,"SHAICOM",20,lite_colors::Accent);
    }
    lite_comic::Slash(draw,inner.Max-ImVec2(4,1)*scale,{inner.Max.x-controls+5.f*scale,inner.Min.y+1.f*scale},11.f*scale,lite_colors::Ink);
    draw->PopClipRect();
    const ImRect minimize({inner.Max.x-45.f*scale,inner.Min.y+6.f*scale},inner.Max-ImVec2(6,6)*scale);
    ImGui::SetCursorScreenPos(minimize.Min);
    const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##hide_lite",minimize.GetSize()));
    Comic::Detail::Frame(draw,minimize,lite_colors::Section);
    draw->AddLine(minimize.GetCenter()-ImVec2(7,0)*scale,minimize.GetCenter()+ImVec2(7,0)*scale,
        Fade(lite_colors::Ink),3.f*scale);
    draw->PopClipRect();
    if(pressed){state.minimized=true;keyboard=false;}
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
    custom::Combo(label, &value, items, count);
    ImGui::PopID();
}

inline void CrosshairControls() {
    auto settings=PhantomTrigger::GetSettings();
    if(lite_widgets::Checkbox("Crosshair",&settings.showDot)) PhantomTrigger::SetSettings(settings);
    if(!settings.showDot) return;
    auto& style=TriggerDotStyle::appearance;
    TriggerDotStyle::Normalize(style);
    static const char* shapes[]{"Dot","Cross","Circle","Circle + Cross","T-shape"};
    int selected=static_cast<int>(style.shape);
    Combo("Crosshair style",selected,shapes,5);
    style.shape=static_cast<TriggerDotStyle::Shape>(selected);
    lite_widgets::SliderFloat("Size",&style.radius,1,style.shape==TriggerDotStyle::Shape::Dot?12.f:32.f,"%.1f px");
    if(style.shape!=TriggerDotStyle::Shape::Dot) {
        if(style.shape!=TriggerDotStyle::Shape::Circle) lite_widgets::SliderFloat("Gap",&style.gap,0,24,"%.1f px");
        lite_widgets::SliderFloat("Thickness",&style.thickness,1,8,"%.1f px");
        lite_widgets::Checkbox("Center dot",&style.centerDot);
        if(style.centerDot) lite_widgets::SliderFloat("Center dot size",&style.centerDotRadius,1,8,"%.1f px");
    }
    ImGui::ColorEdit3("Color",style.color,ImGuiColorEditFlags_NoInputs);
    lite_widgets::SliderFloat("Outline",&style.outline,0,5,"%.1f px");
    if(style.outline>0) ImGui::ColorEdit3("Outline color",style.outlineColor,ImGuiColorEditFlags_NoInputs);
    float opacity=style.opacity*100;
    if(lite_widgets::SliderFloat("Opacity",&opacity,10,100,"%.0f%%")) style.opacity=opacity*.01f;
    lite_widgets::SliderFloat("Horizontal offset",&style.offsetX,-100,100,"%.0f px");
    lite_widgets::SliderFloat("Vertical offset",&style.offsetY,-100,100,"%.0f px");
    if(lite_widgets::Button("Recenter",{0,0})) style.offsetX=style.offsetY=0;
    if(lite_widgets::Button("Reset crosshair",{0,0})) style={};
    TriggerDotStyle::Normalize(style);
    ImGui::Spacing();ImGui::TextUnformatted("Preview");
    const auto position=ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x,144.f);
    ImGui::Dummy(size);
    if(ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        draw->AddRectFilled(position,position+size,ImGui::GetColorU32(IM_COL32(22,24,30,220)),6.f);
        draw->PushClipRect(position,position+size,true);
        const auto center=position+size*.5f;
        draw->AddLine({center.x,position.y+8},{center.x,position.y+size.y-8},ImGui::GetColorU32(IM_COL32(130,138,153,35)));
        draw->AddLine({position.x+8,center.y},{position.x+size.x-8,center.y},ImGui::GetColorU32(IM_COL32(130,138,153,35)));
        PhantomTrigger::DrawCrosshairShape(draw,center,style);
        draw->PopClipRect();
    }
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
    const ImRect header(pos+ImVec2(12,8)*layout.scale,
        pos+ImVec2(layout.size.x-64.f*layout.scale,layout.header-8.f*layout.scale));
    state.placement.Update(ImGui::GetFrameCount(),view.ready && view.interactive && !state.minimized && !state.restore.Captures(),
        io.DisplaySize,layout.size,header,io.MousePos,io.MouseClicked[0],io.MouseDown[0],ImMax(7.f,7.f*layout.scale));
    if(state.placement.Tracking()) custom::CancelTouchScroll();
}

inline Actions Draw(State& state, const View& view, char* key, std::size_t capacity) {
    Actions actions;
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
        FloatingHeader(state,view,layout);
        ImGui::End();
        const ImVec2 railPos=menuPos+ImVec2(0,layout.header+layout.gap);
        ImGui::SetNextWindowPos(railPos,ImGuiCond_Always);
        ImGui::SetNextWindowSize({layout.rail,bodyHeight},ImGuiCond_Always);
        ImGui::Begin("SHAI##sidebar",nullptr,islandFlags);
        lite_widgets::SetFontScale();
        auto* railDraw=ImGui::GetWindowDrawList();
        lite_comic::Frame(railDraw,{railPos,railPos+ImVec2(layout.rail,bodyHeight)},lite_colors::Ink,scale);
        lite_comic::Fragments(railDraw,{railPos+ImVec2(10,10)*scale,railPos+ImVec2(layout.rail,bodyHeight)-ImVec2(12,12)*scale},scale*.5f);
        const ImVec2 railInset=railPos+ImVec2(11,27)*scale;
        ImGui::SetCursorScreenPos(railInset);
        ImGui::BeginChild("##navigation",{layout.rail-24.f*scale,bodyHeight-50.f*scale},false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);
        lite_widgets::SetFontScale();
        Rail(state,view);
        ImGui::EndChild();
        ImGui::End();
        const ImVec2 contentPos=railPos+ImVec2(layout.rail+layout.gap,0);
        const ImVec2 contentSize(layout.size.x-layout.rail-layout.gap,bodyHeight);
        ImGui::SetNextWindowPos(contentPos,ImGuiCond_Always);
        ImGui::SetNextWindowSize(contentSize,ImGuiCond_Always);
        ImGui::Begin("SHAI##menu",nullptr,islandFlags);
        lite_widgets::SetFontScale();
        auto* mainDraw=ImGui::GetWindowDrawList();
        lite_comic::Frame(mainDraw,{contentPos,contentPos+contentSize},lite_colors::Bg,scale);
        lite_comic::ShellDecoration(mainDraw,{contentPos,contentPos+contentSize},scale);
        ImGui::SetCursorScreenPos(contentPos+ImVec2(18,9)*scale);
        Header(state,layout);
        ImGui::SetCursorScreenPos(contentPos+ImVec2(15,73)*scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::BeginChild("##content",{contentSize.x-32.f*scale,contentSize.y-91.f*scale},false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
        lite_widgets::SetFontScale();
        const float cardHeight=ImMax(1.f,ImGui::GetContentRegionAvail().y);
        const bool skins=state.tab==Tab::Skins;
        const bool skinLibrary=skins && state.section==2;
        const float topHeight=cardHeight;
        const auto fit=[&](float){return topHeight;};
        const float sideHeight=layout.narrow?160.f*scale:topHeight;
        const float cardGap=12.f*scale;
        const int columns=layout.narrow || skinLibrary?1:2;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls",ImGuiTableColumnFlags_WidthStretch,1.8f);
            if(columns>1) ImGui::TableSetupColumn("Session",ImGuiTableColumnFlags_WidthStretch,1.f);
            switch (state.tab) {
                case Tab::Home:
                    Panel("music", "Music", fit(320), [&] {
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
                        lite_widgets::Checkbox("Aimbot 360",&Config.Aim.Aimbot360);
                        lite_widgets::Checkbox("Bullet Track",&Config.Aim.AimSilent);
                        lite_widgets::Checkbox("Auto Track",&Config.Aim.LauncherTracking);
                        if(ImGui::IsItemHovered() && launcher_tracking::status.load()!=launcher_tracking::Status::Ready)
                            ImGui::SetTooltip("%s",launcher_tracking::StatusText());
                        if(Config.Aim.LauncherTracking) {
                            static const char* tracks[]{"Players","Vehicles","Players and vehicles"};
                            Config.Aim.LauncherTargets=launcher_tracking::NormalizeTargetIndex(Config.Aim.LauncherTargets);
                            Combo("Auto Track targets",Config.Aim.LauncherTargets,tracks,3);
                            Config.Aim.LauncherFov=launcher_tracking::NormalizeFov(Config.Aim.LauncherFov);
                            lite_widgets::SliderFloat("Auto Track FOV",&Config.Aim.LauncherFov,0,launcher_tracking::maximumFov,"%.0f px");
                        }
                        lite_widgets::SliderFloat("Aim Assist Size",&Config.Aim.AimAssistSize,0,100,"%.0f");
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
                    else Panel("crosshair", "Crosshair", fit(330), [] { CrosshairControls(); });
                    break;
                case Tab::Memory:
                    if (state.section == 0) Panel("movement", "Movement", fit(430), [] { memory_tab::Movement(); });
                    else if (state.section == 1) Panel("movement tuning", "Tuning", fit(330), [] { memory_tab::MovementTuning(); });
                    else if (state.section == 2) Panel("weapon", "Weapon", fit(430), [] { memory_tab::WeaponControl(); memory_tab::WeaponHandling(); });
                    else Panel("world", "World", fit(330), [] { memory_tab::Protection(); memory_tab::Camera(); memory_tab::CodPoints(); });
                    break;
                case Tab::Skins:
                    if (state.section == 0) Panel("blueprints", "Blueprints", fit(330), [] { memory_tab::Blueprints(); });
                    else if (state.section==1) Panel("category", "Category", fit(220), [&] {
                        static const char* categories[]{"Character","Watch","Deadbox","Plane","Weapon","Camo","Snowboard"};
                        Combo("Skin category",state.skinCategory,categories,7);
                    });
                    else Panel("skin library", "Skin library", cardHeight, [&] {
                        if(view.skins) view.skins(state.skinCategory);
                    });
                    break;
                case Tab::Settings:
                    if (state.section == 0) Panel("menu", "Menu", fit(340), [&] {
                        lite_widgets::SliderFloat("Menu size",&state.zoom,.85f,layout.maximumZoom,"%.2fx");
                        if(ImGui::IsItemActive() && ImGui::GetIO().MouseDown[0] && !state.sizing) {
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
                        actions.saveConfig=lite_widgets::Button("Save configuration",{0,0});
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
            if (!skinLibrary && columns > 1) {
                ImGui::TableNextColumn();
                ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(cardGap, 0));
                if (lite_widgets::BeginPanel("status", {0, sideHeight}, 0, "Session")) StatusPanel(view);
                lite_widgets::EndPanel();
            } else if(!skinLibrary) Panel("status", "Session", sideHeight, [&] { StatusPanel(view); });
            ImGui::EndTable();
        }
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
    sakuga::Draw(ImGui::GetForegroundDrawList());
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

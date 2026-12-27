#pragma once
#include "Widgets.h"
#include "UltimaCanvas.h"
#include "Horizon.h"
#include "RestoreGesture.h"
#include "WindowPlacement.h"
#include "StartupView.h"
#include "../System/UI/MemoryTab.h"
#include "../System/UI/Keyboard.h"
#include "../System/Audio/SpotifyWindow.h"
#include "ProfileVisual.h"
#include "../System/Hooks/CurrencyDisplay.h"
#include "../System/Hooks/FrameRate.h"
#include "../System/Hooks/RedWallhack.h"
#include "../Trigger/TriggerRuntime.h"
#include "../Trigger/TriggerDotStyle.h"
#include "../Trigger/TriggerOverlay.h"
#include <cstdint>
#include <cstdio>

namespace lite_ui {

using lite_widgets::Fade;


enum class Tab { Home, Esp, Aim, Trigger, Memory, Skins, Settings };
struct State {
    Tab tab = Tab::Home;
    int section = 0;
    bool minimized = false, music = false, hideRecord = false, handcam = false;
    bool menuEffects = false;
    bool artwork = true;
    float zoom = 1.f;
    float resizeZoom = 1.f;
    ImVec2 resizeDisplay{};
    bool sizing = false;
    int skinCategory = 0;
    int accentIndex = 0;
    float visibility = 1.f;
    int visibilityFrame = -1;
    lite_ultima::PageMotion pageMotion;
    lite_ultima::SwitchMotion switchMotion;
    lite_ultima::Impact impact;
    lite_restore::Swipe restore;
    lite_placement::Placement placement;
    char configName[64] = "lite";
    bool configAutoload=false;
};
struct View {
    bool authorized = false, pending = false, ready = false, interactive = true;
    bool equippableCamos = false;
    ImTextureID sidebarTexture = nullptr;
    ImVec2 sidebarUv0{0,1},sidebarUv1{1,0};
    lite_startup::Frame startup;
    float preparation = 0.f, fps = 0.f;
    std::uint64_t uptime = 0;
    const char* error = "";
    const std::vector<std::string>* configs=nullptr;
    const char* profileStatus = "";
    const char* inviteStatus = "";
    const char* copyStatus = "";
    const char* expiry = "";
    const char* plan = "";
    ImFont* titleFont = nullptr;
    void (*skins)(int) = nullptr;
    void (*music)() = nullptr;
};
struct Actions {
    bool submit = false, paste = false, loadKey = false;
    bool saveConfig = false, loadConfig = false, retryTrigger = false;
    bool saveStartup = false;
    bool camosChanged = false, camosValue = false;
};
struct Layout {
    ImVec2 size;
    float scale = 1.f;
    float header = 56.f;
    float zoom = 1.f, maximumZoom = 1.35f;
    bool narrow = false;
};
struct Page {
    const char* title;
    const char* heading;
    ultima_icons::Icon icon;
};
inline constexpr Page pages[]{
    {"Quick", "QUICK", ultima_icons::Icon::Home},
    {"Players", "PLAYERS", ultima_icons::Icon::Eye},
    {"Aimbot", "AIMBOT", ultima_icons::Icon::Focus},
    {"Trigger", "TRIGGER", ultima_icons::Icon::Bolt},
    {"Memory", "MEMORY", ultima_icons::Icon::Chip},
    {"Skins", "SKINS", ultima_icons::Icon::Layers},
    {"Settings", "SETTINGS", ultima_icons::Icon::Sliders},
};
static_assert(IM_ARRAYSIZE(pages) == lite_ultima::kNavigationSlots);
inline const char* const sectionsHome[]{"Quick","Music","Session"};
inline const char* const sectionsEsp[]{"ESP","Display","Extra"};
inline const char* const sectionsAim[]{"Aimbot","Combat"};
inline const char* const sectionsTrigger[]{"Triggerbot","Crosshair"};
inline const char* const sectionsMemory[]{"Movement","Tuning","Weapon","World"};
inline const char* const sectionsSkins[]{"Blueprints","Category","SKIN"};
inline const char* const sectionsSettings[]{"Menu","Configs","FPS"};
inline const char* const* Sections(Tab tab,int& count) {
    switch(tab) {
        case Tab::Home: count=3; return sectionsHome;
        case Tab::Esp: count=3; return sectionsEsp;
        case Tab::Aim: count=2; return sectionsAim;
        case Tab::Trigger: count=2; return sectionsTrigger;
        case Tab::Memory: count=4; return sectionsMemory;
        case Tab::Skins: count=3; return sectionsSkins;
        default: count=3; return sectionsSettings;
    }
}
inline Layout Fit(ImVec2 display,float zoom=1.f) {
    Layout layout;
    display.x=std::isfinite(display.x)?ImMax(1.f,display.x):1.f;
    display.y=std::isfinite(display.y)?ImMax(1.f,display.y):1.f;
    layout.narrow = display.x < 620.f;
    const ImVec2 available(ImMax(1.f,display.x-24.f),ImMax(1.f,display.y-24.f));
    layout.scale=ImMin(available.x/896.f,available.y/600.f);
    layout.maximumZoom=1.2f;
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.85f,layout.maximumZoom);
    layout.scale*=layout.zoom/1.2f;
    layout.size=ImVec2(896,600)*layout.scale;
    layout.header = 75.f * layout.scale;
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
    const bool changed = lite_widgets::SliderFloat(label, &value, 0.f,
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
    lite_widgets::InputText("##value",buffer,capacity,{0,0},flags,"");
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
    style.ScrollbarSize = 6.f;
    style.ScrollbarRounding = 3.f;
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

inline shai_lite::Canvas HorizonCanvas(const lite_ultima::Canvas& canvas) {
    return {ImGui::GetWindowDrawList(),shai_lite::artwork,ImGui::GetFont(),ImGui::GetFont(),
        canvas.bounds.Min,canvas.scale};
}
inline float DrawNavigation(State& state,const lite_ultima::Canvas& canvas,bool) {
    auto c=HorizonCanvas(canvas);
    c.origin.y+=140.f*c.s;
    const auto accent=lite_colors::Accent;
    c.dot(448,320,66,accent);
    if(state.artwork && c.art.ready) c.sprite(0,234,896,226,0,0,896,226,IM_COL32_WHITE);
    else { c.box(0,355,896,105,shai_lite::dock,16);c.dot(448,374,65,shai_lite::dock); }
    const int active=static_cast<int>(state.tab);
    c.dot(448,366,40,active==0?accent:shai_lite::tile);
    c.logo(448,366,45,active==0?shai_lite::ink:shai_lite::paper);
    c.label(448,430,"Quick",21,active==0?accent:shai_lite::paper,.5f);
    const auto select=[&](int index) {
        if(index==static_cast<int>(state.tab))return;
        state.tab=static_cast<Tab>(index);state.section=0;keyboard=false;
        CloseDelayEdit();
    };
    if(c.tap(100,378,254,140,206))select(0);
    constexpr float centers[]={0,65,189,313,583,707,831};
    for(int index=1;index<7;++index) {
        float x=centers[index];const bool on=active==index;
        c.icon(index,x,389,35,on?accent:shai_lite::paper);
        c.label(x,428,pages[index].title,21,on?accent:shai_lite::paper,.5f);
        if(on)c.box(x-25,354,50,4,accent,2);
        if(c.tap(100+index,x-62,355,124,105))select(index);
    }
    return 1.f;
}
inline void DrawHeader(State& state,const lite_ultima::Canvas& canvas) {
    auto c=HorizonCanvas(canvas);
    c.logo(48,38,33,lite_colors::Accent);
    c.label(77,40,shai_lite::name,21);
    c.label(527,40,pages[static_cast<int>(state.tab)].title,32,shai_lite::paper,.5f);
    c.box(834,38,26,3,shai_lite::muted,1.5f);
    if(c.tap(202,800,0,96,75)){state.minimized=true;keyboard=false;}
    c.box(24,75,848,1,shai_lite::rule);
}
inline void DrawSections(State& state,const lite_ultima::Canvas& canvas,float) {
    int count=0;
    const auto labels=Sections(state.tab,count);
    state.section=ImClamp(state.section,0,count-1);
    if(count<=1)return;
    auto c=HorizonCanvas(canvas);
    const float width=848.f/count;
    for(int index=0;index<count;++index) {
        float x=24.f+index*width;
        if(c.tap(210+index,x,80,width,44)){state.section=index;keyboard=false;CloseDelayEdit();}
        c.label(x+width*.5f,102,labels[index],18,
            index==state.section?lite_colors::Accent:shai_lite::muted,.5f);
        if(index==state.section)c.box(x+16,123,width-32,3,lite_colors::Accent,1.5f);
    }
}
inline void QuickAccess(State& state,const View&) {
    const float s=lite_widgets::scale;
    const float gap=12.f*s;
    const float width=ImMax(1.f,(ImGui::GetContentRegionAvail().x-gap)*.5f);
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const auto accent=lite_colors::Accent;
    const auto tile=[&](int id,int col,int row,const char* label,const char* value,int icon) {
        const ImVec2 pos=origin+ImVec2(col*(width+gap),row*92.f*s);
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(id);
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##quick",{width,80.f*s}));
        auto* draw=ImGui::GetWindowDrawList();
        draw->AddRectFilled(pos,pos+ImVec2(width,80.f*s),shai_lite::tile,12.f*s);
        auto c=ultima_icons::Ink(draw);
        c.icon(icon,pos.x+29.f*s,pos.y+40.f*s,30.f*s,accent);
        draw->AddText(ImGui::GetFont(),17.f*s,pos+ImVec2(57,14)*s,shai_lite::muted,label);
        draw->AddText(ImGui::GetFont(),23.f*s,pos+ImVec2(57,39)*s,shai_lite::paper,value);
        ImGui::PopID();return pressed;
    };
    char size[16];std::snprintf(size,sizeof(size),"%.0f%%",state.zoom*100.f);
    if(tile(0,0,0,"Menu size",size,7)){state.tab=Tab::Settings;state.section=0;}
    if(tile(1,1,0,"Accent","Choose color",8)){state.tab=Tab::Settings;state.section=0;}
    if(tile(2,0,1,"Configurations",state.configName,9)){state.tab=Tab::Settings;state.section=1;}
    if(tile(3,1,1,"Artwork",state.artwork?"On":"Off",5))state.artwork=!state.artwork;
    ImGui::SetCursorScreenPos(origin+ImVec2(0,184.f*s));
    ImGui::Dummy({1,1});
}
inline void SessionDetails(const View& view) {
    ImGui::Text("Plan  %s",view.plan && *view.plan?view.plan:"Free");
    ImGui::TextWrapped("Expires  %s",view.expiry && *view.expiry?view.expiry:"No active license");
    ImGui::Text("Frame rate  %.0f FPS",view.fps);
    ImGui::Text("Session  %llu min",static_cast<unsigned long long>(view.uptime/60));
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
    const int tab=static_cast<int>(state.tab);
    if(tab<0 || tab>=IM_ARRAYSIZE(pages)) {
        state.tab=Tab::Home;state.section=0;
        keyboard=false;CloseDelayEdit();
    }
    const auto camoToggle=[&] {
        bool enabled=view.equippableCamos;
        if(lite_widgets::Checkbox("Equippable Camos",&enabled)) {
            actions.camosChanged=true;actions.camosValue=enabled;
        }
    };
    spotify_window::Observe(state.music);
    PreparePlacement(state,view);
    const auto layout = MenuLayout(state,ImGui::GetIO().DisplaySize);
    lite_widgets::scale = layout.scale;
    c::scale = lite_widgets::scale;
    Comic::GetTheme().scale=layout.scale;
    Comic::GetTheme().animate=false;
    Comic::GetTheme().comic_font=view.titleFont;
    const auto& pointer=ImGui::GetIO();
    const auto restore=lite_restore::Fit(pointer.DisplaySize,layout.scale);
    if(state.restore.Update(view.ready && view.interactive && state.minimized,restore,pointer.MousePos,
        pointer.MouseClicked[0],pointer.MouseDown[0],pointer.MouseReleased[0])) {
        state.minimized=false;keyboard=false;ImGui::ClearActiveID();
    }
    state.visibility=state.minimized?0.f:1.f;
    state.menuEffects=false;
    state.pageMotion={};state.switchMotion={};state.impact={};
#if defined(ETHNIR_LITE) && ETHNIR_LITE
    lite_keyboard::effectsEnabled=false;
#endif
    if (view.ready && state.minimized && state.visibility<=0.f) {
        ImGui::SetNextWindowPos(restore.hit.Min,ImGuiCond_Always);
        ImGui::SetNextWindowSize(restore.hit.GetSize(),ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0,0});
        ImGui::Begin("##lite_restore", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove);
        ImGui::SetWindowFontScale(1.f);
        if (!state.handcam) {
            const auto center=restore.hit.GetCenter();
            auto c=ultima_icons::Ink(ImGui::GetWindowDrawList());
            c.dot(center.x,center.y,20.f,shai_lite::tile);
            c.logo(center.x,center.y,28.f,lite_colors::Accent);
            ImGui::SetCursorScreenPos(restore.hit.Min);
            if(lite_widgets::Tap(ImGui::InvisibleButton("##restore_horizon",restore.hit.GetSize()))) {
                state.minimized=false;keyboard=false;
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();
        return actions;
    }

    Comic::SetAccent(Comic::GetTheme().swatches[ImClamp(state.accentIndex,0,4)]);
    Theme();
    if (!view.ready) {
        const auto display = ImGui::GetIO().DisplaySize;
        const bool error = view.error && *view.error;
        const ImVec2 size(ImMin(view.authorized?360.f:440.f,display.x-24.f),
            ImMin(view.authorized?300.f:(error?374.f:330.f),display.y-24.f));
        const float alpha=1.f;
        ImGui::SetNextWindowPos(display*.5f, ImGuiCond_Always, {.5f,.5f});
        ImGui::SetNextWindowSize(size, ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {24,22});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*alpha);
        ImGui::Begin("SHAI##login", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground);
        ImGui::SetWindowFontScale(1.f);
        lite_widgets::scale = 1.f;
        lite_widgets::ConfigureComic();
        lite_startup::Card();
        if (view.authorized) lite_startup::Loading(view.preparation,view.startup);
        else {
            lite_startup::Header(view.pending);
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
            actions.submit = lite_startup::Primary("Authenticate",view.pending,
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
        const ImGuiWindowFlags windowFlags = (state.minimized || state.visibility < 1.f ? ImGuiWindowFlags_NoMouseInputs : 0) |
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::SetNextWindowPos(menuPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(layout.size, ImGuiCond_Always);
        ImGui::Begin("SHAI##menu", nullptr, windowFlags);
        lite_widgets::SetFontScale();
        auto* draw = ImGui::GetWindowDrawList();
        const lite_ultima::Canvas canvas{{ImGui::GetWindowPos(), ImGui::GetWindowPos() + ImGui::GetWindowSize()},
                                        scale, layout.narrow};
        draw->PushClipRect(canvas.bounds.Min, canvas.bounds.Max, true);
        draw->AddRectFilled(canvas.bounds.Min,canvas.bounds.Max,shai_lite::ink,22.f*scale);
        DrawHeader(state, canvas);
        DrawNavigation(state, canvas, false);
        DrawSections(state, canvas, 1.f);
        draw->PopClipRect();

        const ImVec2 contentPos(canvas.At(24.f,132.f));
        const ImVec2 contentSize(848.f*scale,235.f*scale);
        ImGui::SetCursorScreenPos(contentPos);
        ImGui::BeginChild("##content", contentSize, false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
        lite_widgets::SetFontScale();
        auto* const previousMotion = lite_widgets::switchMotion;
        auto* const previousImpact = lite_widgets::activeImpact;
        lite_widgets::switchMotion = nullptr;
        lite_widgets::activeImpact = nullptr;
        const bool home = state.tab == Tab::Home;
        const float cardHeight = ImMax(home ? 216.f * scale : 1.f, ImGui::GetContentRegionAvail().y);
        const bool skins=state.tab==Tab::Skins;
        const bool skinLibrary=skins && state.section==2;
        const float topHeight=cardHeight;
        const auto fit=[&](float){return topHeight;};
        const int columns=1;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls", ImGuiTableColumnFlags_WidthStretch, 1.20f);
            if(columns>1) ImGui::TableSetupColumn("Session",ImGuiTableColumnFlags_WidthStretch,1.f);
            switch (state.tab) {
                case Tab::Home:
                    if(state.section==0) Panel("quick","",topHeight,[&]{QuickAccess(state,view);});
                    else if(state.section==1) Panel("music","Music",topHeight,[&] {
                        lite_widgets::Checkbox("Music player",&state.music);
                        if(state.music && view.music)view.music();
                    });
                    else Panel("session","Session",topHeight,[&]{SessionDetails(view);});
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
                        lite_widgets::Checkbox("ESP Items",&Config.ESPMenu.WeaponItem);
                        if (Config.ESPMenu.WeaponItem)
                            lite_widgets::SliderFloat("Item range",&Config.ESPMenu.WeaponItemDistance,0.f,500.f,"%.0f");
                        lite_widgets::Checkbox("Airdrop ESP",&Config.ESPMenu.Airdrop);
                        lite_widgets::Checkbox("Arsenal ESP",&Config.ESPMenu.Arsenal);
                        lite_widgets::Checkbox("Chest ESP",&Config.ESPMenu.Chest);
                        lite_widgets::Checkbox("Lootbox ESP",&Config.ESPMenu.Lootbox);
                        lite_widgets::Checkbox("Hide Opened",&Config.ESPMenu.HideOpened);
                    });
                    break;
                case Tab::Aim:
                    if (state.section == 0) Panel("aimbot", "Aimbot", fit(340), [&] {
                        lite_widgets::Checkbox("Aimbot 360",&Config.Aim.Aimbot360);
                        lite_widgets::Checkbox("Silent Aim",&Config.Aim.AimSilent);
                        static const char* silentWeapons[]{"All Weapons","Shotguns Only","Launchers Only"};
                        int silentWeapon=static_cast<int>(Config.Aim.SilentAimWeaponFilter);
                        Combo("Silent Aim Weapons",silentWeapon,silentWeapons,3);
                        Config.Aim.SilentAimWeaponFilter=static_cast<ESilentAimWeapon>(silentWeapon);
                        if (Config.Aim.AimSilent && Config.Aim.SilentAimWeaponFilter != SilentAimShotgunsOnly)
                            lite_widgets::Checkbox("Launcher Prediction",&Config.Aim.LauncherPrediction);
                        lite_widgets::Checkbox("Jackal Silent Aim",&Config.Aim.JackalSilentAim);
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
                        lite_widgets::SliderFloat("FOV Size",&Config.Aim.Cross,0,kMaxAimFovSize,"%.0f");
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
                    else Panel("world", "World", fit(330), [] { memory_tab::Protection(); memory_tab::Camera(); });
                    break;
                case Tab::Skins:
                    if (state.section == 0) Panel("blueprints", "Blueprints", fit(330), [&] {
                        camoToggle();
                        memory_tab::Blueprints();
                    });
                    else if (state.section==1) Panel("category", "Category", fit(540), [&] {
                        static const char* categories[]{"Character","Watch","Deadbox","Plane","Weapon","Camo","Snowboard","Throwables"};
                        camoToggle();
                        Combo("Skin category",state.skinCategory,categories,8);
                        ImGui::Separator();
                        ImGui::TextWrapped("This is client sided / pure visuals only.");
                        lite_widgets::Checkbox("Copy No. 1",&Config.ProfileVisual.topRankEnabled);
                        if (Config.ProfileVisual.topRankEnabled && view.copyStatus && *view.copyStatus)
                            ImGui::TextWrapped("%s",view.copyStatus);
                        lite_widgets::Checkbox("Display name",&Config.ProfileVisual.nameEnabled);
                        if (Config.ProfileVisual.nameEnabled)
                            Input("Custom name",Config.ProfileVisual.displayName,sizeof(Config.ProfileVisual.displayName));
                        auto& profile = Config.ProfileVisual;
                        lite_widgets::Checkbox("MP rank",&profile.rankEnabled);
                        if (profile.rankEnabled)
                            Input("MP points",profile.rankPoints,sizeof(profile.rankPoints),ImGuiInputTextFlags_CharsDecimal);
                        if (profile.rankEnabled && view.inviteStatus && *view.inviteStatus)
                            ImGui::TextWrapped("%s",view.inviteStatus);
                        lite_widgets::Checkbox("BR rank",&profile.brRankEnabled);
                        if (profile.brRankEnabled)
                            Input("BR points",profile.brRankPoints,sizeof(profile.brRankPoints),ImGuiInputTextFlags_CharsDecimal);
                        lite_widgets::Checkbox("Win streak",&profile.winStreakEnabled);
                        if (profile.winStreakEnabled)
                            Input("Wins",profile.winStreakCount,sizeof(profile.winStreakCount),
                                  ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank);
                        lite_widgets::Checkbox("Level display",&Config.ProfileVisual.levelEnabled);
                        if (Config.ProfileVisual.levelEnabled)
                            lite_widgets::SliderFloat("Shown level",&Config.ProfileVisual.level,1.f,500.f,"%.0f");
                        Config.ProfileVisual.level=static_cast<float>(profile_visual::ClampLevel(Config.ProfileVisual.level));
                        ImGui::Separator();
                        Input("CP value",Config.ProfileVisual.cpAmount,sizeof(Config.ProfileVisual.cpAmount),
                              ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank);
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
                            if(lite_widgets::AccentSwatch(Comic::GetTheme().swatches[index],state.accentIndex==index)) state.accentIndex=index;
                            ImGui::PopID();
                            if(index<4) ImGui::SameLine(0,0);
                        }
                        lite_widgets::Checkbox("Artwork", &state.artwork);
                        lite_widgets::Checkbox("Hide Record",&state.hideRecord);
                        lite_widgets::Checkbox("Clear Display",&Config.ExtraMenu.ClearDisplay);
                        lite_widgets::Checkbox("Reset Guest",&Config.ExtraMenu.ResetGuest);
                        ImGui::Dummy({0,6.f*layout.scale});
                        if (lite_widgets::Button("Hide menu",{0,0})) state.minimized=true;
                        ImGui::TextWrapped("Tap the bottom logo or swipe up to restore.");
                    });
                    else if (state.section == 1) Panel("configs", "Configs", fit(320), [&] {
                        if(view.configs && !view.configs->empty()) {
                            std::vector<const char*> labels;
                            int selected=-1;
                            for(std::size_t i=0;i<view.configs->size();++i) {
                                labels.push_back((*view.configs)[i].c_str());
                                if((*view.configs)[i]==state.configName) selected=static_cast<int>(i);
                            }
                            if(custom::Combo("Saved configurations",&selected,labels.data(),labels.size()) && selected>=0)
                                std::snprintf(state.configName,sizeof(state.configName),"%s",labels[selected]);
                        }
                        Input("Configuration name",state.configName,sizeof(state.configName));
                        lite_widgets::Checkbox("Autoload selected config",&state.configAutoload);
                        actions.saveStartup=lite_widgets::Button("Use startup selection",{0,0});
                        ImGui::Dummy({0,6.f*layout.scale});
                        actions.saveConfig=lite_widgets::Button("Save / overwrite configuration",{0,0});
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
        lite_widgets::switchMotion = previousMotion;
        lite_widgets::activeImpact = previousImpact;
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();

    }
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
        value.WeaponItem||value.Airdrop||value.Arsenal||value.Chest||value.Lootbox||
        value.EspStyle!=EspStyleTarget::EspStyleNone;
}
}



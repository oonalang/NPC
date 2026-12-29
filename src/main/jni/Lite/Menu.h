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
struct ObjectStyle {
    float rgb[3];
    int shape=1;
    float weight=2.f, opacity=20.f;
    bool fill=false, name=true, distance=true;
};
struct ObjectSamples {
    int selected=0;
    bool editing=false;
    ObjectStyle styles[4]{
        {{.15f,.42f,1.f}},{{1.f,.72f,.18f}},{{.73f,.46f,1.f}},{{.21f,.84f,.53f}}
    };
    void ApplyAll(){
        const auto source=styles[selected];
        for(auto& style:styles)style=source;
    }
};
struct State {
    ObjectSamples samples;
    Tab tab = Tab::Home;
    int section = 0;
    bool minimized = false, music = false, hideRecord = false, handcam = false;
    bool menuEffects = false;
    bool open=false, launch=false, smooth=true, preview=false;
    int navigation=0, resizeFrame=-1;
    float zoom=1.f, renderedZoom=1.f, progress=0.f;
    int skinCategory = 0;
    int accentIndex = 0;
    float visibility = 1.f;
    int visibilityFrame = -1;
    lite_ultima::PageMotion pageMotion;
    lite_ultima::SwitchMotion switchMotion;
    lite_ultima::Impact impact;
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
    float zoom = 1.f, maximumZoom = 1.25f;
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
inline const char* const sectionsEsp[]{"Players","Display","World objects"};
inline const char* const sectionsAim[]{"Aimbot","Combat"};
inline const char* const sectionsTrigger[]{"Triggerbot","Crosshair"};
inline const char* const sectionsMemory[]{"Movement","Tuning","Weapon","World"};
inline const char* const sectionsSkins[]{"Blueprints","Category","SKIN"};
inline const char* const sectionsSettings[]{"Appearance","Configs","FPS"};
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
    layout.maximumZoom=1.25f;
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.5f,layout.maximumZoom);
    layout.scale*=layout.zoom/1.25f;
    layout.size=ImVec2(896,600)*layout.scale;
    layout.header = 75.f * layout.scale;
    return layout;
}
inline Layout MenuLayout(const State& state,ImVec2 display) {
    return Fit(display,state.renderedZoom);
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
    style.FrameRounding = 9.f;
    style.PopupRounding = 10.f;
    style.WindowBorderSize = 0.f;
    style.ChildBorderSize = style.FrameBorderSize = 0.f;
    style.ScrollbarSize = 6.f;
    style.ScrollbarRounding = 3.f;
    style.GrabRounding = 0.f;
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;
    style.ItemSpacing = {0, 8};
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
    return {ImGui::GetWindowDrawList(),shai_lite::artwork,ImGui::GetFont(),
        Comic::GetTheme().bold_font?Comic::GetTheme().bold_font:ImGui::GetFont(),
        canvas.bounds.Min,canvas.scale};
}
inline int Navigation(const State& state) {
    return state.navigation ? state.navigation : state.zoom>1.125f?1:state.zoom>.875f?2:3;
}
inline void SelectPage(State& state,int i) {
    state.open=false;
    if(i<0 || i>=7 || int(state.tab)==i)return;
    state.tab=Tab(i);
    state.section=0;
    keyboard=false;
    CloseDelayEdit();
}
inline bool DrawNavigation(State& state,const lite_ultima::Canvas& canvas,bool interactive) {
    auto c=HorizonCanvas(canvas);
    const auto accent=lite_colors::Accent;
    const auto paper=shai_lite::paper;
    const int mode=Navigation(state);
    const auto& io=ImGui::GetIO();
    if(!interactive || state.minimized || mode==1)state.open=false;
    c.label(25,38,"ULTIMATUM",30,paper);
    char percent[12];
    std::snprintf(percent,sizeof(percent),"%.0f%%",state.zoom*100);
    c.label(750,38,percent,23,paper,.5f);
    c.box(830,36,32,4,paper,2);
    if(!state.open && c.tap(202,800,0,94,72)){state.minimized=true;keyboard=false;}
    if(mode==1) {
        constexpr float w=120;
        for(int i=0;i<7;i++){
            float x=24+i*w;
            bool active=int(state.tab)==i;
            float y=active?137:130;
            c.draw->AddQuadFilled(c.pt(x+9,72),c.pt(x+w+6,72),c.pt(x+w-3,y),c.pt(x,y),active?accent:paper);
            const auto ink=active?paper:shai_lite::ink;
            char number[]={'0',char('1'+i),0};
            c.label(x+13,83,number,13,ink);
            c.label(x+62,106,pages[i].heading,18,ink,.5f);
            if(c.tap(100+i,x,72,w,58))SelectPage(state,i);
        }
        c.box(24,130,841,3,accent);
        return false;
    }
    c.box(280,7,395,62,shai_lite::tile,15);
    c.dot(316,38,27,accent);
    c.label(316,38,"U",33,paper,.5f);
    c.label(478,38,pages[int(state.tab)].heading,26,paper,.5f);
    c.draw->AddTriangleFilled(c.pt(625,33),c.pt(649,33),c.pt(637,46),paper);
    if(!state.open) {
        c.tap(201,280,7,395,62);
        if(!interactive || !ImGui::IsItemActivated())return false;
        state.open=true;
        state.launch=true;
        state.progress=0;
        keyboard=false;
        CloseDelayEdit();
        custom::CancelTouchScroll();
    }
    state.progress=state.smooth?ImMin(1.f,state.progress+io.DeltaTime/.22f):1.f;
    float t=1-state.progress;
    float p=1-t*t*t;
    const bool orbit=mode==2;
    float mx=(io.MousePos.x-c.origin.x)/c.s,my=(io.MousePos.y-c.origin.y)/c.s;
    int hover=-1;
    if(orbit){
        c.dot(448,337,58,accent);
        c.label(448,337,"U",64,paper,.5f);
    }
    for(int i=0;i<7;i++){
        float angle=(i-1)*.8975979f;
        float x=448+320*std::sin(angle),y=337-199*std::cos(angle);
        float w=178,h=66;
        if(!orbit){x=448;y=115+i*70;w=610;h=64;}
        bool hit=std::abs(mx-x)<w*.5f && std::abs(my-y)<h*.5f;
        if(hit)hover=i;
        if(orbit && p<1){
            x=448+320*p*std::sin(angle-1.5f*(1-p));
            y=337-199*p*std::cos(angle-1.5f*(1-p));
            w*=p;h*=p;
        }
        if(!orbit)y-=30*(1-p);
        bool active=int(state.tab)==i || hit;
        if(orbit)c.draw->AddQuadFilled(c.pt(x-w*.43f,y-h*.5f),c.pt(x+w*.54f,y-h*.5f),
            c.pt(x+w*.43f,y+h*.5f),c.pt(x-w*.54f,y+h*.5f),active?accent:paper);
        else c.box(x-w*.5f,y-h*.5f,w,h,active?accent:shai_lite::tile,9);
        if(!orbit || p>.75f)c.label(x,y,pages[i].heading,orbit?23*p:29,active||!orbit?paper:shai_lite::ink,.5f);
    }
    if(io.MouseReleased[0]){
        if(!state.launch || my>76)SelectPage(state,hover);
        state.launch=false;
    }
    return true;
}
inline void DrawSections(State& state,const lite_ultima::Canvas& canvas,float offset) {
    int count=0;
    const auto labels=Sections(state.tab,count);
    state.section=ImClamp(state.section,0,count-1);
    if(count<=1)return;
    auto c=HorizonCanvas(canvas);
    c.origin.y+=offset*c.s;
    const float width=848.f/count;
    for(int index=0;index<count;++index) {
        float x=24.f+index*width;
        if(c.tap(210+index,x,77,width,52)){state.section=index;keyboard=false;CloseDelayEdit();}
        c.label(x+width*.5f,102,labels[index],state.zoom<1.f?24.f:20.f,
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
    if(tile(3,1,1,"Smooth mode",state.smooth?"On":"Off",5))state.smooth=!state.smooth;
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

inline void ObjectEditor(ObjectSamples& samples) {
    static const char* names[]={"Chest","Arsenal","Airdrop","Lootbox"};
    static const char* shapes[]={"Full","Corner","Rounded","None"};
    Combo("Sample object",samples.selected,names,4);
    ImGui::PushID(samples.selected);
    auto& style=samples.styles[samples.selected];
    Combo("Box style",style.shape,shapes,4);
    ImGui::ColorEdit3("Box color",style.rgb,ImGuiColorEditFlags_NoInputs);
    if(style.shape!=3)lite_widgets::SliderFloat("Line thickness",&style.weight,1.f,6.f,"%.1f px");
    lite_widgets::Checkbox("Background fill",&style.fill);
    if(style.fill)lite_widgets::SliderFloat("Fill opacity",&style.opacity,0.f,100.f,"%.0f%%");
    lite_widgets::Checkbox("Name label",&style.name);
    lite_widgets::Checkbox("Distance label",&style.distance);
    if(lite_widgets::Button("Apply style to all",{0,0}))samples.ApplyAll();
    ImGui::PopID();
}

inline void SamplePreview(const ObjectSamples& samples,bool objects,float height) {
    const auto& e=Config.ESPMenu;
    auto* d=ImGui::GetWindowDrawList();
    float w=ImGui::GetContentRegionAvail().x;
    float s=ImMin(w/360.f,height/230.f);
    if(s<=0)return;
    ImVec2 start=ImGui::GetCursorScreenPos();
    shai_lite::Canvas c{d,shai_lite::artwork,ImGui::GetFont(),ImGui::GetFont(),
        start+ImVec2((w-360*s)/2,0),s};
    auto white=shai_lite::paper,gray=shai_lite::muted,blue=lite_colors::Accent;
    c.box(0,0,360,230,shai_lite::dock,12);
    if(objects){
        static const char* names[]={"CHEST","ARSENAL","AIRDROP","LOOTBOX"};
        static const char* distances[]={"18 m","32 m","65 m","12 m"};
        const int i=samples.selected;
        const auto& style=samples.styles[i];
        const auto tint=[&](float alpha){
            return ImGui::ColorConvertFloat4ToU32(ImVec4(style.rgb[0],style.rgb[1],style.rgb[2],alpha));
        };
        const auto col=tint(1.f);
        const float x=i==1?133.f:i==3?110.f:102.f;
        const float y=i==1||i==2?41.f:i==3?78.f:62.f;
        const float bottom=230-y;
        const float r=style.shape==2?12*s:0;
        const float stroke=style.weight*s;
        if(style.fill)c.box(x,y,360-2*x,bottom-y,tint(style.opacity*.01f),r/s);
        if(style.shape==1){
            for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2){
                float px=a==1?x:360-x,py=b==1?y:bottom;
                d->AddLine(c.pt(px,py),c.pt(px+21*a,py),col,stroke);
                d->AddLine(c.pt(px,py),c.pt(px,py+18*b),col,stroke);
            }
        }else if(style.shape!=3)d->AddRect(c.pt(x,y),c.pt(360-x,bottom),col,r,0,stroke);
        if(style.name)c.label(180,y-19,names[i],19,col,.5f);
        if(style.distance)c.label(180,bottom+18,distances[i],17,white,.5f);
        const auto dark=shai_lite::tile;
        if(i==1){
            c.box(148,55,64,120,gray,4);
            for(int side=0;side<2;side++){
                float left=152+side*30;
                c.box(left,59,26,112,dark,2);
                for(int j=0;j<3;j++)c.box(left+4,66+j*6,18,2,gray);
                c.box(left+(side?4:19),108,3,15,gray);
            }
        }else if(i==2){
            d->PathArcTo(c.pt(180,99),45*s,IM_PI,2*IM_PI,24);
            d->PathFillConvex(gray);
            for(int a=-1;a<=1;a++)d->AddLine(c.pt(180+44*a,99),c.pt(180+23*a,132),gray,1.5f*s);
            c.box(144,131,72,43,gray,3);
            c.box(144,144,72,4,dark);
            for(int a=-1;a<=1;a+=2)c.box(177+20*a,131,6,43,dark);
        }else if(i==0){
            c.box(120,77,120,76,gray,10);
            c.box(120,103,120,5,dark);
            c.box(170,97,20,20,dark,3);
            c.dot(180,106,3,white);
        }else{
            c.box(125,96,110,43,gray,5);
            c.box(160,90,40,7,gray,3);
            c.box(125,109,110,4,dark);
            for(int a=-1;a<=1;a+=2)c.box(176+31*a,96,8,43,dark);
        }
    }else{
        if(e.Name)c.label(180,17,"PLAYER",18,white,.5f);
        if(e.Box)d->AddRect(c.pt(124,32),c.pt(236,197),blue,0,0,2*s);
        if(e.Health){c.box(113,32,5,165,shai_lite::rule);c.box(113,60,5,137,IM_COL32(99,219,150,255));}
        c.dot(180,56,15,gray);
        c.box(159,72,42,66,gray,12);
        for(int i=-1;i<=1;i+=2){
            d->AddLine(c.pt(180+i*18,82),c.pt(180+i*37,132),gray,13*s);
            d->AddLine(c.pt(180+i*11,129),c.pt(180+i*19,189),gray,16*s);
            if(e.Skeleton){
                d->AddLine(c.pt(180,81),c.pt(180+i*37,132),blue,2*s);
                d->AddLine(c.pt(180,130),c.pt(180+i*19,189),blue,2*s);
            }
        }
        if(e.Skeleton)c.box(179,57,2,74,blue);
        if(e.Distance)c.label(180,213,"24 m",18,white,.5f);
    }
    ImGui::Dummy({w,230*s});
}

inline void PreparePlacement(State& state,const View& view) {
    const auto& io=ImGui::GetIO();
    state.zoom=ImClamp(std::isfinite(state.zoom)?state.zoom:1.f,.5f,1.25f);
    if(!view.ready || !view.interactive || state.minimized)state.open=false;
    if(state.resizeFrame!=ImGui::GetFrameCount()){
        state.resizeFrame=ImGui::GetFrameCount();
        const float diff=state.zoom-state.renderedZoom;
        if(!state.smooth || std::abs(diff)<.001f)state.renderedZoom=state.zoom;
        else if(!state.open)state.renderedZoom+=diff*ImMin(1.f,io.DeltaTime*22.f);
    }
    const auto layout=MenuLayout(state,io.DisplaySize);
    const auto pos=state.placement.Position(io.DisplaySize,layout.size);
    const ImRect header(pos+ImVec2(12,8)*layout.scale,
        pos+ImVec2(260.f*layout.scale,layout.header-8.f*layout.scale));
    state.placement.Update(ImGui::GetFrameCount(),view.ready && view.interactive && !state.minimized && !state.open,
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
    state.visibility=state.minimized?0.f:1.f;
    state.menuEffects=false;
    state.pageMotion={};state.switchMotion={};state.impact={};
#if defined(ETHNIR_LITE) && ETHNIR_LITE
    lite_keyboard::effectsEnabled=false;
#endif
    if(view.ready && state.minimized) {
        keyboard=false;CloseDelayEdit();
        return actions;
    }

    Comic::GetTheme().swatches[0]=IM_COL32(38,91,255,255);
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
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled,!view.interactive || state.minimized || state.visibility<1.f);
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
        const float shift=Navigation(state)==1?64.f:0.f;
        const bool choosing=DrawNavigation(state,canvas,view.interactive);
        if(!choosing)DrawSections(state,canvas,shift);
        draw->PopClipRect();

        if(choosing){
            ImGui::End();
            ImGui::PopStyleVar();
            ImGui::PopItemFlag();
            return actions;
        }
        const ImVec2 contentPos(canvas.At(24.f,132.f+shift));
        const ImVec2 contentSize(848.f*scale,(452.f-shift)*scale);
        const float controlScale=scale*ImClamp(.91f/layout.zoom,1.f,1.48f);
        lite_widgets::scale=controlScale;
        c::scale=controlScale;
        Comic::GetTheme().scale=controlScale;
        lite_widgets::SetFontScale();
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
        const bool split=state.tab==Tab::Esp && state.zoom>=1.f;
        const auto compactPreview=[&]{
            if(split)return;
            if(lite_widgets::Button(state.preview?"Hide preview":"Show preview",{0,46*controlScale}))
                state.preview=!state.preview;
            if(state.preview)SamplePreview(state.samples,state.section==2,180*controlScale);
        };
        const int columns=split?2:1;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls", ImGuiTableColumnFlags_WidthStretch, 1.20f);
            if(columns>1) ImGui::TableSetupColumn("Preview",ImGuiTableColumnFlags_WidthStretch,1.f);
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
                        compactPreview();
                        lite_widgets::Checkbox("ESP Line",&Config.ESPMenu.isPlayerLine);
                        lite_widgets::Checkbox("ESP Box",&Config.ESPMenu.Box);
                        lite_widgets::Checkbox("ESP Skeleton",&Config.ESPMenu.Skeleton);
                        lite_widgets::Checkbox("ESP Prediction",&Config.ESPMenu.Prediction);
                        if (Config.ESPMenu.Prediction)
                            lite_widgets::SliderFloat("Prediction time",&Config.ESPMenu.PredictionTime,0.05f,0.8f,"%.2f");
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
                        compactPreview();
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
                    else Panel("extras", "World objects", fit(240), [&] {
                        if(lite_widgets::Button(state.samples.editing?"Back to objects":"Customize sample boxes",{0,0})){
                            state.samples.editing=!state.samples.editing;
                            if(state.samples.editing)state.preview=true;
                        }
                        if(state.samples.editing){
                            if(split)ObjectEditor(state.samples);
                            else {
                                const float h=ImGui::GetContentRegionAvail().y*.4f;
                                if(ImGui::BeginChild("##sampleControls",{0,ImMax(1.f,ImGui::GetContentRegionAvail().y-h-10.f)},false,ImGuiWindowFlags_NoBackground)){
                                    lite_widgets::SetFontScale();
                                    ObjectEditor(state.samples);
                                }
                                ImGui::EndChild();
                                SamplePreview(state.samples,true,h);
                            }
                            return;
                        }
                        compactPreview();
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
                    if (state.section == 0) Panel("menu", "Appearance", fit(340), [&] {
                        static const char* sizes[]={"50%","75%","100%","125%"};
                        static const char* modes[]={"Adaptive","Ribbon","Orbit","Dropdown"};
                        int size=int(state.zoom*4+.5f)-2;
                        Combo("Menu size",size,sizes,4);
                        state.zoom=(size+2)*.25f;
                        Combo("Navigation",state.navigation,modes,4);
                        lite_widgets::Checkbox("Smooth mode",&state.smooth);
                        if (lite_widgets::Checkbox("Handcam Mode",&state.handcam) && state.handcam)
                            EnableHandcam(state);
                        ImGui::TextUnformatted("Accent color");
                        for(int index=0;index<5;++index) {
                            ImGui::PushID(index);
                            if(lite_widgets::AccentSwatch(Comic::GetTheme().swatches[index],state.accentIndex==index)) state.accentIndex=index;
                            ImGui::PopID();
                            if(index<4) ImGui::SameLine(0,0);
                        }
                        lite_widgets::Checkbox("Hide Record",&state.hideRecord);
                        lite_widgets::Checkbox("Clear Display",&Config.ExtraMenu.ClearDisplay);
                        lite_widgets::Checkbox("Reset Guest",&Config.ExtraMenu.ResetGuest);
                        ImGui::Dummy({0,6.f*layout.scale});
                        if (lite_widgets::Button("Hide menu",{0,0})) state.minimized=true;
                        ImGui::TextWrapped("Double-tap the same spot anywhere to restore.");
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
            if(split)Panel("sample","SAMPLE PREVIEW",cardHeight,[&]{
                SamplePreview(state.samples,state.section==2,cardHeight-65*scale);
            });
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
    return value.isPlayerLine||value.Box||value.Skeleton||value.Prediction||value.Health||value.Name||value.Distance||value.Count||
        value.Alert||value.BRClass||value.Aimline||value.ShowFov||value.Armor||value.GrenadeWarn||value.Vehicle||value.Crosshair||
        value.WeaponItem||value.Airdrop||value.Arsenal||value.Chest||value.Lootbox||
        value.EspStyle!=EspStyleTarget::EspStyleNone;
}
}

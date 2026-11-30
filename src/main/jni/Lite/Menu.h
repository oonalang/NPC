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
#include "../Trigger/TriggerRuntime.h"
#include "../Trigger/TriggerDotStyle.h"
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
    bool darkTheme = false;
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
        layout.scale = ImMin(1.f,ImMin(available.x/1000.f,available.y/538.f));
        layout.size = ImVec2(1000,538)*layout.scale;
    }
    layout.maximumZoom=ImMin(1.35f,ImMax(1.f,ImMin(available.x/layout.size.x,available.y/layout.size.y)));
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.85f,layout.maximumZoom);
    layout.size=layout.size*layout.zoom;
    layout.scale*=layout.zoom;
    layout.rail=(layout.narrow?116.f:233.f)*layout.scale;
    layout.header=68.f*layout.scale;
    layout.gap=0.f;
    return layout;
}
inline Layout MenuLayout(const State& state,ImVec2 display) {
    return Fit(display,state.sizing?state.resizeZoom:state.zoom);
}
inline char* editBuffer = nullptr;
inline std::size_t editCapacity = 0;
inline bool keyboard = false;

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

inline void ApplyAppearance(const State& state) {
    lite_colors::Apply(state.darkTheme);
    auto& t=Comic::GetTheme();
    t.bg_panel=lite_colors::Bg;t.bg_control=lite_colors::Card;
    t.outline=t.text=lite_colors::Ink;t.cream=lite_colors::Section;
    t.text_dim=lite_colors::TextDim;t.track=lite_colors::SliderTrack;t.divider=lite_colors::Divider;
    t.swatches[0]=lite_colors::Ink;
    t.accent=t.swatches[ImClamp(state.accentIndex,0,4)];
    t.accent_dark=Comic::Detail::Mix(t.accent,t.bg_panel,.15f);
    t.accent_soft=Comic::Detail::Mix(t.bg_panel,t.accent,.12f);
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
    const float s=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
    const float pitch=ImMin(55.f*s,ImGui::GetContentRegionAvail().y/7.f);
    const float h=ImMax(1.f,pitch-7.f*s);
    auto* draw=ImGui::GetWindowDrawList();
    static const char* names[]={"HOME","VISUALS","AIMBOT","TRIGGER","MISC","SKIN","SETTINGS"};
    for(int index=0;index<7;++index) {
        const auto tab=static_cast<Tab>(index);
        ImGui::SetCursorScreenPos(origin+ImVec2(0,index*pitch));
        ImGui::PushID(index);
        const bool pressed=lite_widgets::Tap(ImGui::InvisibleButton("##navigation",{width,h}));
        if(pressed){state.tab=tab;state.section=0;keyboard=false;}
        const bool selected=state.tab==tab;
        ImRect r(ImGui::GetItemRectMin()+ImVec2(2,2)*s,ImGui::GetItemRectMax()-ImVec2(5,2)*s);
        const auto fg=selected?lite_colors::Section:lite_colors::Ink;
        if(selected) {
            const ImRect accent(r.Min+ImVec2(5,3)*s,r.Max+ImVec2(5,3)*s);
            Comic::Detail::Slanted(draw,accent,lite_colors::Section,false);
        }
        Comic::Detail::Slanted(draw,r,selected?lite_colors::Accent:lite_colors::Section,false);
        const float iconSize=ImMin(24.f*s,h*.54f);
        const auto measured=ImGui::GetFont()->CalcTextSizeA(iconSize,FLT_MAX,0,icons[index]);
        const float iconX=r.Min.x+ImMin(31.f*s,width*.19f);
        draw->AddText(ImGui::GetFont(),iconSize,{iconX-measured.x*.5f,r.GetCenter().y-measured.y*.5f},Fade(fg),icons[index]);
        const ImRect textRect({r.Min.x+ImMin(59.f*s,width*.36f),r.Min.y},{r.Max.x-14.f*s,r.Max.y});
        Comic::Detail::Text(draw,textRect,names[index],fg,width<135.f*s?11.f:18.f,true);
        Comic::Detail::Focus(draw,r,ImGui::GetID("##navigation"));
        ImGui::PopID();
    }
}
inline float Header(State& state, const Layout&) {
    const float s=lite_widgets::scale;
    const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
    int count=0;
    const char* const* labels=Sections(state.tab,count);
    state.section=ImClamp(state.section,0,count-1);
    const float pitch=ImMin(145.f*s,width/count);
    auto* draw=ImGui::GetWindowDrawList();
    for(int index=0;index<count;++index) {
        ImGui::PushID(index);
        ImGui::SetCursorScreenPos(origin+ImVec2(index*pitch,0));
        if(lite_widgets::Tap(ImGui::InvisibleButton("##section",{ImMax(1.f,pitch-4.f*s),32.f*s}))) {
            state.section=index;keyboard=false;
        }
        const bool active=state.section==index;
        ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        Comic::Detail::Slanted(draw,r,active?lite_colors::Accent:lite_colors::Section,false);
        r.Expand(ImVec2(-9.f*s,0));
        Comic::Detail::ItalicTitle(draw,r,labels[index],active?lite_colors::Section:lite_colors::Ink,17,true);
        ImGui::PopID();
    }
    return 40.f*s;
}

inline void Brand(ImDrawList* draw,ImRect r,ImU32 color,bool alignRight=false) {
    if(r.GetWidth()<=0||r.GetHeight()<=0)return;
    constexpr float width=146.f,height=32.f,slant=.32f;
    const float unit=ImMin(r.GetWidth()/width,r.GetHeight()/height);
    if(unit<=0)return;
    const ImVec2 o(alignRight?r.Max.x-width*unit:r.Min.x,r.GetCenter().y-height*unit*.5f);
    const auto point=[&](float x,float y){return o+ImVec2(x+(height-y)*slant,y)*unit;};
    const auto quad=[&](float x,float y,float w,float h){
        const ImVec2 p[]={point(x,y),point(x+w,y),point(x+w,y+h),point(x,y+h)};
        draw->AddConvexPolyFilled(p,4,Fade(color));
    };
    const auto poly=[&](ImVec2 a,ImVec2 b,ImVec2 c,ImVec2 d){
        const ImVec2 p[]={point(a.x,a.y),point(b.x,b.y),point(c.x,c.y),point(d.x,d.y)};
        draw->AddConvexPolyFilled(p,4,Fade(color));
    };
    quad(0,0,8,32);quad(12,0,8,32);
    quad(29,0,25,7);quad(29,7,8,5);quad(29,12,25,7);
    quad(46,19,8,6);quad(29,25,25,7);quad(29,22,8,3);
    quad(60,0,8,32);quad(78,0,8,32);quad(68,12,10,7);
    poly({91,32},{101,0},{109,0},{99,32});
    poly({101,0},{109,0},{122,32},{113,32});
    quad(99,20,15,6);quad(129,0,9,32);
}
inline void FloatingHeader(State& state,const View&,const Layout& layout) {
    auto* draw=ImGui::GetWindowDrawList();
    const ImVec2 p=ImGui::GetWindowPos();
    const ImRect r(p,p+ImGui::GetWindowSize());
    const float s=layout.scale;
    draw->AddRectFilled(r.Min,r.Max,Fade(lite_colors::Bg));
    draw->AddRect(r.Min+ImVec2(.8f,.8f)*s,r.Max-ImVec2(.8f,.8f)*s,Fade(lite_colors::Ink),0,0,1.5f*s);
    const float brandWidth=ImMin(213.f*s,r.GetWidth()*.48f);
    Brand(draw,{p+ImVec2(22,13)*s,{p.x+brandWidth,p.y+layout.header-13.f*s}},lite_colors::Ink);
    const float divider=p.x+brandWidth+6.f*s;
    if(r.Max.x-divider>190.f*s){
        draw->AddLine({divider,p.y+17.f*s},{divider,p.y+layout.header-17.f*s},Fade(lite_colors::Divider),1.f*s);
        Comic::Detail::ItalicTitle(draw,{{divider+16.f*s,p.y+10.f*s},{r.Max.x-112.f*s,r.Max.y-10.f*s}},"SHAISIM",lite_colors::Ink,19);
    }
    const ImRect themeButton({r.Max.x-101.f*s,p.y+12.f*s},{r.Max.x-57.f*s,r.Max.y-12.f*s});
    ImGui::SetCursorScreenPos(themeButton.Min);
    const bool dark=state.darkTheme;
    if(lite_widgets::Tap(ImGui::InvisibleButton("##theme_lite",themeButton.GetSize())))state.darkTheme=!dark;
    const ImVec2 center=themeButton.GetCenter();
    const ImU32 fg=Fade(lite_colors::Ink);
    if(dark){
        draw->AddCircle(center,7.f*s,fg,24,1.6f*s);
        for(int i=0;i<8;++i){
            const float a=i*IM_PI*.25f;
            const ImVec2 n(std::cos(a),std::sin(a));
            draw->AddLine(center+n*(10.f*s),center+n*(13.f*s),fg,1.5f*s);
        }
    }else{
        draw->AddCircleFilled(center,10.f*s,fg,32);
        draw->AddCircleFilled(center+ImVec2(4,-4)*s,9.f*s,Fade(lite_colors::Bg),32);
    }
    if(ImGui::IsItemHovered()&&ImGui::GetIO().MouseSource!=ImGuiMouseSource_TouchScreen)
        ImGui::SetTooltip("%s",dark?"Light mode":"Dark mode");
    const ImRect hide({r.Max.x-51.f*s,p.y+12.f*s},{r.Max.x-12.f*s,r.Max.y-12.f*s});
    ImGui::SetCursorScreenPos(hide.Min);
    if(lite_widgets::Tap(ImGui::InvisibleButton("##hide_lite",hide.GetSize()))){state.minimized=true;keyboard=false;}
    draw->AddLine(hide.GetCenter()-ImVec2(11,0)*s,hide.GetCenter()+ImVec2(11,0)*s,fg,2.5f*s);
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
    Comic::ComicCombo(label, &value, items, count);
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
    const ImRect header(pos+ImVec2(12,8)*layout.scale,
        pos+ImVec2(layout.size.x-116.f*layout.scale,layout.header-8.f*layout.scale));
    state.placement.Update(ImGui::GetFrameCount(),view.ready && view.interactive && !state.minimized && !state.restore.Captures(),
        io.DisplaySize,layout.size,header,io.MousePos,io.MouseClicked[0],io.MouseDown[0],ImMax(7.f,7.f*layout.scale));
    if(state.placement.Tracking()) custom::CancelTouchScroll();
}

inline Actions Draw(State& state, const View& view, char* key, std::size_t capacity) {
    Actions actions;
    if (!view.ready) sakuga::ClearEffects();
    ApplyAppearance(state);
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
        const ImVec2 railEnd=railPos+ImVec2(layout.rail,bodyHeight);
        railDraw->AddRectFilled(railPos,railEnd,Fade(lite_colors::Bg));
        railDraw->AddRect(railPos+ImVec2(.8f,0)*scale,railEnd-ImVec2(.8f,.8f)*scale,Fade(lite_colors::Ink),0,0,1.5f*scale);
        const ImVec2 railInset=railPos+ImVec2(9,18)*scale;
        const ImVec2 foot=railEnd-ImVec2(layout.rail-18.f*scale,17.f*scale);
        for(int i=0;i<2;++i){const ImVec2 a=foot+ImVec2(i*9.f,-9.f)*scale;const ImVec2 pts[]={a+ImVec2(9,0)*scale,a+ImVec2(14,0)*scale,a+ImVec2(5,13)*scale,a+ImVec2(0,13)*scale};railDraw->AddConvexPolyFilled(pts,4,Fade(lite_colors::Ink));}
        railDraw->AddLine(foot+ImVec2(28,4)*scale,ImVec2(railEnd.x-15.f*scale,foot.y+4.f*scale),Fade(lite_colors::Ink),1.5f*scale);
        ImGui::SetCursorScreenPos(railInset);
        ImGui::BeginChild("##navigation",{ImMax(1.f,layout.rail-18.f*scale),ImMax(1.f,bodyHeight-50.f*scale)},false,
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
        const ImVec2 contentEnd=contentPos+contentSize;
        mainDraw->AddRectFilled(contentPos,contentEnd,Fade(lite_colors::Bg));
        mainDraw->AddRect(contentPos+ImVec2(0,0)*scale,contentEnd-ImVec2(.8f,.8f)*scale,Fade(lite_colors::Ink),0,0,1.5f*scale);
        if(!layout.narrow)Brand(mainDraw,{{contentEnd.x-365.f*scale,contentEnd.y-83.f*scale},contentEnd-ImVec2(14,9)*scale},Comic::Detail::Mix(lite_colors::Bg,lite_colors::Ink,.13f),true);
        ImGui::SetCursorScreenPos(contentPos+ImVec2(15,9)*scale);
        Header(state,layout);
        ImGui::SetCursorScreenPos(contentPos+ImVec2(15,51)*scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::BeginChild("##content",{ImMax(1.f,contentSize.x-30.f*scale),ImMax(1.f,contentSize.y-(layout.narrow?67.f:142.f)*scale)},false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
        lite_widgets::SetFontScale();
        const float cardHeight=ImMax(1.f,ImGui::GetContentRegionAvail().y);
        const bool skins=state.tab==Tab::Skins;
        const bool skinLibrary=skins && state.section==2;
        const float topHeight=cardHeight;
        const auto fit=[&](float desired){return ImMin(topHeight,ImMax(1.f,desired*scale));};
        const float sideHeight=ImMin(topHeight,232.f*scale);
        const float cardGap=12.f*scale;
        const bool showSession=state.tab==Tab::Home;
        const int columns=layout.narrow || !showSession?1:2;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls",ImGuiTableColumnFlags_WidthStretch,1.15f);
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
                        if (Config.ExtraMenu.RedWallhack)
                            lite_widgets::SliderFloat("Red range",&Config.ExtraMenu.RedWallhackRange,5.f,200.f,"%.0f");
                    });
                    break;
                case Tab::Aim:
                    if (state.section == 0) Panel("aimbot", "Aimbot", fit(300), [&] {
                        lite_widgets::Checkbox("Aimbot 360",&Config.Aim.Aimbot360);
                        lite_widgets::Checkbox("Bullet Track",&Config.Aim.AimSilent);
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
            if (showSession && columns > 1) {
                ImGui::TableNextColumn();
                ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(cardGap, 0));
                if (lite_widgets::BeginPanel("status", {0, sideHeight}, 0, "Session")) StatusPanel(view);
                lite_widgets::EndPanel();
            } else if(showSession) Panel("status", "Session", sideHeight, [&] { StatusPanel(view); });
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
    if (keyboard && editBuffer) RenderVirtualKeyboard("##lite_keyboard",editBuffer,editCapacity,&keyboard);
    return actions;
}

inline bool EspEnabled() {
    const auto& value=Config.ESPMenu;
    return value.isPlayerLine||value.Box||value.Skeleton||value.Health||value.Name||value.Distance||value.Count||
        value.Alert||value.BRClass||value.Aimline||value.ShowFov||value.Armor||value.GrenadeWarn||value.Vehicle||value.Crosshair||
        value.EspStyle!=EspStyleTarget::EspStyleNone;
}
}

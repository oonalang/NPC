#pragma once
#include "Widgets.h"
#include "UltimaCanvas.h"
#include "LogoVideo.h"
#include "RestoreGesture.h"
#include "WindowPlacement.h"
#include "StartupView.h"
#include "../System/UI/MemoryTab.h"
#include "../System/UI/Keyboard.h"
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


inline const ImU32 kRankRim[] = {
    IM_COL32(178,124,88,255),IM_COL32(178,183,192,255),IM_COL32(118,196,134,255),
    IM_COL32(98,158,230,255),IM_COL32(174,122,236,255),IM_COL32(232,96,92,255),
    IM_COL32(250,201,110,255)};

inline void DrawRankEmblem(ImDrawList* draw, ImVec2 center, float radius, int tier,
                           profile_visual::LegendaryEmblem emblem) {
    if (!draw || radius < 4.f) return;
    const int value = profile_visual::ClampTier(tier);
    const bool legendary = value == 6;
    const bool upgraded = legendary && emblem == profile_visual::LegendaryEmblem::TenThousand;
    const ImU32 rim = kRankRim[value];
    draw->AddCircleFilled(center,radius*1.06f,IM_COL32(19,23,29,170),28);
    if (upgraded) {
        const float k=radius/17.f;
        const ImVec2 left1[]{ {center.x-9*k,center.y-7*k},{center.x-29*k,center.y-21*k},
                              {center.x-24*k,center.y-3*k},{center.x-14*k,center.y+5*k} };
        const ImVec2 right1[]{ {center.x+9*k,center.y-7*k},{center.x+29*k,center.y-21*k},
                               {center.x+24*k,center.y-3*k},{center.x+14*k,center.y+5*k} };
        const ImVec2 left2[]{ {center.x-12*k,center.y},{center.x-24*k,center.y-10*k},
                              {center.x-19*k,center.y+10*k},{center.x-10*k,center.y+7*k} };
        const ImVec2 right2[]{ {center.x+12*k,center.y},{center.x+24*k,center.y-10*k},
                               {center.x+19*k,center.y+10*k},{center.x+10*k,center.y+7*k} };
        draw->AddConvexPolyFilled(left1,4,IM_COL32(250,194,88,255));
        draw->AddConvexPolyFilled(right1,4,IM_COL32(250,194,88,255));
        draw->AddConvexPolyFilled(left2,4,IM_COL32(191,109,53,255));
        draw->AddConvexPolyFilled(right2,4,IM_COL32(191,109,53,255));
    }
    const ImVec2 shield[]{ {center.x,center.y-radius*.88f},{center.x+radius*.66f,center.y-radius*.38f},
                           {center.x+radius*.60f,center.y+radius*.46f},{center.x,center.y+radius*.94f},
                           {center.x-radius*.60f,center.y+radius*.46f},{center.x-radius*.66f,center.y-radius*.38f} };
    draw->AddConvexPolyFilled(shield,6,IM_COL32(38,31,34,255));
    draw->AddPolyline(shield,6,rim,ImDrawFlags_Closed,ImMax(1.f,radius*.12f));
    if (!legendary) {
        for (int bar = 0; bar <= value; ++bar) {
            const float y=center.y+radius*(.02f+.19f*static_cast<float>(bar));
            if (y>center.y+radius*.58f) break;
            const float width=ImMax(1.f,radius*.09f);
            draw->AddLine({center.x-radius*.24f,y},{center.x,y+radius*.13f},rim,width);
            draw->AddLine({center.x,y+radius*.13f},{center.x+radius*.24f,y},rim,width);
        }
    } else {
        const ImVec2 gem[]{ {center.x,center.y-radius*.60f},{center.x+radius*.42f,center.y-radius*.06f},
                            {center.x,center.y+radius*.56f},{center.x-radius*.42f,center.y-radius*.06f} };
        draw->AddConvexPolyFilled(gem,4,upgraded ? IM_COL32(238,50,58,255) : IM_COL32(167,39,59,255));
        draw->AddPolyline(gem,4,IM_COL32(255,174,136,255),ImDrawFlags_Closed,ImMax(1.f,radius*.07f));
        if (upgraded) {
            draw->AddLine({center.x,center.y-radius*.52f},{center.x,center.y+radius*.36f},
                          IM_COL32(255,223,168,255),ImMax(1.f,radius*.09f));
            draw->AddCircleFilled({center.x,center.y-radius*.80f},radius*.13f,IM_COL32(255,218,126,255),8);
        }
    }
}

inline void DrawProfilePreview(ImDrawList* draw, ImVec2 origin, float width,
                               const sConfig::sProfileVisual& config) {
    if (!draw) return;
    const auto metrics=profile_visual::PreviewFor(width);
    const float s=metrics.scale;
    if (metrics.width<180.f || metrics.height<120.f) return;
    const ImVec2 a=origin,b=origin+ImVec2(metrics.width,metrics.height);
    const ImU32 gold=IM_COL32(240,196,74,255);
    const ImU32 dim=IM_COL32(150,156,162,255);
    ImFont* font=ImGui::GetFont();
    draw->AddRectFilled(a,b,IM_COL32(13,17,22,255),8.f*s);
    draw->AddRect(a,b,IM_COL32(64,71,79,255),8.f*s,0,ImMax(1.f,s));
    const float headerY=a.y+32.f*s;
    draw->AddRectFilled(a,ImVec2(b.x,headerY),IM_COL32(20,25,31,255),8.f*s,ImDrawFlags_RoundCornersTop);
    draw->AddLine({a.x,headerY},{b.x,headerY},IM_COL32(52,58,65,255),ImMax(1.f,s));
    draw->AddText(nullptr,10.f*s,{a.x+14.f*s,a.y+11.f*s},dim,"PROFILE");
    const char* tag="PREVIEW";
    const ImVec2 tagSize=font ? font->CalcTextSizeA(9.f*s,FLT_MAX,0.f,tag) : ImVec2(0,0);
    const ImVec2 tagMin(b.x-14.f*s-tagSize.x-16.f*s,a.y+8.f*s);
    draw->AddRectFilled(tagMin,{b.x-14.f*s,a.y+24.f*s},gold,3.f*s);
    draw->AddText(nullptr,9.f*s,{tagMin.x+8.f*s,a.y+11.f*s},IM_COL32(22,24,26,255),tag);

    const ImVec2 avatar(a.x+14.f*s,a.y+46.f*s);
    const float avatarSize=76.f*s;
    draw->AddRectFilled(avatar,avatar+ImVec2(avatarSize,avatarSize),IM_COL32(30,37,45,255),6.f*s);
    draw->AddRect(avatar,avatar+ImVec2(avatarSize,avatarSize),IM_COL32(58,66,75,255),6.f*s);
    draw->PushClipRect(avatar,avatar+ImVec2(avatarSize,avatarSize),true);
    draw->AddCircleFilled({avatar.x+avatarSize*.5f,avatar.y+avatarSize*.38f},
                          avatarSize*.17f,IM_COL32(88,98,110,255),20);
    draw->AddCircleFilled({avatar.x+avatarSize*.5f,avatar.y+avatarSize*.88f},
                          avatarSize*.30f,IM_COL32(88,98,110,255),20);
    draw->PopClipRect();
    char levelText[24];
    if (config.levelEnabled)
        std::snprintf(levelText,sizeof(levelText),"LV %d",profile_visual::ClampLevel(config.level));
    else
        std::snprintf(levelText,sizeof(levelText),"LV -");
    const ImVec2 levelSize=font ? font->CalcTextSizeA(10.f*s,FLT_MAX,0.f,levelText) : ImVec2(0,0);
    const ImVec2 levelMin(avatar.x+(avatarSize-levelSize.x)*.5f-6.f*s,avatar.y+avatarSize-15.f*s);
    draw->AddRectFilled(levelMin,{levelMin.x+levelSize.x+12.f*s,levelMin.y+18.f*s},gold,3.f*s);
    draw->AddText(nullptr,10.f*s,{levelMin.x+6.f*s,levelMin.y+4.f*s},IM_COL32(20,22,24,255),levelText);

    const float textX=avatar.x+avatarSize+14.f*s;
    const float textRight=b.x-14.f*s;
    const char* name=(config.nameEnabled && config.displayName[0]) ? config.displayName : "PLAYER";
    float nameSize=20.f*s;
    if (font && textRight>textX) {
        const float measured=font->CalcTextSizeA(nameSize,FLT_MAX,0.f,name).x;
        if (measured>0.f && measured>textRight-textX)
            nameSize=ImMax(10.f*s,nameSize*(textRight-textX)/measured);
    }
    draw->PushClipRect(ImVec2(textX,a.y+40.f*s),ImVec2(textRight,a.y+62.f*s),true);
    draw->AddText(font,nameSize,{textX,a.y+42.f*s},IM_COL32(244,243,239,255),name);
    draw->PopClipRect();
    draw->AddText(nullptr,9.f*s,{textX,a.y+66.f*s},IM_COL32(196,160,84,255),"SIMULATED PROFILE");

    const float rankTop=a.y+96.f*s;
    if (config.rankEnabled) {
        const int points=profile_visual::ParsePoints(config.rankPoints);
        const auto emblem=profile_visual::EmblemFor(config.rankTier,points);
        const ImVec2 emblemCenter(a.x+14.f*s+30.f*s,rankTop+26.f*s);
        DrawRankEmblem(draw,emblemCenter,24.f*s,config.rankTier,emblem);
        if (config.topRankEnabled) {
            const ImVec2 badge(emblemCenter.x-26.f*s,emblemCenter.y-26.f*s);
            draw->AddRectFilled(badge,{badge.x+26.f*s,badge.y+16.f*s},IM_COL32(245,201,67,255),3.f*s);
            draw->AddText(nullptr,9.f*s,{badge.x+7.f*s,badge.y+3.f*s},IM_COL32(22,24,26,255),"#1");
        }
        const float rankX=a.x+14.f*s+68.f*s;
        const char* tierName=profile_visual::TierName(config.rankTier);
        draw->AddText(nullptr,15.f*s,{rankX,rankTop},gold,tierName);
        const ImVec2 tierSize=font ? font->CalcTextSizeA(15.f*s,FLT_MAX,0.f,tierName) : ImVec2(0,0);
        const char* mode=profile_visual::ModeName(config.rankMode);
        const ImVec2 modeSize=font ? font->CalcTextSizeA(9.f*s,FLT_MAX,0.f,mode) : ImVec2(0,0);
        const ImVec2 modeMin(rankX+tierSize.x+8.f*s,rankTop+4.f*s);
        if (modeMin.x+modeSize.x+12.f*s<textRight) {
            draw->AddRectFilled(modeMin,{modeMin.x+modeSize.x+12.f*s,modeMin.y+15.f*s},
                                IM_COL32(52,60,70,255),3.f*s);
            draw->AddText(nullptr,9.f*s,{modeMin.x+6.f*s,modeMin.y+3.f*s},dim,mode);
        }
        char pointsText[24],pointsLine[40];
        profile_visual::FormatPoints(pointsText,points);
        std::snprintf(pointsLine,sizeof(pointsLine),"%s RP",pointsText);
        draw->AddText(nullptr,12.f*s,{rankX,rankTop+21.f*s},IM_COL32(236,237,233,255),pointsLine);
        const float barTop=rankTop+41.f*s;
        draw->AddRectFilled({rankX,barTop},{textRight,barTop+7.f*s},IM_COL32(38,44,51,255),3.5f*s);
        float fraction=points/10000.f;
        if (fraction>1.f) fraction=1.f;
        if (fraction>0.f && textRight>rankX)
            draw->AddRectFilled({rankX,barTop},{rankX+(textRight-rankX)*fraction,barTop+7.f*s},
                                gold,3.5f*s);
        if (emblem==profile_visual::LegendaryEmblem::TenThousand)
            draw->AddText(nullptr,9.f*s,{rankX,barTop+12.f*s},IM_COL32(250,201,110,255),"10K+ EMBLEM");
    } else {
        draw->AddText(nullptr,11.f*s,{textX,rankTop+12.f*s},dim,"Rank display off");
    }

    const float footerY=b.y-30.f*s;
    draw->AddLine({a.x+14.f*s,footerY},{b.x-14.f*s,footerY},IM_COL32(46,52,59,255),ImMax(1.f,s));
    draw->AddText(nullptr,9.f*s,{a.x+14.f*s,footerY+8.f*s},dim,"PREVIEW VALUES - LOCAL ONLY");
}

enum class Tab { Home, Esp, Aim, Trigger, Memory, Skins, Settings };
struct State {
    Tab tab = Tab::Home;
    int section = 0;
    bool minimized = false, music = false, hideRecord = false, handcam = false;
    bool menuEffects = true;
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
    lite_video::Frame (*sessionVideo)() = nullptr;
};
struct Actions {
    bool submit = false, paste = false, loadKey = false;
    bool saveConfig = false, loadConfig = false, retryTrigger = false;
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
    {"Home", "HOME", ultima_icons::Icon::Home},
    {"Players", "PLAYERS", ultima_icons::Icon::Eye},
    {"Aimbot", "AIMBOT", ultima_icons::Icon::Focus},
    {"Trigger", "TRIGGER", ultima_icons::Icon::Bolt},
    {"Memory", "MEMORY", ultima_icons::Icon::Chip},
    {"Skins", "SKINS", ultima_icons::Icon::Layers},
    {"Settings", "SETTINGS", ultima_icons::Icon::Sliders},
};
static_assert(IM_ARRAYSIZE(pages) == lite_ultima::kNavigationSlots);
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
inline Layout Fit(ImVec2 display,float zoom=1.f) {
    Layout layout;
    display.x=std::isfinite(display.x)?ImMax(1.f,display.x):1.f;
    display.y=std::isfinite(display.y)?ImMax(1.f,display.y):1.f;
    layout.narrow = display.x < 620.f;
    const ImVec2 available(ImMax(1.f,display.x-24.f),ImMax(1.f,display.y-24.f));
    if (layout.narrow) {
        layout.size = available;
        layout.scale = ImMin(1.f, ImMin(available.x / 440.f, available.y / 520.f));
    } else {
        layout.scale = ImMin(1.f,ImMin(available.x/1000.f,available.y/560.f));
        layout.size = ImVec2(1000,560)*layout.scale;
    }
    layout.maximumZoom=ImMin(1.35f,ImMax(1.f,ImMin(available.x/layout.size.x,available.y/layout.size.y)));
    layout.zoom=ImClamp(std::isfinite(zoom)?zoom:1.f,.85f,layout.maximumZoom);
    layout.size=layout.size*layout.zoom;
    layout.scale*=layout.zoom;
    layout.header = 56.f * layout.scale;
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

inline float DrawNavigation(State& state, const lite_ultima::Canvas& canvas, bool effects)
{
    const auto geometry = lite_ultima::MakeNavigation(canvas);
    const float scale = canvas.scale;
    if (geometry.bounds.GetHeight() <= 0.f)
        return 1.f;
    ImGui::SetCursorScreenPos(geometry.bounds.Min);
    const auto id = ImGui::GetID("##ultima_navigation");
    const int hit = geometry.Hit(ImGui::GetIO().MousePos);
    const bool clicked = lite_widgets::Tap(ImGui::InvisibleButton("##ultima_navigation", geometry.bounds.GetSize()));
    auto* storage = ImGui::GetStateStorage();
    if (ImGui::IsItemActivated())
        storage->SetInt(id, hit);
    const bool hovered = ImGui::IsItemHovered();
    if (clicked && hit >= 0 && storage->GetInt(id, -1) == hit) {
        state.impact = {};
        state.tab = static_cast<Tab>(hit);
        state.section = 0;
        keyboard = false;
    }

    auto* draw = ImGui::GetWindowDrawList();
    const int active = static_cast<int>(state.tab);
    const double now = ImGui::GetTime();
    state.pageMotion.Select(active, effects, now);
    const auto& trace = state.pageMotion.trace;
    const float progress = trace.Progress(now, lite_ultima::PageMotion::duration);
    const float strength = lite_ultima::EffectStrength(progress);
    const ImU32 accent = lite_colors::Accent;
    const ImU32 edge = lite_colors::CardBorder;
    const ImU32 activeFill = strength > 0.f ? Comic::Detail::Mix(lite_colors::BindItemBg, accent, .34f * strength) :
                                             lite_colors::BindItemBg;
    if (!geometry.compact)
        lite_ultima::DrawRail(draw, geometry, active, hovered ? hit : -1, scale, activeFill);
    for (int index = 0; index < geometry.count; ++index) {
        ImVec2 center = geometry.ItemCenter(index);
        if (geometry.compact) {
            ImRect row = geometry.Row(index);
            row.Expand(-2.f * scale);
            lite_ultima::Surface(draw, row, index == active ? activeFill : lite_colors::Rail,
                                 index == active ? accent : edge, scale);
            center.y -= 5.f * scale;
            lite_ultima::TextLine(draw, {ImVec2(row.Min.x, center.y + 7.f * scale), row.Max}, pages[index].title,
                                   ImMax(8.f, 9.f * scale), lite_colors::TextDim);
        }
        const float iconScale = index == active ? 1.25f + .26f * strength : 1.06f;
        ultima_icons::Draw(draw, pages[index].icon, center, iconScale * scale,
                           Fade(index == active ? lite_colors::TextBright : lite_colors::TextDim));
    }
    if (hovered && hit >= 0 && ImGui::GetIO().MouseSource != ImGuiMouseSource_TouchScreen)
        ImGui::SetTooltip("%s", pages[hit].title);
    if (strength > 0.f)
        lite_ultima::DrawRailTrace(draw, geometry, state.pageMotion.Position(progress), trace.to >= trace.from, strength, scale);
    if (progress < 1.f && trace.from != trace.to)
        lite_ultima::DrawImpact(draw, canvas.bounds, geometry.ItemCenter(active), scale, progress,
                               lite_ultima::ImpactKind::Navigation, trace.to < trace.from, Comic::GetTheme().comic_font);
    return progress;
}

inline void DrawHeader(State& state, const lite_ultima::Canvas& canvas)
{
    auto* draw = ImGui::GetWindowDrawList();
    const float scale = canvas.scale;
    const ImRect control = canvas.Minimize();
    lite_ultima::Wordmark(draw,
        {canvas.At(25.f, 14.f), ImVec2(ImMin(canvas.At(303.f, 0.f).x, control.Min.x - 8.f * scale), canvas.At(0.f, 46.f).y)},
        24.f * scale, scale);
    ImGui::SetCursorScreenPos(control.Min);
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton("##hide_lite", control.GetSize()));
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) {
        lite_ultima::Surface(draw, control, lite_colors::Card, lite_colors::CardBorder, scale);
        if (ImGui::GetIO().MouseSource != ImGuiMouseSource_TouchScreen)
            ImGui::SetTooltip("Minimize");
    }
    ultima_icons::Draw(draw, ultima_icons::Icon::Minimize, control.GetCenter(), scale, Fade(lite_colors::TextBright));
    if (pressed) {
        state.minimized = true;
        keyboard = false;
    }
}

inline void DrawSections(State& state, const lite_ultima::Canvas& canvas, float progress)
{
    auto* draw = ImGui::GetWindowDrawList();
    const float scale = canvas.scale;
    const float left = canvas.WorkLeft(), right = canvas.WorkRight();
    const float width = right - left;
    if (width <= 0.f)
        return;
    const auto& page = pages[static_cast<int>(state.tab)];
    const float remaining = 1.f - progress;
    const float slide = remaining * remaining * remaining;
    draw->PushClipRect(ImVec2(left - 5.f * scale, canvas.At(0, 58.f).y),
                       ImVec2(right, canvas.At(0, 157.f).y), true);
    const ImVec2 title(left + (4.f + (canvas.compact ? 19.f : 36.f) * slide) * scale,
                       canvas.At(0, 77.f).y + 7.f * slide * scale);
    lite_ultima::PageTitle(draw, title, page.heading, (canvas.compact ? 25.f : 37.f) * scale,
                           1.f - .57f * slide);
    draw->PopClipRect();

    const float y = canvas.At(0, 149.f).y;
    draw->AddLine(ImVec2(left, y), ImVec2(right, y), Fade(lite_colors::CardBorder), scale);
    draw->AddLine(ImVec2(left, y), ImVec2(left + 38.f * scale, y), Fade(lite_colors::Accent), 1.45f * scale);
    const float strength = lite_ultima::EffectStrength(progress);
    if (strength > 0.f) {
        const float tip = ImLerp(left, right, progress);
        const float tail = ImMax(left, tip - width * .47f);
        auto tint = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
        tint.w = .56f * strength;
        const auto glow = ImGui::GetColorU32(tint);
        const auto clear = glow & ~IM_COL32_A_MASK;
        draw->AddRectFilledMultiColor(ImVec2(tail, y - 6.f * scale), ImVec2(tip, y + 6.f * scale),
                                      clear, glow, glow, clear);
        draw->AddLine(ImVec2(ImLerp(tail, tip, .62f), y), ImVec2(tip, y),
                      ImGui::GetColorU32(ImVec4(1.f, .78f, .82f, strength)), 2.8f * scale);
    }
    int count = 0;
    const char* const* labels = Sections(state.tab, count);
    state.section = ImClamp(state.section, 0, count - 1);
    if (count <= 1)
        return;
    const float pitch = ImMin(142.f * scale, (width + 5.f * scale) / count);
    const float height = 26.f * scale;
    for (int index = 0; index < count; ++index) {
        const ImVec2 pos(left + pitch * index, canvas.At(0, 114.f).y);
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(index);
        if (lite_widgets::Tap(ImGui::InvisibleButton("##section", {ImMax(1.f, pitch - 5.f * scale), height}))) {
            state.impact = {};
            state.section = index;
            keyboard = false;
        }
        const bool active = index == state.section;
        const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        lite_ultima::Surface(draw, rect, active ? Comic::GetTheme().accent_soft : lite_colors::Bg,
                             active || ImGui::IsItemHovered() ? lite_colors::Accent : lite_colors::CardBorder, scale);
        lite_ultima::TextLine(draw, rect, labels[index], 12.f * scale,
                               active ? lite_colors::TextBright : lite_colors::TextDim);
        ImGui::RenderNavHighlight(rect, GImGui->LastItemData.ID);
        ImGui::PopID();
    }
}

inline void DrawFooter(const View& view, const lite_ultima::Canvas& canvas)
{
    auto *draw = ImGui::GetWindowDrawList();
    const float scale = canvas.scale;
    const float y = canvas.FooterY();
    const float mid = canvas.bounds.GetCenter().x;
    const ImRect summary(canvas.bounds.Min + ImVec2(35.f * scale, y - canvas.bounds.Min.y + 8.f * scale),
                         ImVec2(mid - 20.f * scale, canvas.bounds.Max.y - 10.f * scale));
    lite_ultima::TextLine(draw, summary, "SESSION / ACTIVE", 10.f * scale, lite_colors::TextDim, 0.f);
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    char text[64]{};
    if (canvas.compact)
        std::snprintf(text, sizeof(text), "%.0f FPS", view.fps);
    else
        std::snprintf(text, sizeof(text), "%.0f FPS   /   %.0f x %.0f", view.fps, display.x, display.y);
    const ImRect metrics(ImVec2(mid + 21.f * scale, summary.Min.y),
                         ImVec2(canvas.bounds.Max.x - 34.f * scale, summary.Max.y));
    lite_ultima::TextLine(draw, metrics, text, 10.f * scale, lite_colors::TextDim, 1.f);
}

inline void StatusPanel(const View& view, bool home, bool compact, bool playVideo)
{
    using ultima_icons::Icon;
    const float scale = lite_widgets::scale;
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const float rows = (home ? 3.f : 4.f) * (30.f * scale + ImGui::GetStyle().ItemSpacing.y);
    const float videoHeight = ImMin((compact ? 94.f : 142.f) * scale,
        available.y - rows - ImGui::GetStyle().ItemSpacing.y);
    if (available.x > 12.f * scale && videoHeight >= 32.f * scale) {
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const ImVec2 size(available.x, videoHeight);
        ImGui::Dummy(size);
        if (ImGui::IsItemVisible()) {
            const auto frame = playVideo && view.sessionVideo ? view.sessionVideo() : lite_video::Frame{};
            lite_ultima::SessionGraphic(ImGui::GetWindowDrawList(), {origin, origin + size}, scale, frame);
        }
    }
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "%.0f FPS", view.fps);
    lite_widgets::InfoRow(Icon::Display, "Framerate", buffer, lite_colors::TextBright);
    std::snprintf(buffer, sizeof(buffer), "%02llu:%02llu:%02llu",
        static_cast<unsigned long long>(view.uptime / 3600),
        static_cast<unsigned long long>(view.uptime / 60 % 60),
        static_cast<unsigned long long>(view.uptime % 60));
    lite_widgets::InfoRow(Icon::Clock, "Uptime", buffer, lite_colors::TextBright);
    if (home) {
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        std::snprintf(buffer, sizeof(buffer), "%.0f x %.0f", display.x, display.y);
        lite_widgets::InfoRow(Icon::Display, "Display", buffer, lite_colors::TextBright);
    } else {
        lite_widgets::InfoRow(Icon::Lock, "Plan", view.plan && *view.plan ? view.plan : "Free", lite_colors::Accent);
        lite_widgets::InfoRow(Icon::Clock, "Expires", view.expiry && *view.expiry ? view.expiry : "No active license",
                              lite_colors::Text);
    }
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
    PreparePlacement(state,view);
    const auto layout = MenuLayout(state,ImGui::GetIO().DisplaySize);
    lite_widgets::scale = layout.scale;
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
    if (!view.ready || state.minimized)
        state.pageMotion = {};
    const bool effects = view.ready && view.interactive && !state.minimized && state.menuEffects && !view.startup.reducedMotion;
#if defined(ETHNIR_LITE) && ETHNIR_LITE
    lite_keyboard::effectsEnabled = state.menuEffects;
#endif
    if (!effects) {
        state.switchMotion = {};
        state.impact = {};
    }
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

    Theme();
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
        lite_ultima::DrawCanvas(draw, canvas);
        DrawHeader(state, canvas);
        const float effectProgress = DrawNavigation(state, canvas, effects && !state.minimized);
        DrawSections(state, canvas, effectProgress);
        DrawFooter(view, canvas);
        draw->PopClipRect();

        const ImVec2 contentPos(canvas.WorkLeft(), canvas.At(0.f, 164.f).y);
        const ImVec2 contentSize(ImMax(1.f, canvas.WorkRight() - contentPos.x),
                                 ImMax(1.f, canvas.FooterY() - 10.f * scale - contentPos.y));
        ImGui::SetCursorScreenPos(contentPos);
        ImGui::BeginChild("##content", contentSize, false,
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
        lite_widgets::SetFontScale();
        auto* const previousMotion = lite_widgets::switchMotion;
        auto* const previousImpact = lite_widgets::activeImpact;
        lite_widgets::switchMotion = effects && !state.minimized ? &state.switchMotion : nullptr;
        lite_widgets::activeImpact = effects && !state.minimized ? &state.impact : nullptr;
        const bool home = state.tab == Tab::Home;
        const bool playVideo = view.interactive && !state.minimized && !view.startup.reducedMotion;
        const float cardHeight = ImMax(home ? 216.f * scale : 1.f, ImGui::GetContentRegionAvail().y);
        const bool skins=state.tab==Tab::Skins;
        const bool skinLibrary=skins && state.section==2;
        const float topHeight=cardHeight;
        const auto fit=[&](float){return topHeight;};
        const float sideHeight=layout.narrow?(home ? 286.f : 326.f)*scale:topHeight;
        const float cardGap=12.f*scale;
        const int columns=layout.narrow || skinLibrary?1:2;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0,0));
        if (ImGui::BeginTable("##cards", columns, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Controls", ImGuiTableColumnFlags_WidthStretch, 1.20f);
            if(columns>1) ImGui::TableSetupColumn("Session",ImGuiTableColumnFlags_WidthStretch,1.f);
            switch (state.tab) {
                case Tab::Home: {
                    float musicHeight = topHeight;
                    if (layout.narrow) {
                        const float remaining = topHeight - sideHeight - ImGui::GetStyle().ItemSpacing.y;
                        musicHeight = state.music ? ImMax(270.f * scale, remaining) : 248.f * scale;
                    }
                    Panel("music", "", musicHeight, [&] {
                        lite_ultima::HomeBanner(view.plan && *view.plan ? view.plan : "Free",
                                                view.expiry && *view.expiry ? view.expiry : "No active license", scale);
                        ImGui::Dummy({0.f, 8.f * scale});
                        lite_widgets::Checkbox("Music player",&state.music);
                        if (state.music && view.music) view.music();
                        else ImGui::TextWrapped("Enable to browse local or Cloud songs.");
                    });
                    break;
                }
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
                    if (state.section == 0) Panel("aimbot", "Aimbot", fit(340), [&] {
                        lite_widgets::Checkbox("Aimbot 360",&Config.Aim.Aimbot360);
                        lite_widgets::Checkbox("Silent Aim",&Config.Aim.AimSilent);
                        static const char* silentWeapons[]{"All Weapons","Shotguns Only","Launchers Only"};
                        int silentWeapon=static_cast<int>(Config.Aim.SilentAimWeaponFilter);
                        Combo("Silent Aim Weapons",silentWeapon,silentWeapons,3);
                        Config.Aim.SilentAimWeaponFilter=static_cast<ESilentAimWeapon>(silentWeapon);
                        if (Config.Aim.AimSilent && Config.Aim.SilentAimWeaponFilter != SilentAimShotgunsOnly)
                            lite_widgets::Checkbox("Launcher Prediction",&Config.Aim.LauncherPrediction);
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
                    if (state.section == 0) Panel("blueprints", "Blueprints", fit(330), [] { memory_tab::Blueprints(); });
                    else if (state.section==1) Panel("category", "Category", fit(540), [&] {
                        static const char* categories[]{"Character","Watch","Deadbox","Plane","Weapon","Camo","Snowboard"};
                        Combo("Skin category",state.skinCategory,categories,7);
                        ImGui::Separator();
                        ImGui::TextUnformatted("Profile display");
                        lite_widgets::Checkbox("Display name",&Config.ProfileVisual.nameEnabled);
                        if (Config.ProfileVisual.nameEnabled)
                            Input("Custom name",Config.ProfileVisual.displayName,sizeof(Config.ProfileVisual.displayName));
                        lite_widgets::Checkbox("Rank display",&Config.ProfileVisual.rankEnabled);
                        if (Config.ProfileVisual.rankEnabled) {
                            static const char* tiers[]{"Rookie","Veteran","Elite","Pro","Master","Grandmaster","Legendary"};
                            static const char* modes[]{"Multiplayer","Battle Royale"};
                            Config.ProfileVisual.rankTier=profile_visual::ClampTier(Config.ProfileVisual.rankTier);
                            Config.ProfileVisual.rankMode=profile_visual::ClampMode(Config.ProfileVisual.rankMode);
                            Combo("Rank tier",Config.ProfileVisual.rankTier,tiers,7);
                            Combo("Rank mode",Config.ProfileVisual.rankMode,modes,2);
                            Input("Exact rank points",Config.ProfileVisual.rankPoints,
                                  sizeof(Config.ProfileVisual.rankPoints),ImGuiInputTextFlags_CharsDecimal);
                            lite_widgets::Checkbox("Simulate #1 placement",&Config.ProfileVisual.topRankEnabled);
                            if (Config.ProfileVisual.rankTier == 6) {
                                const bool tenK=profile_visual::EmblemFor(6,
                                    profile_visual::ParsePoints(Config.ProfileVisual.rankPoints)) ==
                                    profile_visual::LegendaryEmblem::TenThousand;
                                ImGui::TextDisabled("%s",tenK ?
                                    "10K+ Legendary emblem selected" : "Standard Legendary emblem (upgrade at 10,000)");
                            }
                        }
                        lite_widgets::Checkbox("Level display",&Config.ProfileVisual.levelEnabled);
                        if (Config.ProfileVisual.levelEnabled)
                            lite_widgets::SliderFloat("Shown level",&Config.ProfileVisual.level,1.f,500.f,"%.0f");
                        Config.ProfileVisual.level=static_cast<float>(profile_visual::ClampLevel(Config.ProfileVisual.level));
                        ImGui::Separator();
                        ImGui::TextUnformatted("Cod Points (client-side)");
                        Input("CP value",Config.ProfileVisual.cpAmount,sizeof(Config.ProfileVisual.cpAmount),
                              ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank);
                        if(Config.ProfileVisual.cpAmount[0]) {
                            std::uint64_t parsed=0;
                            if(!currency_display::Parse(Config.ProfileVisual.cpAmount,parsed))
                                ImGui::TextDisabled("Invalid CP value. Use digits only.");
                            else if(currency_display::available.load(std::memory_order_acquire))
                                ImGui::TextDisabled("CP display active. Clear field to restore.");
                            else ImGui::TextDisabled("CP text hook pending.");
                        } else ImGui::TextDisabled("Empty = native CP display.");
                        ImGui::Separator();
                        ImGui::TextUnformatted("Profile preview");
                        const ImVec2 previewOrigin=ImGui::GetCursorScreenPos();
                        const auto previewMetrics=profile_visual::PreviewFor(ImGui::GetContentRegionAvail().x);
                        ImGui::Dummy({previewMetrics.width,previewMetrics.height});
                        if (ImGui::IsItemVisible())
                            DrawProfilePreview(ImGui::GetWindowDrawList(),previewOrigin,
                                               previewMetrics.width,Config.ProfileVisual);
                        ImGui::TextDisabled("Preview only. Account, leaderboard and server data do not change.");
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
                        lite_widgets::Checkbox("Menu effects", &state.menuEffects);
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
                if (lite_widgets::BeginPanel("status", {0, sideHeight}, 0, "Session")) StatusPanel(view, home, layout.narrow, playVideo);
                lite_widgets::EndPanel();
            } else if(!skinLibrary) Panel("status", "Session", sideHeight, [&] { StatusPanel(view, home, layout.narrow, playVideo); });
            ImGui::EndTable();
        }
        lite_widgets::switchMotion = previousMotion;
        lite_widgets::activeImpact = previousImpact;
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();
        if (effects && state.menuEffects && !state.minimized && !keyboard &&
            state.visibility >= 1.f && view.startup.reveal >= 1.f && state.impact.item != 0) {
            const float progress = state.impact.Progress(ImGui::GetTime());
            if (progress < 1.f)
                lite_ultima::DrawImpact(ImGui::GetForegroundDrawList(), canvas.bounds, state.impact.center,
                    state.impact.scale, progress, state.impact.kind, state.impact.reversed, view.titleFont);
            else
                state.impact = {};
        }
        if (view.startup.reveal < 1.f || state.visibility<1.f) for (auto* window : GImGui->Windows) {
            if (!window->Active) continue;
            const char* root=window->RootWindow->Name;
            if (std::strcmp(root, "SHAI##menu")) continue;
            if(state.visibility<1.f) for(auto& command:window->DrawList->CmdBuffer)
                command.ClipRect.w=ImMin(command.ClipRect.w,window->RootWindow->Pos.y+window->RootWindow->Size.y*Comic::Detail::Ease(state.visibility));
            for (auto& vertex : window->DrawList->VtxBuffer) {
                const unsigned alpha = static_cast<unsigned>((vertex.col>>24)*view.startup.reveal*state.visibility);
                vertex.col = (vertex.col&0x00ffffffu)|(alpha<<24);
            }
        }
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
        value.EspStyle!=EspStyleTarget::EspStyleNone;
}
}

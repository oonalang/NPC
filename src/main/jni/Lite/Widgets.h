#pragma once
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../ImGui/imgui_internal.h"
#include "../ImGui/TouchScroll.h"
#include "Colors.h"
#include "Sakuga.h"
#include "ComicWidgets.h"
#include "Ultima.h"
#include "UltimaImpact.h"
#include "UltimaMotion.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace lite_widgets {
inline float scale = 1.f;
inline lite_ultima::SwitchMotion* switchMotion = nullptr;
inline lite_ultima::Impact* activeImpact = nullptr;
inline bool Tap(bool pressed) {
    return pressed && (!custom::touch::Applies() || custom::touch::Tap());
}
inline bool SliderInput(ImGuiID id, bool active) {
    custom::touch::OwnSlider(id);
    const bool finishing = custom::touch::Horizontal() && custom::touch::gesture.released &&
        GImGui->ActiveIdPreviousFrame == id;
    return (active && !custom::touch::Suppressed()) || finishing ||
        (custom::touch::Tap() && ImGui::IsItemHovered());
}
inline void ConfigureComic() {
    auto& theme = Comic::GetTheme();
    theme.scale = scale;
    theme.accept_tap = Tap;
    theme.allow_slider = SliderInput;
}
inline void SetFontScale() {
    const auto* parent = ImGui::GetCurrentWindow()->ParentWindow;
    ImGui::SetWindowFontScale(scale / (parent ? parent->FontWindowScale : 1.f));
    ConfigureComic();
}
inline ImU32 Fade(ImU32 color) {
    return ImGui::GetColorU32(color);
}

inline void PlayImpact(ImGuiID item, ImVec2 center, lite_ultima::ImpactKind kind, bool reversed = false)
{
    if (activeImpact)
        *activeImpact = {item, center, scale, ImGui::GetTime(), kind, reversed};
}

inline float ImpactProgress(ImGuiID item)
{
    return activeImpact && activeImpact->item == item ? activeImpact->Progress(ImGui::GetTime()) : 1.f;
}

inline bool Checkbox(const char* label, bool* value)
{
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    const auto id = ImGui::GetID(label);
    const float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    ImGui::BeginDisabled(value == nullptr);
    const bool pressed = Tap(ImGui::InvisibleButton(label, {width, 56.f * scale}));
    const bool changed = pressed && value;
    if (changed) {
        *value = !*value;
        ImGui::MarkItemEdited(id);
    }
    if (ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        const ImRect row(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        const float y=row.GetCenter().y;
        const float right=row.Max.x-4.f*scale;
        const bool on=value && *value;
        const ImRect track(ImVec2(right-56.f*scale,y-15.f*scale),ImVec2(right,y+15.f*scale));
        draw->AddLine({row.Min.x,row.Max.y},{row.Max.x,row.Max.y},Fade(lite_colors::CardBorder),scale);
        draw->AddRectFilled(track.Min,track.Max,Fade(on?lite_colors::Accent:IM_COL32(49,51,56,255)),8.f*scale);
        const float x=on?track.Max.x-26.f*scale:track.Min.x+4.f*scale;
        draw->AddRectFilled({x,y-11.f*scale},{x+22.f*scale,y+11.f*scale},
            Fade(on?lite_colors::Bg:lite_colors::TextDim),5.f*scale);
        if(on) {
            draw->AddLine({x+6.f*scale,y},{x+10.f*scale,y+4.f*scale},Fade(lite_colors::Accent),1.8f*scale);
            draw->AddLine({x+10.f*scale,y+4.f*scale},{x+17.f*scale,y-5.f*scale},Fade(lite_colors::Accent),1.8f*scale);
        }
        lite_ultima::TextLine(draw,{ImVec2(track.Min.x-49.f*scale,row.Min.y),ImVec2(track.Min.x-10.f*scale,row.Max.y)},
            on?"ON":"OFF",12.f*scale,on?lite_colors::Accent:lite_colors::TextDim,1.f);
        lite_ultima::TextLine(draw,{row.Min,ImVec2(track.Min.x-59.f*scale,row.Max.y)},
            label,19.f*scale,lite_colors::Text,0.f);
        ImGui::RenderNavHighlight(row,id);
    }
    ImGui::EndDisabled();
    return changed;
}

inline bool SliderFloat(const char* label, float* value, float minimum, float maximum, const char* format,
                        bool* editRequested = nullptr, const char* editText = nullptr, bool editing = false)
{
    if (editRequested)
        *editRequested = false;
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    const ImGuiID id = ImGui::GetID(label);
    const bool valid = value && std::isfinite(minimum) && std::isfinite(maximum) && maximum > minimum;
    const float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    ImGui::BeginDisabled(!valid);
    const bool pressed = ImGui::InvisibleButton(label, {width, 76.f * scale});
    const bool active = ImGui::IsItemActive();
    const ImRect card(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float inset = ImMin(12.f * scale, width * .18f);
    const float valueWidth = ImMin(96.f * scale, width * .34f);
    const ImRect tag(ImVec2(card.Max.x - valueWidth, card.Min.y), ImVec2(card.Max.x,card.Min.y+30.f*scale));
    bool tagHeld = false;
    if (editRequested) {
        const auto key = ImHashStr("##number_edit", 0, id);
        auto *storage = ImGui::GetStateStorage();
        if (ImGui::IsItemActivated())
            storage->SetBool(key, tag.Contains(ImGui::GetIO().MousePos));
        tagHeld = storage->GetBool(key);
        *editRequested = valid && tagHeld && Tap(pressed) && tag.Contains(ImGui::GetIO().MousePos);
        if (ImGui::IsMouseReleased(0) || (!active && !ImGui::GetIO().MouseDown[0]))
            storage->SetBool(key, false);
    }

    const float left = card.Min.x + inset;
    const float right = ImMax(left + 1.f, card.Max.x - inset);
    const float y = card.Min.y + 53.f * scale;
    const double range = double(maximum) - minimum;
    float amount = valid && std::isfinite(*value) ? ImClamp(float((double(*value) - minimum) / range), 0.f, 1.f) : 0.f;
    bool changed = false;
    if (valid && !tagHeld && !editing && SliderInput(id, active)) {
        const auto &io = ImGui::GetIO();
        if (io.MouseDown[0] || ImGui::IsMouseReleased(0)) {
            amount = ImClamp((io.MousePos.x - left) / (right - left), 0.f, 1.f);
        } else if (GImGui->ActiveIdSource != ImGuiInputSource_Mouse) {
            const float step = io.KeyShift ? .1f : .01f;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) amount = ImMin(1.f, amount + step);
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) amount = ImMax(0.f, amount - step);
        }
        const float next = float(double(minimum) + range * amount);
        if (*value != next) {
            *value = next;
            changed = true;
            ImGui::MarkItemEdited(id);
        }
    }
    if (ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        char text[48]{};
        std::snprintf(text,sizeof(text),format?format:"%.2f",double(valid && std::isfinite(*value)?*value:minimum));
        const ImRect title(card.Min,ImVec2(card.Max.x,card.Min.y+30.f*scale));
        const ImRect valueTag(ImVec2(card.Max.x-valueWidth,card.Min.y),ImVec2(card.Max.x,card.Min.y+30.f*scale));
        draw->AddRectFilled(valueTag.Min,valueTag.Max,Fade(editing?Comic::GetTheme().accent_soft:lite_colors::Card),7.f*scale);
        lite_ultima::TextLine(draw,{title.Min,ImVec2(valueTag.Min.x-12.f*scale,title.Max.y)},label,19.f*scale,lite_colors::Text,0.f);
        lite_ultima::TextLine(draw,valueTag,editText?editText:text,17.f*scale,editing?lite_colors::Accent:lite_colors::TextBright);
        draw->AddLine({left,y},{right,y},Fade(lite_colors::SliderTrack),6.f*scale);
        const float marker=ImLerp(left,right,amount);
        if(marker>left)draw->AddLine({left,y},{marker,y},Fade(lite_colors::Accent),6.f*scale);
        const float radius=8.f*scale;
        const ImVec2 diamond[]={{marker,y-radius},{marker+radius,y},{marker,y+radius},{marker-radius,y}};
        draw->AddConvexPolyFilled(diamond,4,Fade(lite_colors::TextBright));
        draw->AddCircleFilled({marker,y},2.f*scale,Fade(lite_colors::Accent),8);
        draw->AddLine({card.Min.x,card.Max.y},{card.Max.x,card.Max.y},Fade(lite_colors::CardBorder),scale);
        ImGui::RenderNavHighlight(card,id);
    }
    ImGui::EndDisabled();
    return changed;
}

inline bool Button(const char* label, ImVec2 size, bool selected = false)
{
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = 46.f * scale;
    const bool pressed = Tap(ImGui::InvisibleButton(label, size));
    if(ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        const ImRect rect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        const bool hot=selected || ImGui::IsItemHovered() || ImGui::IsItemActive();
        draw->AddRectFilled(rect.Min,rect.Max,Fade(hot?Comic::GetTheme().accent_soft:lite_colors::Card),9.f*scale);
        draw->AddRectFilled(rect.Min,ImVec2(rect.Min.x+3.f*scale,rect.Max.y),Fade(hot?lite_colors::Accent:lite_colors::CardBorder),1.5f*scale);
        lite_ultima::TextLine(draw,{rect.Min+ImVec2(12.f*scale,0),rect.Max-ImVec2(12.f*scale,0)},label,18.f*scale,
            selected?lite_colors::Accent:lite_colors::TextBright);
        ImGui::RenderNavHighlight(rect,GImGui->LastItemData.ID);
    }
    return pressed;
}

inline bool InputText(const char* label, char* buffer, std::size_t capacity,
                      ImVec2 size = {0, 0}, ImGuiInputTextFlags flags = 0, const char* hint = "Search")
{
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    if (size.x <= 0.f) size.x = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    if (size.y <= 0.f) size.y = 48.f * scale;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool focused = GImGui->ActiveId == ImGui::GetID(label);
    auto* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(pos,pos+size,Fade(lite_colors::Card),9.f*scale);
    draw->AddLine(pos+ImVec2(12.f*scale,size.y-1.f*scale),pos+ImVec2(size.x-12.f*scale,size.y-1.f*scale),
        Fade(focused?lite_colors::Accent:lite_colors::CardBorder),(focused?2.f:1.f)*scale);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, 0);
    ImGui::PushStyleColor(ImGuiCol_Border, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.f * scale, ImMax(2.f, (size.y - ImGui::GetFontSize()) * .5f)));
    ImGui::SetNextItemWidth(size.x);
    const bool changed = ImGui::InputTextWithHint(label, hint, buffer, capacity, flags);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    return changed;
}

inline bool AccentSwatch(ImU32 color, bool selected)
{
    const ImVec2 size(37.f * scale, 35.f * scale);
    const bool pressed = Tap(ImGui::InvisibleButton("##palette_swatch", size));
    const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    auto *draw = ImGui::GetWindowDrawList();
    lite_ultima::Surface(draw, {rect.Min, rect.Max - ImVec2(5.f * scale, 0.f)}, lite_colors::Card,
                         selected ? color : lite_colors::CardBorder, scale);
    draw->AddCircleFilled(rect.GetCenter() - ImVec2(2.5f * scale, 0.f), 7.f * scale, Fade(color), 18);
    if (pressed)
        Comic::SetAccent(color);
    return pressed;
}

inline void InfoRow(ultima_icons::Icon icon, const char* label, const char* value, ImU32 color)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float height = 30.f * scale;
    ImGui::Dummy({width, height});
    if (!ImGui::IsItemVisible())
        return;
    auto *draw = ImGui::GetWindowDrawList();
    const float split = pos.x + width * .51f;
    ultima_icons::Draw(draw, icon, pos + ImVec2(8.f * scale, height * .5f), .66f * scale, Fade(lite_colors::Accent));
    lite_ultima::TextLine(draw, {pos + ImVec2(23.f * scale, 0.f), ImVec2(split, pos.y + height)},
                           label, 12.f * scale, lite_colors::TextDim, 0.f);
    lite_ultima::TextLine(draw, {ImVec2(split + 4.f * scale, pos.y), pos + ImVec2(width, height)},
                           value, 12.f * scale, color, 1.f);
    draw->AddLine(pos + ImVec2(0.f, height), pos + ImVec2(width, height), Fade(lite_colors::CardBorder), scale);
}
inline bool BeginPanel(const char* name, ImVec2 size, ImGuiWindowFlags flags = 0, const char* title = nullptr) {
    ConfigureComic();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.f, 12.f) * scale);
    const bool visible = ImGui::BeginChild(name, size, false, flags | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
    SetFontScale();
    auto* window = ImGui::GetCurrentWindow();
    auto* draw = window->DrawList;
    const char* header = title ? title : name;
    if (*header && ImGui::FindRenderedTextEnd(header) > header) {
        const auto origin = ImGui::GetCursorScreenPos();
        const float available = ImGui::GetContentRegionAvail().x;
        const float fs=18.f*scale;
        auto* font=Comic::GetTheme().bold_font?Comic::GetTheme().bold_font:ImGui::GetFont();
        draw->AddText(font,fs,origin,Fade(lite_colors::TextDim),header,ImGui::FindRenderedTextEnd(header));
        ImGui::Dummy({0,30.f*scale});
    }
    return visible;
}
inline void EndPanel() { ImGui::EndChild(); ImGui::PopStyleVar(); }
}


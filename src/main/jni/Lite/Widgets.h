#pragma once
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../ImGui/imgui_internal.h"
#include "../ImGui/TouchScroll.h"
#include "Colors.h"
#include "Sakuga.h"
#include "ComicWidgets.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace lite_widgets {
inline float scale = 1.f;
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

inline bool Checkbox(const char* label, bool* value) {
    ConfigureComic();
    return Comic::ComicToggle(label, value);
}
inline bool SliderFloat(const char* label, float* value, float minimum, float maximum, const char* format) {
    ConfigureComic();
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    const bool changed = Comic::FancySlider(label, value, minimum, maximum, format);
    ImGui::PopItemWidth();
    return changed;
}
inline bool Button(const char* label, ImVec2 size) {
    ConfigureComic();
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = 38.f * scale;
    const bool clicked = Tap(ImGui::InvisibleButton(label, size));
    if (!ImGui::IsItemVisible()) return clicked;
    const bool held = ImGui::IsItemActive();
    auto* draw = ImGui::GetWindowDrawList();
    const auto id = GImGui->LastItemData.ID;
    if (clicked) Comic::Detail::ImpactStart(id);
    const ImRect rect = Comic::Detail::PressPose(
        Comic::Detail::Shift({ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}, 0, held ? scale : 0),id,held);
    const auto& theme = Comic::GetTheme();
    const ImU32 color = Comic::Detail::AnimateColor(id, 10,
        ImGui::IsItemHovered() || held ? theme.accent_soft : theme.bg_control);
    Comic::Detail::Frame(draw, rect, Comic::Detail::Darken(color, held ? .25f : 0.f),
        ImGui::IsItemHovered() || held ? theme.accent : 0);
    Comic::Detail::Lettering(draw, {rect.Min + ImVec2(8, 0) * scale, rect.Max - ImVec2(8, 0) * scale},
        label, 16, theme.text);
    Comic::Detail::Impact(draw, rect, id);
    Comic::Detail::Focus(draw, rect, id);
    if (clicked) ImGui::MarkItemEdited(id);
    return clicked;
}
inline void InfoRow(const char* label, const char* value, ImU32 color) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float rowHeight = 26.f * scale;
    ImGui::Dummy({width, rowHeight});
    if (!ImGui::IsItemVisible()) return;
    auto* draw = ImGui::GetWindowDrawList();
    const float split = pos.x + ImMin(width * .34f, 90.f * scale);
    Comic::Detail::Text(draw, {pos, {split, pos.y + rowHeight}}, label, lite_colors::TextDim, 14);
    const auto measured = Comic::Detail::Measure(value, 14.f * scale);
    const float room=ImMax(1.f,pos.x+width-split-4.f*scale);
    const float fontSize=14.f*ImMin(1.f,room/ImMax(1.f,measured.x+scale));
    const float textX=ImMax(split+4.f*scale,pos.x+width-measured.x*(fontSize/14.f)-scale);
    Comic::Detail::Text(draw,{{textX,pos.y},{pos.x+width,pos.y+rowHeight}},value,color,fontSize,true);
    draw->AddLine({pos.x, pos.y + rowHeight}, {pos.x + width, pos.y + rowHeight}, Fade(lite_colors::Divider), scale);
}
inline bool BeginPanel(const char* name, ImVec2 size, ImGuiWindowFlags flags = 0, const char* title = nullptr) {
    ConfigureComic();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.f, 12.f) * scale);
    const bool visible = ImGui::BeginChild(name, size, false, flags | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
    SetFontScale();
    auto* window = ImGui::GetCurrentWindow();
    auto* draw = window->DrawList;
    const ImRect panel(window->Pos,window->Pos+window->Size);
    draw->PushClipRect(window->OuterRectClipped.Min,window->OuterRectClipped.Max,false);
    const float cut=ImMin(17.f*scale,ImMin(panel.GetWidth(),panel.GetHeight())*.15f);
    const ImVec2 points[]={{panel.Min.x,panel.Min.y},{panel.Max.x,panel.Min.y},{panel.Max.x,panel.Max.y-cut},
        {panel.Max.x-cut,panel.Max.y},{panel.Min.x,panel.Max.y}};
    draw->AddConvexPolyFilled(points,5,ImGui::GetColorU32(lite_colors::Card,.88f));
    draw->AddPolyline(points,5,Fade(lite_colors::Ink),ImDrawFlags_Closed,1.5f*scale);
    draw->PopClipRect();
    const char* header = title ? title : name;
    if (*header && ImGui::FindRenderedTextEnd(header) > header) {
        const auto origin = ImGui::GetCursorScreenPos();
        const float available = ImGui::GetContentRegionAvail().x;
        Comic::Detail::Caption(draw,origin,header,available);
        draw->AddLine(origin+ImVec2(0,31)*scale,origin+ImVec2(available,31*scale),Fade(lite_colors::Ink),1.3f*scale);
        ImGui::Dummy({0,37.f*scale});
    }
    return visible;
}
inline void EndPanel() { ImGui::EndChild(); ImGui::PopStyleVar(); }
}

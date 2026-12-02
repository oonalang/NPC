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
#include <cctype>

namespace lite_widgets {
inline float scale = 1.f;
inline const char* search = "";
inline void SetSearch(const char* value) { search = value ? value : ""; }
inline bool MatchesSearch(const char* label) {
    if (!*search) return true;
    const char* end = ImGui::FindRenderedTextEnd(label);
    for (const char* start = label; start < end; ++start) {
        const char* text = start;
        const char* query = search;
        while (*query && text < end && std::tolower(static_cast<unsigned char>(*text)) ==
                std::tolower(static_cast<unsigned char>(*query))) { ++text; ++query; }
        if (!*query) return true;
    }
    return false;
}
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
    if (!MatchesSearch(label)) return false;
    ConfigureComic();
    return Comic::ComicToggle(label, value);
}
inline bool SliderFloat(const char* label, float* value, float minimum, float maximum, const char* format) {
    if (!MatchesSearch(label)) return false;
    ConfigureComic();
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    const bool changed = Comic::FancySlider(label, value, minimum, maximum, format);
    ImGui::PopItemWidth();
    return changed;
}
inline bool Button(const char* label, ImVec2 size) {
    if (!MatchesSearch(label)) return false;
    ConfigureComic();
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = 38.f * scale;
    const bool clicked = Tap(ImGui::InvisibleButton(label, size));
    if (!ImGui::IsItemVisible()) return clicked;
    const bool held = ImGui::IsItemActive();
    auto* draw = ImGui::GetWindowDrawList();
    const auto id = GImGui->LastItemData.ID;
    const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const auto& theme = Comic::GetTheme();
    const ImU32 color = Comic::Detail::AnimateColor(id, 10,
        ImGui::IsItemHovered() || held ? theme.accent_soft : theme.bg_control);
    Comic::Detail::Frame(draw, rect, Comic::Detail::Darken(color, held ? .25f : 0.f),
        ImGui::IsItemHovered() || held ? theme.accent : 0);
    Comic::Detail::Text(draw, {rect.Min + ImVec2(8, 0) * scale, rect.Max - ImVec2(8, 0) * scale},
        label, theme.text, 17, true, true);
    Comic::Detail::Focus(draw, rect, id);
    if (clicked) ImGui::MarkItemEdited(id);
    return clicked;
}
inline void InfoRow(const char* label, const char* value, ImU32 color) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float rowHeight = 30.f * scale;
    ImGui::Dummy({width, rowHeight});
    if (!ImGui::IsItemVisible()) return;
    auto* draw = ImGui::GetWindowDrawList();
    const float split = pos.x + ImMin(width * .45f, 100.f * scale);
    Comic::Detail::Text(draw, {pos, {split, pos.y + rowHeight}}, label, lite_colors::TextDim, 14);
    const auto measured = Comic::Detail::Measure(value, 14.f * scale);
    const float textX = ImMax(split + 4.f * scale, pos.x + width - measured.x);
    Comic::Detail::Text(draw, {{textX, pos.y}, {pos.x + width, pos.y + rowHeight}}, value, color, 14, true);
    draw->AddLine({pos.x, pos.y + rowHeight}, {pos.x + width, pos.y + rowHeight}, Fade(lite_colors::Divider), scale);
}
inline bool BeginPanel(const char* name, ImVec2 size, ImGuiWindowFlags flags = 0, const char* title = nullptr) {
    ConfigureComic();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.f, 12.f) * scale);
    const bool visible = ImGui::BeginChild(name, size, false, flags | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysUseWindowPadding);
    SetFontScale();
    auto* window = ImGui::GetCurrentWindow();
    auto* draw = window->DrawList;
    (void)title;
    const ImRect bounds(window->Pos,window->Pos+window->Size);
    draw->PushClipRect(bounds.Min,bounds.Max,false);
    draw->AddRectFilled(bounds.Min,bounds.Max,Fade(lite_colors::Card),10.f*scale);
    draw->AddRect(bounds.Min+ImVec2(.5f,.5f),bounds.Max-ImVec2(.5f,.5f),Fade(lite_colors::CardBorder),10.f*scale);
    draw->PopClipRect();
    return visible;
}
inline void EndPanel() { ImGui::EndChild(); ImGui::PopStyleVar(); }
}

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
    const bool pressed = Tap(ImGui::InvisibleButton(label, {width, 44.f * scale}));
    const bool changed = pressed && value;
    if (changed) {
        *value = !*value;
        ImGui::MarkItemEdited(id);
    }
    if (ImGui::IsItemVisible()) {
        auto *draw = ImGui::GetWindowDrawList();
        const ImRect bounds(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const bool hot = ImGui::IsItemHovered();
        const float trackWidth = ImMin(width * .34f, 42.f * scale);
        const float radius = ImMin(trackWidth * .22f, 8.5f * scale);
        const bool on = value && *value;
        if (changed) {
            const float end = bounds.Max.x - 11.f * scale - (on ? radius : trackWidth - radius);
            PlayImpact(id, ImVec2(end, bounds.GetCenter().y), lite_ultima::ImpactKind::Toggle, !on);
        }
        const float progress = ImpactProgress(id);
        const bool flash = progress < .082f;
        const ImRect card = lite_ultima::ImpactPose(bounds, activeImpact && ImGui::IsItemActive(), progress, scale);
        const ImU32 background = flash ? lite_colors::TextBright : hot ? lite_colors::Card : lite_colors::Rail;
        lite_ultima::Surface(draw, card, background,
                             flash ? lite_colors::Accent : hot ? lite_colors::TextDim : lite_colors::CardBorder, scale);
        const float right = card.Max.x - 11.f * scale;
        const float y = card.GetCenter().y;
        const float left = right - trackWidth;
        float position = on ? 1.f : 0.f;
        if (switchMotion && (changed || switchMotion->id == id))
            position = switchMotion->Position(id, on, changed, ImGui::GetTime());
        const bool moving = position > 0.f && position < 1.f;
        const ImU32 fill = moving ? Comic::Detail::Mix(lite_colors::ToggleOff, lite_colors::Accent, position) :
                                   position == 1.f ? lite_colors::Accent : lite_colors::ToggleOff;
        draw->AddRectFilled(ImVec2(left, y - radius), ImVec2(right, y + radius), Fade(fill), radius);
        const float knob = ImLerp(left + radius, right - radius, position);
        if (moving) {
            const float speed = 4.f * position * (1.f - position);
            const float tail = knob + (on ? -1.f : 1.f) * trackWidth * .52f * speed;
            draw->AddRectFilled(ImVec2(ImMin(tail, knob), y - radius * .63f),
                                ImVec2(ImMax(tail, knob), y + radius * .63f),
                                lite_ultima::ImpactInk(lite_colors::TextBright, speed * .86f), radius);
        }
        draw->AddCircleFilled(ImVec2(knob, y), ImMax(.5f, radius - 1.8f * scale),
                              Fade(position > .5f ? lite_colors::TextBright : lite_colors::TextDim), 20);
        lite_ultima::TextLine(draw, {card.Min + ImVec2(12.f * scale, 0.f), ImVec2(left - 7.f * scale, card.Max.y)},
                               label, 14.f * scale, flash ? lite_colors::Ink : lite_colors::Text, 0.f);
        ImGui::RenderNavHighlight(bounds, id);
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
    const bool pressed = ImGui::InvisibleButton(label, {width, 61.f * scale});
    const bool active = ImGui::IsItemActive();
    const ImRect card(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float inset = ImMin(12.f * scale, width * .18f);
    const float valueWidth = ImMin(72.f * scale, width * .34f);
    const ImRect tag(ImVec2(card.Max.x - valueWidth, card.Min.y + 31.f * scale), card.Max - ImVec2(5.f, 5.f) * scale);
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
    const float right = ImMax(left + 1.f, card.Max.x - inset - (editRequested ? valueWidth : 0.f));
    const float y = card.Min.y + 43.f * scale;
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
        auto *draw = ImGui::GetWindowDrawList();
        lite_ultima::Surface(draw, card, lite_colors::Rail, lite_colors::CardBorder, scale);
        char text[48]{};
        std::snprintf(text, sizeof(text), format ? format : "%.2f",
                      double(valid && std::isfinite(*value) ? *value : minimum));
        const ImRect title(card.Min + ImVec2(inset, 3.f * scale),
                           ImVec2(card.Max.x - inset, card.Min.y + 29.f * scale));
        lite_ultima::TextLine(draw, {title.Min, ImVec2(title.Max.x - (editRequested ? 0.f : valueWidth), title.Max.y)},
                               label, 14.f * scale, lite_colors::Text, 0.f);
        if (editRequested) {
            lite_ultima::Surface(draw, tag, lite_colors::Card,
                                 editing ? lite_colors::Accent : lite_colors::CardBorder, scale);
            lite_ultima::TextLine(draw, tag, editText ? editText : text, 13.f * scale, lite_colors::TextBright);
        } else {
            lite_ultima::TextLine(draw, {ImVec2(title.Max.x - valueWidth, title.Min.y), title.Max},
                                   text, 14.f * scale, lite_colors::TextBright, 1.f);
        }
        const float marker = ImLerp(left, right, amount);
        if (valid && !editing && !tagHeld && (ImGui::IsItemDeactivatedAfterEdit() || (changed && !active)))
            PlayImpact(id, ImVec2(marker, y), lite_ultima::ImpactKind::Slider);
        const float thickness = 5.f * scale;
        draw->AddLine(ImVec2(left, y), ImVec2(right, y), Fade(lite_colors::SliderTrack), thickness);
        draw->AddLine(ImVec2(left, y), ImVec2(marker, y), Fade(lite_colors::Accent), thickness);
        draw->AddCircleFilled(ImVec2(marker, y), (active ? 6.1f : 5.3f) * scale,
                              Fade(lite_colors::TextBright), 18);
        ImGui::RenderNavHighlight(card, id);
    }
    ImGui::EndDisabled();
    return changed;
}

inline bool Button(const char* label, ImVec2 size, bool selected = false)
{
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = 38.f * scale;
    const bool pressed = Tap(ImGui::InvisibleButton(label, size));
    if (ImGui::IsItemVisible()) {
        auto *draw = ImGui::GetWindowDrawList();
        const ImRect bounds(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const ImGuiID id = GImGui->LastItemData.ID;
        const bool hot = ImGui::IsItemHovered() || selected;
        if (pressed)
            PlayImpact(id, bounds.GetCenter() + ImVec2(bounds.GetWidth() * .27f, 0.f), lite_ultima::ImpactKind::Button);
        const float progress = ImpactProgress(id);
        const bool flash = progress < .082f;
        const ImRect rect = lite_ultima::ImpactPose(bounds, activeImpact && ImGui::IsItemActive(), progress, scale);
        const ImU32 background = flash ? lite_colors::TextBright : hot ? Comic::GetTheme().accent_soft : lite_colors::Rail;
        lite_ultima::Surface(draw, rect, background,
                             flash || hot ? lite_colors::Accent : lite_colors::CardBorder, scale);
        lite_ultima::TextLine(draw, {rect.Min + ImVec2(4.f * scale, 0.f), rect.Max - ImVec2(4.f * scale, 0.f)},
                               label, 13.f * scale, flash ? lite_colors::Ink : lite_colors::TextBright);
        ImGui::RenderNavHighlight(bounds, id);
    }
    return pressed;
}

inline bool InputText(const char* label, char* buffer, std::size_t capacity,
                      ImVec2 size = {0, 0}, ImGuiInputTextFlags flags = 0, const char* hint = "Search")
{
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    if (size.x <= 0.f) size.x = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    if (size.y <= 0.f) size.y = 42.f * scale;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool focused = GImGui->ActiveId == ImGui::GetID(label);
    lite_ultima::Surface(ImGui::GetWindowDrawList(), {pos, pos + size}, lite_colors::Rail,
                         focused ? lite_colors::Accent : lite_colors::CardBorder, scale);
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
    if (visible) {
        draw->PushClipRect(window->OuterRectClipped.Min, window->OuterRectClipped.Max, false);
        lite_ultima::Surface(draw, {window->Pos, window->Pos + window->Size}, lite_colors::Rail,
                             lite_colors::CardBorder, scale);
        draw->PopClipRect();
    }
    const char* header = title ? title : name;
    if (*header && ImGui::FindRenderedTextEnd(header) > header) {
        const auto origin = ImGui::GetCursorScreenPos();
        const float available = ImGui::GetContentRegionAvail().x;
        draw->AddText(ImGui::GetFont(), 16.f * scale, origin + ImVec2(0.f, 2.f) * scale,
                      Fade(lite_colors::TextBright), header, ImGui::FindRenderedTextEnd(header));
        const ImVec2 rule = origin + ImVec2(0.f, 27.f) * scale;
        draw->AddLine(rule, rule + ImVec2(available, 0.f), Fade(lite_colors::CardBorder), scale);
        draw->AddLine(rule, rule + ImVec2(ImMin(available, 24.f * scale), 0.f), Fade(lite_colors::Accent), scale);
        ImGui::Dummy({0, 38.f * scale});
    }
    return visible;
}
inline void EndPanel() { ImGui::EndChild(); ImGui::PopStyleVar(); }
}

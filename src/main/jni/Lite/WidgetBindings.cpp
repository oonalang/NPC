#include "Widgets.h"
#include "../ImGui/custom_widgets.hpp"

namespace custom {
void UpdateTouchScroll() { touch::Update(); }
void CancelTouchScroll() { touch::Cancel(); }
bool Checkbox(const char* label, bool* value) { return lite_widgets::Checkbox(label, value); }
bool CheckboxClicked(const char* label, bool* value) { return Checkbox(label, value); }
bool SliderFloat(const char* label, float* value, float low, float high, const char* format, ImGuiSliderFlags) {
    return lite_widgets::SliderFloat(label, value, low, high, format);
}
bool SliderInt(const char* label, int* value, int low, int high, const char*, ImGuiSliderFlags) {
    float number = static_cast<float>(*value);
    const bool changed = lite_widgets::SliderFloat(label, &number, static_cast<float>(low), static_cast<float>(high), "%.0f");
    if (changed) *value = static_cast<int>(std::round(number));
    return changed;
}
bool Button(const char* label, const ImVec2& size) { return lite_widgets::Button(label, size); }
bool Page(bool selected, const char* label, const ImVec2& size, bool, bool) {
    return lite_widgets::Button(label, size, selected);
}
void BeginGroup() { ImGui::BeginGroup(); }
void EndGroup() { ImGui::EndGroup(); }
bool Child(const char* name, const ImVec2& size, bool, ImGuiWindowFlags flags) {
    return lite_widgets::BeginPanel(name, size, flags);
}
void EndChild() { lite_widgets::EndPanel(); }
bool BeginCombo(const char* label, const char* preview, int maxItems, bool, ImGuiComboFlags flags)
{
    if (ImGui::GetCurrentWindow()->SkipItems)
        return false;
    const float scale = lite_widgets::scale;
    const auto id = ImGui::GetID(label);
    const auto popup = ImHashStr("##ultima_combo", 0, id);
    const float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    const auto pos = ImGui::GetCursorScreenPos();
    const bool hasLabel = ImGui::FindRenderedTextEnd(label) > label;
    const float labelHeight = hasLabel ? 25.f * scale : 0.f;
    if (lite_widgets::Tap(ImGui::InvisibleButton(label, {width, labelHeight + 48.f * scale})))
        ImGui::OpenPopupEx(popup);
    const bool open = ImGui::IsPopupOpen(popup, 0);
    const ImGuiLastItemData item = GImGui->LastItemData;

    const ImRect rect(pos + ImVec2(0.f, labelHeight), ImGui::GetItemRectMax());
    if (ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        const bool hot = open || ImGui::IsItemHovered();
        draw->AddRectFilled(rect.Min,rect.Max,lite_widgets::Fade(lite_colors::Card),9.f*scale);
        draw->AddRectFilled(ImVec2(rect.Max.x-44.f*scale,rect.Min.y+5.f*scale),rect.Max-ImVec2(5,5)*scale,
            lite_widgets::Fade(hot?Comic::GetTheme().accent_soft:lite_colors::InputBg),7.f*scale);
        if (hasLabel)
            lite_ultima::TextLine(draw, {pos, {rect.Max.x, rect.Min.y}}, label, 16.f * scale, lite_colors::TextDim, 0.f);
        const ImVec2 previewPos = rect.Min + ImVec2(10.f * scale, 0.f);
        lite_ultima::TextLine(draw, {previewPos, rect.Max - ImVec2(27.f * scale, 0.f)}, preview,
                               18.f * scale, lite_colors::Text, 0.f);
        ultima_icons::Draw(draw, ultima_icons::Icon::Chevron,
                           ImVec2(rect.Max.x - 24.f * scale, rect.GetCenter().y), scale, lite_widgets::Fade(lite_colors::TextDim));
        ImGui::RenderNavHighlight(rect, id);
    } else if (open) {
        ImGui::ClosePopupToLevel(GImGui->BeginPopupStack.Size, true);
        return false;
    }
    if (!open)
        return false;

    const auto* viewport = ImGui::GetMainViewport();
    const ImVec2 minimum = viewport->WorkPos + ImVec2(6.f, 6.f) * scale;
    const ImVec2 maximum = viewport->WorkPos + viewport->WorkSize - ImVec2(6.f, 6.f) * scale;
    const float desired = (ImClamp(maxItems, 1, 8) * 48.f + 12.f) * scale;
    const float below = maximum.y - rect.Max.y - 4.f * scale;
    const float above = rect.Min.y - minimum.y - 4.f * scale;
    const bool upward = below < ImMin(desired, 145.f * scale) && above > below;
    const float popupHeight = ImMax(1.f, ImMin(desired, upward ? above : below));
    const float popupWidth = ImMax(1.f, ImMin(width, maximum.x - minimum.x));
    const float align = flags & ImGuiComboFlags_PopupAlignLeft ? rect.Max.x - popupWidth : rect.Min.x;
    const float x = ImClamp(align, minimum.x, ImMax(minimum.x, maximum.x - popupWidth));
    const float y = upward ? rect.Min.y - popupHeight - 4.f * scale : rect.Max.y + 4.f * scale;
    ImGui::SetNextWindowPos({x, ImClamp(y, minimum.y, ImMax(minimum.y, maximum.y - popupHeight))});
    ImGui::SetNextWindowSize({popupWidth, popupHeight});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.f, 6.f) * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.f * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, scale);
    if (ImGui::BeginPopupEx(popup, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
        lite_widgets::SetFontScale();
        GImGui->LastItemData = item;
        return true;
    }
    ImGui::PopStyleVar(4);
    return false;
}

void EndCombo() {
    ImGui::EndPopup();
    ImGui::PopStyleVar(4);
}
bool Combo(const char* label, int* value, const char* (*getter)(void*, int), void* data, int count, int maxHeight) {
    bool changed = false;
    const char* preview = *value >= 0 && *value < count ? getter(data, *value) : "";
    if (BeginCombo(label, preview, maxHeight > 0 ? maxHeight : count, false, 0)) {
        ImGuiListClipper clipper;
        clipper.Begin(count);
        while (clipper.Step()) for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index) {
            ImGui::PushID(index);
            if (custom::Selectable(getter(data,index),*value==index)) {
                changed = *value != index;
                *value = index;
            }
            if (*value == index) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        EndCombo();
    }
    return changed;
}
bool Combo(const char* label, int* value, const char* const items[], int count, int maxHeight) {
    return Combo(label,value,[](void* data,int index) { return static_cast<const char* const*>(data)[index]; },
        const_cast<void*>(static_cast<const void*>(items)),count,maxHeight);
}
bool Combo(const char* label, int* value, const char* items, int maxHeight) {
    int count = 0;
    for (const char* at = items; *at; at += std::strlen(at)+1) ++count;
    return Combo(label,value,[](void* data,int index) {
        auto* at = static_cast<const char*>(data);
        for (int item=0;item<index;++item) at += std::strlen(at)+1;
        return at;
    },const_cast<char*>(items),count,maxHeight);
}
bool Selectable(const char* label, bool selected, ImGuiSelectableFlags flags, const ImVec2& size,
    const MenuItemDecoration& decoration) {
    const bool decorated = decoration.kind != MenuItemDecoration::Kind::None;
    const float scale = lite_widgets::scale;
    const bool close = !(flags & ImGuiSelectableFlags_DontClosePopups);
    if (ImGui::GetIO().MouseSource == ImGuiMouseSource_TouchScreen)
        flags &= ~(ImGuiSelectableFlags_SelectOnClick | ImGuiSelectableFlags_SelectOnRelease | ImGuiSelectableFlags_AllowDoubleClick);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const ImVec2 rowSize(size.x > 0.f ? size.x : ImGui::GetContentRegionAvail().x, size.y > 0.f ? size.y : 48.f * scale);
    ImGui::PushStyleColor(ImGuiCol_Text, 0);
    ImGui::PushStyleColor(ImGuiCol_Header, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, 0);
    const bool pressed = lite_widgets::Tap(ImGui::Selectable(label, selected, flags | ImGuiSelectableFlags_DontClosePopups, rowSize));
    ImGui::PopStyleColor(4);
    if (ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        const bool hot = ImGui::IsItemHovered() || ImGui::IsItemFocused();
        const ImRect row(start + ImVec2(1.f, 2.f) * scale, start + rowSize - ImVec2(2.f, 2.f) * scale);
        if (selected || hot)
            lite_ultima::Surface(draw, row, selected ? Comic::GetTheme().accent_soft : lite_colors::Card,
                                 selected ? lite_colors::Accent : lite_colors::CardBorder, scale);
        const float inset = (decorated ? 42.f : 10.f) * scale;
        lite_ultima::TextLine(draw, {row.Min + ImVec2(inset, 0.f), row.Max - ImVec2(5.f * scale, 0.f)},
                               label, 18.f * scale, lite_colors::Text, 0.f);
    }
    if (decorated && ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        const auto rect = GImGui->LastItemData.Rect;
        const ImVec2 center(rect.Min.x + 26.f * lite_widgets::scale, rect.GetCenter().y);
        const auto color = lite_widgets::Fade(decoration.color);
        if (decoration.kind == MenuItemDecoration::Kind::Circle)
            draw->AddCircleFilled(center, 5.f * lite_widgets::scale, color, 16);
        else if (decoration.kind == MenuItemDecoration::Kind::Ring)
            draw->AddCircle(center, 5.f * lite_widgets::scale, color, 16, 1.5f * lite_widgets::scale);
        else if (decoration.icon) {
            const auto text = ImGui::CalcTextSize(decoration.icon);
            draw->AddText(center - text * .5f, color, decoration.icon);
        }
    }
    if (pressed && close && (ImGui::GetCurrentWindow()->Flags & ImGuiWindowFlags_Popup))
        ImGui::CloseCurrentPopup();
    return pressed;
}
bool Selectable(const char* label, bool* value, ImGuiSelectableFlags flags, const ImVec2& size, const MenuItemDecoration& decoration) {
    if (!Selectable(label, *value, flags, size, decoration)) return false;
    *value = !*value;
    return true;
}
bool ColorButton(const char* label, const ImVec4& color, ImGuiColorEditFlags flags, const ImVec2& size) {
    const bool pressed = ImGui::ColorButton(label, color, flags, size);
    if (ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        rect.Expand(-1.f);
        lite_ultima::Surface(draw, rect, ImGui::ColorConvertFloat4ToU32(color), lite_colors::CardBorder, lite_widgets::scale);
    }
    return pressed;
}
bool ColorEdit4(const char* label, float color[4], ImGuiColorEditFlags flags) { return ImGui::ColorEdit4(label, color, flags); }
void Separator_line() { ImGui::Separator(); }
void Separator() { ImGui::Separator(); }
}


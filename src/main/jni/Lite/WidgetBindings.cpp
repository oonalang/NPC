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
    if (selected) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(lite_colors::TextBright));
    const bool pressed = lite_widgets::Button(label, size);
    if (selected) ImGui::PopStyleColor();
    return pressed;
}
void BeginGroup() { ImGui::BeginGroup(); }
void EndGroup() { ImGui::EndGroup(); }
bool Child(const char* name, const ImVec2& size, bool, ImGuiWindowFlags flags) {
    return lite_widgets::BeginPanel(name, size, flags);
}
void EndChild() { lite_widgets::EndPanel(); }
bool BeginCombo(const char* label, const char* preview, int maxItems, bool, ImGuiComboFlags flags) {
    if (!lite_widgets::MatchesSearch(label)) return false;
    lite_widgets::ConfigureComic();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    const bool open = Comic::BeginCombo(label, preview, maxItems, true, flags);
    if (open) lite_widgets::SetFontScale();
    return open;
}
void EndCombo() { Comic::EndCombo(); }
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
    lite_widgets::ConfigureComic();
    const bool decorated = decoration.kind != MenuItemDecoration::Kind::None;
    const bool pressed = Comic::Selectable(label, selected, flags, size, decorated ? 42.f : 30.f);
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
        Comic::Detail::Frame(draw, rect, ImGui::ColorConvertFloat4ToU32(color));
    }
    return pressed;
}
bool ColorEdit4(const char* label, float color[4], ImGuiColorEditFlags flags) { return ImGui::ColorEdit4(label, color, flags); }
void Separator_line() { ImGui::Separator(); }
void Separator() { ImGui::Separator(); }
}

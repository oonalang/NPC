#pragma once
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../../ImGui/imgui_internal.h"
#include "../../ImGui/custom_widgets.hpp"
#include "../../ImGui/imgui_settings.h"
#include "../../ImGui/TouchScroll.h"
#include "../../Fonts/Icon.h"
#include "../Audio/UiSounds.h"

namespace compact_ui {
inline constexpr const char* labels[]{"Home", "Visuals", "Aimbot", "Trigger", "Memory", "Skins", "Settings"};
inline constexpr const char* icons[]{ICON_FA_HOME, ICON_FA_EYE, ICON_FA_CROSSHAIRS,
    ICON_FA_BULLSEYE, ICON_FA_MICROCHIP, ICON_FA_MAGIC, ICON_FA_COG};

struct Layout {
    ImVec2 contentMin, contentSize;
    bool collapse = false;
};

inline ImVec2 WindowSize(ImVec2 display) {
    return {ImMin(880.f, ImMax(1.f, display.x - 24.f)),
            ImMin(560.f, ImMax(1.f, display.y - 24.f))};
}

inline bool Button(const char* id, ImVec2 at, ImVec2 size) {
    ImGui::SetCursorScreenPos(at);
    const bool pressed = ImGui::InvisibleButton(id, size);
    return pressed && (!custom::touch::Applies() || custom::touch::Tap());
}

inline void CenterText(ImDrawList* draw, ImFont* face, float size, ImVec2 at,
                       ImVec2 bounds, ImU32 color, const char* text) {
    const auto measured = face->CalcTextSizeA(size, FLT_MAX, 0.f, text);
    draw->AddText(face, size, at + (bounds - measured) * .5f, color, text);
}

inline Layout Draw(int& page) {
    page = ImClamp(page, 1, 7);
    const auto pos = ImGui::GetWindowPos();
    const auto size = ImGui::GetWindowSize();
    auto* draw = ImGui::GetWindowDrawList();
    auto* face = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    auto* iconFace = F107 ? F107 : face;
    const float rail = velocity_style::railWidth, header = velocity_style::headerHeight,
                pad = velocity_style::gap;
    const auto border = ImGui::GetColorU32(c::widget::outlinecolor);
    const auto muted = ImGui::GetColorU32(c::text::text);
    const auto accent = ImGui::GetColorU32(c::accent);

    for (int i = 5; i > 0; --i)
        draw->AddRect(pos - ImVec2(float(i), float(i)) + ImVec2(0, 3),
            pos + size + ImVec2(float(i), float(i) + 3), IM_COL32(0, 0, 0, 12), 9.f + i);
    draw->AddRectFilled(pos, pos + size, ImGui::GetColorU32(c::bg::background), 9.f);
    draw->AddRectFilled(pos, pos + ImVec2(rail, size.y),
        ImGui::GetColorU32(c::child::cap), 9.f, ImDrawFlags_RoundCornersLeft);
    draw->AddLine(pos + ImVec2(rail, 1), pos + ImVec2(rail, size.y - 1), border);
    draw->AddLine(pos + ImVec2(rail, header), pos + ImVec2(size.x - 1, header), border);
    draw->AddRect(pos, pos + size, border, 9.f);

    const auto brandAt = pos + ImVec2(6, 5);
    draw->AddRectFilled(brandAt, brandAt + ImVec2(30, 26), accent, velocity_style::tabRounding);
    CenterText(draw, face, 18.f, brandAt, {30, 26}, IM_COL32(29, 29, 36, 255), "N");
    Button("##compact_drag", pos + ImVec2(2, 2), {rail - 4, header - 4});
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0))
        ImGui::SetWindowPos(pos + ImGui::GetIO().MouseDelta);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("SHAI / NPC · Drag to move");

    const float rowHeight = ImMin(42.f, ImMax(16.f, (size.y - header - 32.f) / 7.f));
    for (int i = 0; i < 7; ++i) {
        const auto at = pos + ImVec2(4, header + 7.f + i * rowHeight);
        const ImVec2 bounds(34, rowHeight - 3.f);
        ImGui::PushID(i);
        const bool clicked = Button("##compact_page", at, bounds);
        const bool hovered = ImGui::IsItemHovered();
        if (clicked) {page = i + 1; ui_sounds::Play(ui_sounds::Cue::Click);}
        const bool selected = page == i + 1;
        if (selected || hovered)
            draw->AddRectFilled(at, at + bounds,
                selected ? accent : ImGui::GetColorU32(c::elements::background_hovered), velocity_style::tabRounding);
        const char* fallback[]{"H", "V", "A", "T", "M", "S", "C"};
        CenterText(draw, iconFace, ImMin(16.f, bounds.y - 4.f), at, bounds,
            selected ? IM_COL32(29, 29, 36, 255) : muted, F107 ? icons[i] : fallback[i]);
        if (hovered) ImGui::SetTooltip("%s", labels[i]);
        ImGui::PopID();
    }

    const float tabsLeft = pos.x + rail + pad;
    const float tabsWidth = ImMax(1.f, size.x - rail - pad * 2.f - 31.f);
    if (tabsWidth >= 490.f) {
        const float tabWidth = tabsWidth / 7.f;
        for (int i = 0; i < 7; ++i) {
            const ImVec2 at(tabsLeft + tabWidth * i, pos.y + 7.f);
            const ImVec2 bounds(tabWidth - 3.f, 24.f);
            ImGui::PushID(100 + i);
            const bool clicked = Button("##compact_tab", at, bounds);
            const bool hovered = ImGui::IsItemHovered();
            if (clicked) {page = i + 1; ui_sounds::Play(ui_sounds::Cue::Click);}
            const bool selected = page == i + 1;
            if (selected || hovered)
                draw->AddRectFilled(at, at + bounds,
                    selected ? accent : ImGui::GetColorU32(c::elements::background_hovered), velocity_style::tabRounding);
            CenterText(draw, face, 12.5f, at, bounds,
                selected ? IM_COL32(29, 29, 36, 255) : muted, labels[i]);
            ImGui::PopID();
        }
    } else {
        draw->AddText(face, 14.f, {tabsLeft + 4, pos.y + 11},
            ImGui::GetColorU32(c::text::text_active), labels[page - 1]);
    }

    const auto closeAt = pos + ImVec2(size.x - 33.f, 5.f);
    Layout result;
    result.collapse = Button("##compact_collapse", closeAt, {28, 28});
    const auto closeColor = ImGui::IsItemHovered() ? accent : muted;
    draw->AddLine(closeAt + ImVec2(10, 10), closeAt + ImVec2(18, 18), closeColor, 1.5f);
    draw->AddLine(closeAt + ImVec2(18, 10), closeAt + ImVec2(10, 18), closeColor, 1.5f);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Collapse menu");

    if (size.y - (header + 7.f + 7.f * rowHeight) >= 128.f) {
        for (int i = 0; i < IM_ARRAYSIZE(velocity_style::accents); ++i) {
            const auto at = pos + ImVec2(rail * .5f, size.y - 112.f + 24.f * i);
            ImGui::PushID(200 + i);
            if (Button("##compact_accent", at - ImVec2(17, 12), {34, 24})) {
                main_runtime_theme::ApplyAccentPreset(i);
                ui_sounds::Play(ui_sounds::Cue::Click);
            }
            const auto color = velocity_style::accents[i];
            const auto current = c::accent;
            const bool selected = std::fabs(current.x - color.x) + std::fabs(current.y - color.y) +
                std::fabs(current.z - color.z) < .005f;
            if (selected) draw->AddCircle(at, 4.5f, ImGui::GetColorU32(c::text::text_active), 16);
            draw->AddCircleFilled(at, 3.f, ImGui::GetColorU32(color), 16);
            if (ImGui::IsItemHovered()) {
                const char* names[]{"Periwinkle", "Lavender", "Mint", "Peach", "Silver"};
                ImGui::SetTooltip("%s theme", names[i]);
            }
            ImGui::PopID();
        }
    }
    result.contentMin = pos + ImVec2(rail + pad, header + pad);
    result.contentSize = {ImMax(1.f, size.x - rail - pad * 2.f),
                          ImMax(1.f, size.y - header - pad * 2.f)};
    return result;
}
}

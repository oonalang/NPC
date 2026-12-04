#pragma once
#include "../../Trigger/TriggerDotStyle.h"
#include "../../ImGui/imgui.h"

namespace dot_crosshair {
inline void Draw(ImDrawList* draw, float width, float height, bool enabled) {
    if (!enabled || !draw || !std::isfinite(width) || !std::isfinite(height) || width <= 0 || height <= 0) return;
    auto& style = TriggerDotStyle::appearance;
    TriggerDotStyle::Normalize(style);
    const ImVec2 center(width * .5f, height * .5f);
    if (style.outline > 0)
        draw->AddCircleFilled(center, style.radius + style.outline,
            ImGui::GetColorU32(ImVec4(0, 0, 0, style.opacity)), 24);
    draw->AddCircleFilled(center, style.radius,
        ImGui::GetColorU32(ImVec4(style.color[0], style.color[1], style.color[2], style.opacity)), 24);
}
}

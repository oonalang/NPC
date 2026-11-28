#pragma once

#include "TriggerDotStyle.h"
#include "../ImGui/imgui.h"
#include <cmath>

namespace PhantomTrigger {

inline void DrawStyledDot(ImDrawList* draw, const ImVec2& center) {
    if (!draw) return;
    auto& style = TriggerDotStyle::appearance;
    TriggerDotStyle::Normalize(style);
    const int segments = 24;
    if (style.outline > 0.0f)
        draw->AddCircleFilled(center, style.radius + style.outline,
                              ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, style.opacity)), segments);
    draw->AddCircleFilled(center, style.radius,
                          ImGui::GetColorU32(ImVec4(style.color[0], style.color[1],
                                                   style.color[2], style.opacity)), segments);
}

inline void DrawTriggerDot(ImDrawList* draw, float width, float height) {
    if (!draw || !TriggerDotStyle::showDot || !std::isfinite(width) ||
        !std::isfinite(height) || width <= 0.0f || height <= 0.0f)
        return;

    DrawStyledDot(draw, ImVec2(0.5f * width, 0.5f * height));
}

}

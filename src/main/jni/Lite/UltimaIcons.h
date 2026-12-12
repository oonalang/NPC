#pragma once

#include "../ImGui/imgui_internal.h"
#include <cmath>

namespace ultima_icons {

enum class Icon { Home, Eye, Focus, Chip, Layers, Display, Lock, Sliders, Clock, Bolt, Minimize, Chevron };

inline void Draw(ImDrawList *draw, Icon icon, ImVec2 center, float scale, ImU32 ink)
{
    const float stroke = 1.35f * scale;
    const auto at = [&](float x, float y) { return center + ImVec2(x, y) * scale; };
    const auto line = [&](float x, float y, float x2, float y2) {
        draw->AddLine(at(x, y), at(x2, y2), ink, stroke);
    };
    const auto ring = [&](float x, float y, float radius) {
        draw->AddCircle(at(x, y), radius * scale, ink, 24, stroke);
    };
    const auto box = [&](float x, float y, float x2, float y2) {
        draw->AddRect(at(x, y), at(x2, y2), ink, 1.5f * scale, 0, stroke);
    };

    switch (icon) {
    case Icon::Home:
        box(-6, -5, 6, 6);
        line(-9, -3, 0, -9);
        line(0, -9, 9, -3);
        line(-2, 6, -2, 0);
        line(-2, 0, 2, 0);
        line(2, 0, 2, 6);
        break;
    case Icon::Eye:
        draw->AddBezierCubic(at(-9, 0), at(-4, -7), at(4, -7), at(9, 0), ink, stroke, 18);
        draw->AddBezierCubic(at(-9, 0), at(-4, 7), at(4, 7), at(9, 0), ink, stroke, 18);
        ring(0, 0, 2.6f);
        break;
    case Icon::Focus:
        ring(0, 0, 6.7f);
        for (int i = 0; i < 4; ++i) {
            const float angle = i * IM_PI * .5f;
            const ImVec2 direction(std::cos(angle), std::sin(angle));
            draw->AddLine(center + direction * (4.1f * scale), center + direction * (10.f * scale), ink, stroke);
        }
        draw->AddCircleFilled(center, scale, ink, 12);
        break;
    case Icon::Chip:
        box(-6.5f, -6.5f, 6.5f, 6.5f);
        box(-3, -3, 3, 3);
        for (int i = -4; i <= 4; i += 4) {
            line(i, -9, i, -6.5f);
            line(i, 6.5f, i, 9);
            line(-9, i, -6.5f, i);
            line(6.5f, i, 9, i);
        }
        break;
    case Icon::Layers:
        for (int y = -6; y < 6; y += 4) {
            const ImVec2 rhombus[]{at(-8, y), at(0, y - 3), at(8, y), at(0, y + 5)};
            draw->AddPolyline(rhombus, 4, ink, y == -6 ? ImDrawFlags_Closed : 0, stroke);
        }
        break;
    case Icon::Display:
        box(-8, -6, 8, 5);
        line(0, 5, 0, 8);
        line(-4, 8, 4, 8);
        break;
    case Icon::Lock:
        box(-5.5f, -1, 5.5f, 7);
        draw->AddBezierCubic(at(-3.5f, -1), at(-3.5f, -9), at(3.5f, -9), at(3.5f, -1), ink, stroke, 14);
        line(0, 2, 0, 4.5f);
        break;
    case Icon::Sliders:
        for (int i = 0; i < 3; ++i) {
            const float y = (i - 1) * 5.f;
            const float x = (i & 1) ? 3.f : -3.f;
            line(-9, y, x - 2, y);
            ring(x, y, 2.f);
            line(x + 2, y, 9, y);
        }
        break;
    case Icon::Clock:
        ring(0, 0, 7.5f);
        line(0, -4, 0, 0);
        line(0, 0, 4, 2);
        break;
    case Icon::Bolt: {
        const ImVec2 bolt[]{at(2, -9), at(-7, 1), at(-1, 1), at(-2, 9), at(7, -2), at(1, -2)};
        draw->AddPolyline(bolt, 6, ink, ImDrawFlags_Closed, stroke);
        break;
    }
    case Icon::Minimize:
        line(-6, 0, 6, 0);
        break;
    case Icon::Chevron: {
        const ImVec2 shape[]{at(-4, -2), at(0, 2), at(4, -2)};
        draw->AddPolyline(shape, 3, ink, 0, stroke);
        break;
    }
    }
}

inline void DrawMark(ImDrawList *draw, ImVec2 center, float scale, ImU32 ink, ImU32 accent)
{
    const ImVec2 chevron[]{center + ImVec2(-7, -7) * scale, center + ImVec2(-7, 1) * scale,
                          center + ImVec2(0, 7) * scale, center + ImVec2(7, 1) * scale,
                          center + ImVec2(7, -7) * scale};
    draw->AddPolyline(chevron, 5, ink, 0, 1.9f * scale);
    draw->AddCircle(center + ImVec2(0, -1.5f) * scale, 2.6f * scale, accent, 20, 1.2f * scale);
}

} // namespace ultima_icons

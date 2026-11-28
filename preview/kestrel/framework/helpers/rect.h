
// ================================================================================
// Source Distribution:
//   Bot:     https://t.me/imguisource_bot
//   Primary: https://t.me/ImGui_Source_FIXNEY (ImGui Source)
//   Second:  https://t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "imgui.h"

// Layout by cutting pieces off a rectangle instead of moving ImGui's cursor.
//
//   rect area   = panel;
//   rect header = area.cut_top(64.f);           // area shrinks, header is returned
//   rect side   = area.cut_right(320.f, 24.f);  // 24 px gap left between them
struct rect
{
    ImVec2 min{}, max{};

    rect() = default;
    rect(ImVec2 min_, ImVec2 max_) : min(min_), max(max_) {}
    static rect from_size(ImVec2 pos, ImVec2 size) { return { pos, pos + size }; }

    float  width() const  { return max.x - min.x; }
    float  height() const { return max.y - min.y; }
    ImVec2 size() const   { return max - min; }
    ImVec2 center() const { return (min + max) * 0.5f; }
    bool   contains(ImVec2 p) const { return p.x >= min.x && p.y >= min.y && p.x < max.x && p.y < max.y; }

    rect inset(float x, float y) const { return { min + ImVec2(x, y), max - ImVec2(x, y) }; }
    rect inset(float v) const          { return inset(v, v); }
    rect offset(ImVec2 d) const        { return { min + d, max + d }; }

    rect cut_top(float h, float gap = 0.f)
    {
        rect piece{ min, { max.x, min.y + h } };
        min.y += h + gap;
        return piece;
    }

    rect cut_bottom(float h, float gap = 0.f)
    {
        rect piece{ { min.x, max.y - h }, max };
        max.y -= h + gap;
        return piece;
    }

    rect cut_left(float w, float gap = 0.f)
    {
        rect piece{ min, { min.x + w, max.y } };
        min.x += w + gap;
        return piece;
    }

    rect cut_right(float w, float gap = 0.f)
    {
        rect piece{ { max.x - w, min.y }, max };
        max.x -= w + gap;
        return piece;
    }

    // A rect of the given size on the left/right edge (vertically centered), or fully centered.
    rect align_left(ImVec2 s) const   { return from_size({ min.x, center().y - s.y * 0.5f }, s); }
    rect align_right(ImVec2 s) const  { return from_size({ max.x - s.x, center().y - s.y * 0.5f }, s); }
    rect align_center(ImVec2 s) const { return from_size(center() - s * 0.5f, s); }
};

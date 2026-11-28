
// ================================================================================
// Telegram:
// - Bot: https://t.me/imguisource_bot
// - ImGui Source: https://t.me/ImGui_Source_FIXNEY
// - shit src 🧨: https://t.me/il2cpp_src
// ================================================================================

#pragma once
#include "core/texture.h"
#include "helpers/rect.h"
#include "imgui.h"

// Drawing primitives ImGui doesn't ship with.
namespace draw
{
    enum class direction { horizontal, vertical };

    // A rounded rect with a two-color gradient (keeps the anti-aliased corners).
    void gradient_rect(ImDrawList* dl, const rect& r, ImU32 from, ImU32 to, float rounding,
                       direction dir = direction::horizontal, ImDrawFlags flags = 0);

    void shadow(ImDrawList* dl, const rect& r, float rounding, ImU32 color, float spread, ImVec2 offset = {});

    // Fills the rect with the image, cropped like CSS `object-fit: cover`.
    void image_cover(ImDrawList* dl, const texture& tex, const rect& r, ImU32 tint = IM_COL32_WHITE);

    // The whole image, as large as fits inside the rect and centered (CSS `object-fit: contain`).
    void image_contain(ImDrawList* dl, const texture& tex, const rect& r, ImU32 tint = IM_COL32_WHITE);

    // Rounds whatever was drawn square inside `r` by painting its corners in `background` (the color
    // behind it) with one anti-aliased arc. Drawing rounded shapes over each other leaves a light halo.
    void round_corners(ImDrawList* dl, const rect& r, float radius, ImU32 background);

    ImVec2 measure(ImFont* font, const char* text, const char* text_end = nullptr);

    // Text with the top-left of its line box at `pos`, snapped to whole pixels.
    void text(ImDrawList* dl, ImFont* font, ImVec2 pos, ImU32 color, const char* text, const char* text_end = nullptr);

    // Text inside `r`: align_x 0 / 0.5 / 1 = left / center / right. Vertically it is centered on the
    // capital letters, so it lines up optically with icons and controls next to it.
    void text(ImDrawList* dl, ImFont* font, const rect& r, ImU32 color, const char* text, float align_x = 0.f);

    // The y offset that centers capital letters of `font` on a line: center_y - cap_center(font).
    float cap_center(ImFont* font);
}

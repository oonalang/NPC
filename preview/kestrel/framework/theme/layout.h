
// ================================================================================
// Telegram bot: t.me/imguisource_bot
// Telegram channel (ImGui Source): t.me/ImGui_Source_FIXNEY
// Telegram channel (shit src 🧨): t.me/il2cpp_src
// ================================================================================

#pragma once
#include "imgui.h"

// Sizes from the design, in pixels.
namespace layout
{
    inline constexpr float rail_w          = 68.f;
    inline constexpr float rail_button     = 44.f;
    inline constexpr float rail_gap        = 6.f;
    inline constexpr float rail_marker_w   = 3.f;
    inline constexpr float rail_open_w     = 196.f;   // the rail while the mouse is over it

    inline constexpr float header_h        = 78.f;
    inline constexpr float status_h        = 36.f;
    inline constexpr float content_pad     = 22.f;
    inline constexpr float column_gap      = 14.f;

    inline constexpr float visuals_left_w  = 372.f;   // settings column next to the ESP preview
    inline constexpr float weapons_w       = 236.f;   // weapon list on the Skins page
    inline constexpr float weapon_row_h    = 52.f;
    inline constexpr float item_tile_h     = 150.f;   // an item in the inventory: picture + two lines
    inline constexpr float catalog_tile_h  = 118.f;   // a skin in the catalog: picture + name
    inline constexpr float skin_gap        = 10.f;
    inline constexpr float config_row_h    = 58.f;
    inline constexpr float accent_dot      = 34.f;

    inline constexpr float card_radius     = 12.f;
    inline constexpr float card_title_h    = 42.f;
    inline constexpr float card_pad        = 16.f;
    inline constexpr float card_gap        = 14.f;

    inline constexpr float row_h           = 36.f;
    inline constexpr float slider_row_h    = 56.f;
    inline constexpr float control_radius  = 8.f;
    inline constexpr ImVec2 toggle_size    = { 34.f, 20.f };
    inline constexpr float swatch          = 20.f;
    inline constexpr float chip_h          = 26.f;
    inline constexpr float slider_track_h  = 4.f;
    inline constexpr float combo_w         = 132.f;
    inline constexpr float keybind_w       = 84.f;

    inline constexpr float segment_h       = 32.f;
    inline constexpr float segment_pad     = 3.f;
    inline constexpr float button_h        = 34.f;
    inline constexpr float field_h         = 36.f;

    inline constexpr float dropdown_item_h = 32.f;
    inline constexpr float popover_radius  = 12.f;
    inline constexpr ImVec2 picker_size    = { 232.f, 254.f };
    inline constexpr float picker_hue_h    = 12.f;

    // Height of a card holding `rows` plain rows and `sliders` slider rows.
    constexpr float card_h(int rows, int sliders = 0)
    {
        return card_title_h + 6.f + (float)rows * row_h + (float)sliders * slider_row_h + 10.f;
    }

    inline constexpr float toast_rise      = 14.f;
}

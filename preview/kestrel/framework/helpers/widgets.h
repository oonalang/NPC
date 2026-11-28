
// ================================================================================
// Do not re-upload without credits:
// Bot: @imguisource_bot
// ImGui Source: @ImGui_Source_FIXNEY
// shit src 🧨: @il2cpp_src
// ================================================================================

#pragma once
#include "helpers/icons.h"
#include "helpers/rect.h"
#include "imgui.h"

// The menu's controls. Each one is placed by a rect, drawn with the draw list and animated; nothing
// here uses ImGui's built-in widgets. Row widgets draw their label on the left and the control on the right.
namespace widgets
{
    void cancel_touch();
    void finish_touch_frame();
    bool tap_released();
    enum class button_style { primary, secondary, danger };

    // Mouse interaction for a custom-drawn item. Returns true on click.
    bool pressable(const char* id, const rect& r, bool* hovered = nullptr, bool* held = nullptr);

    // A storage key for an animated value that belongs to widget `id` (never reuse the widget's own ID).
    ImGuiID key(const char* id, const char* what);

    // Colors of everything drawn by widgets follow the current style alpha (dimmed cards).
    ImU32 faded(ImU32 color);

    // The page title on the left of the header. Returns the space left on the right (for subtabs).
    rect page_header(const rect& r, const char* title, const char* subtitle);

    // Content that eases in (fade + small rise) whenever `key` changes, e.g. on a subtab switch.
    // Returns the rect to lay out in; call end_fade_in() after drawing.
    rect begin_fade_in(const char* id, int key, const rect& r);
    void end_fade_in();

    // A card with a title. With `master` the title gets a switch and the content dims while it is off.
    // Returns the content area; call end_card() after the content.
    rect begin_card(const char* id, const char* title, const rect& r, bool* master = nullptr);
    void end_card();

    void toggle_row(const char* id, const char* label, bool* value, const rect& row);
    void toggle_color_row(const char* id, const char* label, bool* value, ImU32* color, const rect& row);
    void color_row(const char* id, const char* label, ImU32* color, const rect& row);
    void slider_row(const char* id, const char* label, float* value, float min, float max,
                    const char* format, const rect& row, float step = 1.f);
    void combo_row(const char* id, const char* label, int* index, const char* const* items, int count, const rect& row);
    void keybind_row(const char* id, const char* label, ImGuiKey* key, const rect& row);

    // Segmented control with a sliding indicator. Returns true when the selection changed.
    bool segment(const char* id, const char* const* items, int count, int* index, const rect& r);
    float segment_width(const char* const* items, int count);

    bool button(const char* id, const char* label, icons::icon icon, const rect& r,
                button_style style = button_style::secondary);
    bool icon_button(const char* id, icons::icon icon, const rect& r, bool danger = false);
    float button_width(const char* label, bool with_icon);

    // True while a keybind waits for a key (the menu key must not fire then).
    bool is_listening();

    // "Mouse 4", "L Shift", "None" ...
    const char* key_name(ImGuiKey key);
}

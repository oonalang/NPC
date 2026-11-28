
// ================================================================================
// Все обновления тут:
// Бот: https://t.me/imguisource_bot
// Канал: https://t.me/ImGui_Source_FIXNEY (ImGui Source)
// Второй: https://t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// A single-line input drawn in the menu's own style: gliding caret that fades instead of blinking,
// typed characters ease in. Keys: arrows, Home/End, Backspace/Delete, Ctrl+A/C/V, Enter, Esc.
namespace text_field
{
    struct state
    {
        char  text[48]   = {};
        int   cursor     = 0;      // byte offset
        bool  all_selected = false;
        int   typed_at   = -1;     // byte offset of the last typed character
        float typed_time = -10.f;
    };

    // Returns true when Enter is pressed while the field has focus.
    bool render(const char* id, state& s, const char* placeholder, const rect& r);

    void clear(state& s);
    void unfocus();
    bool any_focused();   // the menu key must not fire while the user types
}

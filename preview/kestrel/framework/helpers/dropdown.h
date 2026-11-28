
// ================================================================================
// Все обновления тут:
// Бот: https://t.me/imguisource_bot
// Канал: https://t.me/ImGui_Source_FIXNEY (ImGui Source)
// Второй: https://t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// The list a combo opens. It is drawn on top of everything after the page, and while it is open
// the page underneath takes no input.
namespace dropdown
{
    // `items` are copied, so the caller may pass a temporary array.
    void open(ImGuiID owner, const rect& anchor, const char* const* items, int count, int* index);
    void close();

    bool is_open();
    bool is_open_for(ImGuiID owner);

    void render();
}

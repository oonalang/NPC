
// ================================================================================
// Сурс взят из бота @imguisource_bot
// Подпишись на ImGui Source: t.me/ImGui_Source_FIXNEY
// Подпишись на shit src 🧨: t.me/il2cpp_src
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "theme/config.h"

#include "imgui.h"

namespace settings_page
{
    struct state
    {
        ImGuiKey menu_key   = config::default_menu_key;
        int      accent     = 0;
        float    dim        = 45.f;    // how much the game darkens behind the open menu, %
    };

    enum class request { none, center_menu, reset_all };

    request render(const rect& area, state& s);
}

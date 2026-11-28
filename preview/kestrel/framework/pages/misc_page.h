
// ================================================================================
// Telegram community:
// Bot: @imguisource_bot
// ImGui Source: @ImGui_Source_FIXNEY
// shit src 🧨: @il2cpp_src
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "theme/colors.h"

#include "imgui.h"

namespace misc_page
{
    struct state
    {
        bool     bunnyhop        = true;
        bool     auto_strafe     = false;
        float    strafe_speed    = 50.f;
        ImGuiKey edge_jump       = ImGuiKey_None;

        int      hit_sound       = 1;
        bool     auto_accept     = true;
        bool     reveal_ranks    = true;

        bool     anti_aim        = false;
        int      pitch           = 0;
        float    yaw             = 180.f;
        bool     yaw_jitter      = false;

        bool     fake_lag        = false;
        float    lag_ticks       = 6.f;
        bool     lag_moving_only = true;
    };

    void render(const rect& area, state& s);
}

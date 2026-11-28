
// ================================================================================
// --------------------------------------------------
// * Telegram Bot: @imguisource_bot
// * ImGui Source: t.me/ImGui_Source_FIXNEY
// * shit src 🧨: t.me/il2cpp_src
// --------------------------------------------------
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// What the menu draws over the game itself: watermark, custom crosshair, aimbot FOV circle,
// and the "press Insert" hint while the menu is hidden.
namespace game_overlay
{
    struct options
    {
        bool     watermark       = true;
        bool     crosshair       = false;
        ImU32    crosshair_color = 0;
        float    crosshair_size  = 6.f;
        float    crosshair_gap   = 3.f;
        bool     fov_circle      = false;
        float    fov_degrees     = 8.f;
        ImU32    fov_color       = 0;
        float    menu_visible    = 1.f;   // 0 hidden .. 1 open
        ImGuiKey menu_key        = ImGuiKey_Insert;
    };

    void draw(ImDrawList* dl, const rect& screen, const options& o);

    // The custom crosshair alone (also used by the preview on the Misc page). `scale` magnifies it.
    void draw_crosshair(ImDrawList* dl, ImVec2 center, ImU32 color, float length, float gap, float scale = 1.f);
}

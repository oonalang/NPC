
// ================================================================================
// Наш телеграм бот: t.me/imguisource_bot
// Наш канал ImGui Source: t.me/ImGui_Source_FIXNEY
// Второй канал shit src 🧨: t.me/il2cpp_src
// ================================================================================

#pragma once
#include "imgui.h"

// Lucide icons as white PNGs compiled into the program (data/icons), each exported at exactly the
// size it is drawn at and drawn 1:1 on whole pixels, so it stays sharp. The tint gives the color.
namespace icons
{
    enum class icon
    {
        // 36 px - the logo mark on top of the rail
        logo,

        // 20 px - the rail
        aimbot,
        visuals,
        misc,
        skins,
        configs,
        settings,

        // 16 px
        check,
        chevron_down,
        plus,
        trash,
        save,
        load,
        copy,
        reset,
        info,
        user,
        success,

        count
    };

    void load();

    // Draws the icon centered on `center`.
    void draw(ImDrawList* dl, icon which, ImVec2 center, ImU32 color);

    float size(icon which);
}

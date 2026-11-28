
// ================================================================================
// Проверенные сурсы в боте @imguisource_bot
// Официальный канал: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Второй канал: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "theme/colors.h"

#include "imgui.h"

namespace visuals_page
{
    struct player_settings
    {
        bool  enabled        = true;
        bool  box            = true;
        ImU32 box_color      = colors::rgb(0xD4F34A);
        int   box_shape      = 1;
        bool  name           = true;
        bool  health         = true;
        bool  distance       = true;
        bool  weapon         = false;
        bool  skeleton       = false;
        ImU32 skeleton_color = colors::rgb(0xF4F5EF);
        bool  chams          = false;
        ImU32 chams_color    = colors::rgb(0x5EEAD4);
        bool  through_walls  = true;
    };

    struct world_settings
    {
        float night_mode    = 0.f;
        bool  no_fog        = false;
        bool  no_flash      = true;
        bool  no_smoke      = false;
        bool  no_recoil_view = false;
        float view_fov      = 90.f;
        bool  items         = true;
        bool  dropped_guns  = true;
        ImU32 gun_color     = colors::rgb(0xF4F5EF);
        bool  grenades      = true;
        ImU32 grenade_color = colors::rgb(0xFDBA74);
        bool  objective     = true;
        float max_distance  = 60.f;
        bool  radar         = true;
        bool  radar_enemies = true;
        bool  radar_items   = false;
        float radar_range   = 50.f;
    };

    struct screen_settings
    {
        bool  crosshair        = false;
        ImU32 crosshair_color  = colors::rgb(0xD4F34A);
        float crosshair_size   = 6.f;
        float crosshair_gap    = 3.f;
        bool  watermark        = true;
        bool  hit_marker       = true;
        ImU32 hit_marker_color = colors::rgb(0xF4F5EF);
        bool  spectators       = true;
    };

    struct state
    {
        int             tab = 0;
        player_settings players;
        world_settings  world;
        screen_settings screen;
    };

    void render(const rect& area, state& s);
}

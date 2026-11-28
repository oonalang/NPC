
// ================================================================================
// Source provider: @imguisource_bot
// Channel: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Channel: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "theme/colors.h"

#include "imgui.h"

namespace aimbot_page
{
    struct legit_settings
    {
        bool     enabled       = true;
        ImGuiKey key           = ImGuiKey_MouseX1;
        int      target        = 0;
        bool     visible_only  = true;
        bool     team_check    = true;
        float    fov           = 8.f;
        float    smoothing     = 6.f;
        float    reaction_ms   = 90.f;
        bool     draw_fov      = false;
        ImU32    fov_color     = colors::rgb(0xF4F5EF, 0.6f);
        bool     rcs           = true;
        float    rcs_strength  = 70.f;
        bool     rcs_standalone = false;
        bool     humanize      = false;
        float    curve         = 35.f;
        float    jitter        = 10.f;
    };

    struct rage_settings
    {
        bool  enabled     = false;
        bool  silent      = true;
        bool  auto_fire   = false;
        bool  auto_wall   = false;
        int   priority    = 0;
        float hit_chance  = 65.f;
        float min_damage  = 30.f;
        float multipoint  = 60.f;

        bool  auto_scope  = true;
        bool  auto_stop   = true;

        bool  hit_head    = true;
        bool  hit_chest   = true;
        bool  hit_stomach = true;
        bool  hit_limbs   = false;
    };

    struct trigger_settings
    {
        bool     enabled       = false;
        ImGuiKey key           = ImGuiKey_LeftAlt;
        float    delay_ms      = 40.f;
        bool     burst         = false;
        bool     head_only     = false;
        bool     ignore_smoke  = true;
        bool     ignore_flash  = true;
        bool     scoped_only   = false;

        bool     hit_head      = true;
        bool     hit_chest     = true;
        bool     hit_stomach   = false;
        bool     hit_limbs     = false;
    };

    struct state
    {
        int              tab = 0;
        legit_settings   legit;
        rage_settings    rage;
        trigger_settings trigger;
    };

    void render(const rect& area, state& s);
}

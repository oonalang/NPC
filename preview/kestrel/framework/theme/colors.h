
// ================================================================================
// Скачано через бота @imguisource_bot
// Каналы проекта:
// -> ImGui Source: t.me/ImGui_Source_FIXNEY
// -> shit src 🧨: t.me/il2cpp_src
// ================================================================================

#pragma once
#include "theme/config.h"
#include "imgui.h"

// The full palette, derived from config.h. The accent can change at runtime (Settings page).
namespace colors
{
    constexpr ImU32 rgb(unsigned hex, float alpha = 1.f)
    {
        return IM_COL32((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF, (int)(alpha * 255.f + 0.5f));
    }

    inline ImU32 with_alpha(ImU32 c, float alpha)
    {
        const float a = (float)((c >> IM_COL32_A_SHIFT) & 0xFF) * alpha;
        return (c & ~IM_COL32_A_MASK) | ((ImU32)(a + 0.5f) << IM_COL32_A_SHIFT);
    }

    inline ImU32 mix(ImU32 from, ImU32 to, float t)
    {
        auto channel = [&](int shift)
        {
            const float a = (float)((from >> shift) & 0xFF);
            const float b = (float)((to >> shift) & 0xFF);
            return (ImU32)(a + (b - a) * t + 0.5f) << shift;
        };
        return channel(IM_COL32_R_SHIFT) | channel(IM_COL32_G_SHIFT) | channel(IM_COL32_B_SHIFT) | channel(IM_COL32_A_SHIFT);
    }

    // The accent eases to a newly picked one instead of jumping.
    inline ImU32& accent_storage() { static ImU32 value = rgb(config::accents[0]); return value; }
    inline ImU32  accent(float alpha = 1.f) { return with_alpha(accent_storage(), alpha); }

    inline constexpr ImU32 on_accent  = rgb(config::on_accent);
    inline constexpr ImU32 backdrop   = rgb(0x050505);
    inline constexpr ImU32 background = rgb(config::background);
    inline constexpr ImU32 rail       = rgb(config::rail);
    inline constexpr ImU32 surface    = rgb(config::surface);
    inline constexpr ImU32 raised     = rgb(config::raised);
    inline constexpr ImU32 raised_hot = rgb(0x262A22);
    inline constexpr ImU32 popover    = rgb(0x171914);
    inline constexpr ImU32 scene_top    = rgb(0x23271F);   // backdrop of small previews
    inline constexpr ImU32 scene_bottom = rgb(0x10120E);
    inline constexpr ImU32 line       = rgb(0xFFFFFF, 0.06f);
    inline constexpr ImU32 line_hot   = rgb(0xFFFFFF, 0.13f);
    inline constexpr ImU32 text       = rgb(config::text);
    inline constexpr ImU32 text_muted = rgb(config::text_muted);
    inline constexpr ImU32 text_faint = rgb(config::text_muted, 0.55f);
    inline constexpr ImU32 danger     = rgb(config::danger);
    inline constexpr ImU32 shadow     = rgb(0x000000, 0.9f);

    inline constexpr ImU32 health_low  = rgb(0xF87171);
    inline constexpr ImU32 health_high = rgb(0x4ADE80);
}


// ================================================================================
// Exclusive release:
// TG Bot: t.me/imguisource_bot
// TG 1: t.me/ImGui_Source_FIXNEY (ImGui Source)
// TG 2: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "imgui.h"

// Everything you'd change to make this menu your own. Colors are 0xRRGGBB.
namespace config
{
    inline constexpr const char*    name            = "YHANA";   // wordmark + watermark
    inline constexpr int            name_accent_from = 3;          // "kes" in text color, "trel" in the accent
    inline constexpr const char*    version         = "1.0";
    inline constexpr const char*    username        = "Local preview";
    inline constexpr const wchar_t* window_title    = L"YHANA";

    // The first accent is the default; the others are offered in Settings.
    inline constexpr unsigned accents[]   = { 0xB181FF, 0xA78BFA, 0xC084FC, 0xE9A8F5, 0xA5B4FC };
    inline constexpr unsigned on_accent   = 0x171020;   // text and icons drawn on top of the accent

    inline constexpr unsigned background  = 0x131019;   // the panel
    inline constexpr unsigned rail        = 0x0E0B14;   // icon rail and status bar
    inline constexpr unsigned surface     = 0x1C1625;   // cards
    inline constexpr unsigned raised      = 0x272030;   // inputs, chips, tracks
    inline constexpr unsigned text        = 0xF0EBFA;
    inline constexpr unsigned text_muted  = 0xA79AB9;
    inline constexpr unsigned danger      = 0xF87171;

    inline constexpr float  corner_radius = 16.f;
    inline constexpr ImVec2 menu_size     = { 920.f, 600.f };

    inline constexpr ImGuiKey default_menu_key = ImGuiKey_None;
}

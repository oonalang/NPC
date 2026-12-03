#ifndef IMGUI_SETTINGS_H
#define IMGUI_SETTINGS_H

#include "imgui.h"
#include "VelocityStyle.h"
#include "../System/Texture/box_shadow.h"

extern float menu[4];
extern ImFont* F50;
extern ImFont* F107;

namespace font
{
    extern ImFont* inter_semibold;
}

namespace c
{
    inline float scale = 1.5f;
    inline float widget_scale = 1.0f;
    inline ImVec4 accent = ImColor(177, 110, 245);
    inline ImVec4 separator = ImColor(34, 34, 42);

    namespace bg
    {
        inline ImVec4 background = ImColor(8, 8, 11);
        inline ImVec2 size = ImVec2(450, 370);
        inline float rounding = 6.f;
    }

    namespace child
    {
        inline ImVec4 background = ImColor(16, 16, 21);
        inline ImVec4 cap = ImColor(22, 22, 28);
        inline float rounding = 18.f;
        inline float padding = 13.f;
        inline float spacing = 13.f;
    }

    namespace page
    {
        inline ImVec4 background_active = ImColor(32, 30, 42);
        inline ImVec4 background = ImColor(19, 19, 24);

        inline ImVec4 text_hov = ImColor(238, 238, 244);
        inline ImVec4 text = ImColor(140, 140, 152);

        inline float rounding = 4.f;
    }

    namespace elements
    {
        inline ImVec4 background_hovered = ImColor(30, 30, 38);
        inline ImVec4 background = ImColor(19, 19, 24);
        inline float rounding = 4.f;
    }

    namespace checkbox
    {
        inline ImVec4 mark = ImColor(8, 8, 11);
        inline ImVec4 background_on = ImColor(177, 110, 245);
        inline ImVec4 background_off = ImColor(46, 46, 55);
        inline ImVec4 circle_inactive = ImColor(140, 140, 152);
        inline float rounding = 4.f;
    }

    namespace text
    {
        inline ImVec4 text_active = ImColor(244, 244, 248);
        inline ImVec4 text_hov = ImColor(198, 198, 210);
        inline ImVec4 text = ImColor(140, 140, 152);
    }

    namespace widget
    {
        inline ImVec2 size = ImVec2(0, 34.f);
        inline ImVec4 background = ImColor(20, 20, 26);
        inline ImVec4 outlinecolor = ImColor(58, 58, 70);
        inline float rounding = 4.f;
        inline float outline = 1.f;
    }

    namespace button
    {
        inline ImVec4 background = ImColor(20, 20, 26);
        inline ImVec4 background_hovered = ImColor(34, 34, 42);
        inline ImVec4 background_active = ImColor(28, 28, 36);
        inline ImVec4 outline = ImColor(70, 70, 84);
        inline float rounding = 4.f;
    }

    namespace scrollbar
    {
        inline float hitbox_area = 24.f;
        inline float hitbox_extra = 24.f;
        inline bool left_side = false;
        inline float gutter_spacing = 4.f;
    }

    inline void ApplyMainWindowStyle(ImGuiStyle& style)
    {
        style.WindowPadding = ImVec2(0.0f, 0.0f);
        style.ItemSpacing = ImVec2(10.0f * scale, 10.0f * scale);
        style.WindowBorderSize = 0.0f;
        style.ScrollbarSize = 8.0f * scale;
    }

    inline float MainTopAreaHeight()
    {
        return 40.0f * scale;
    }

    inline void UpdateTheme(bool dark_mode, const float* accent_rgba, float dt)
    {
        const ImVec4 accent_target = accent_rgba
            ? ImVec4(accent_rgba[0], accent_rgba[1], accent_rgba[2], 1.0f)
            : ImColor(177, 110, 245).Value;
        accent = ImLerp(accent, accent_target, dt * 12.0f);

        bg::background = ImLerp(bg::background, dark_mode ? ImColor(8, 8, 11) : ImColor(246, 246, 249), dt * 12.0f);
        separator = ImLerp(separator, dark_mode ? ImColor(34, 34, 42) : ImColor(206, 206, 216), dt * 12.0f);

        elements::background_hovered = ImLerp(elements::background_hovered, dark_mode ? ImColor(30, 30, 38) : ImColor(226, 226, 233), dt * 25.0f);
        elements::background = ImLerp(elements::background, dark_mode ? ImColor(19, 19, 24) : ImColor(238, 238, 243), dt * 25.0f);

        widget::background = ImLerp(widget::background, dark_mode ? ImColor(20, 20, 26) : ImColor(238, 238, 243), dt * 25.0f);
        widget::outlinecolor = ImLerp(widget::outlinecolor, dark_mode ? ImColor(58, 58, 70) : ImColor(196, 196, 208), dt * 25.0f);
        button::background = ImLerp(button::background, dark_mode ? ImColor(20, 20, 26) : ImColor(238, 238, 243), dt * 25.0f);
        button::background_hovered = ImLerp(button::background_hovered, dark_mode ? ImColor(34, 34, 42) : ImColor(224, 224, 232), dt * 25.0f);
        button::background_active = ImLerp(button::background_active, dark_mode ? ImColor(28, 28, 36) : ImColor(212, 212, 222), dt * 25.0f);
        button::outline = ImLerp(button::outline, dark_mode ? ImColor(70, 70, 84) : ImColor(186, 186, 200), dt * 25.0f);

        checkbox::mark = ImLerp(checkbox::mark, dark_mode ? ImColor(8, 8, 11) : ImColor(255, 255, 255), dt * 12.0f);
        checkbox::background_off = ImLerp(checkbox::background_off, dark_mode ? ImColor(46, 46, 55) : ImColor(208, 208, 218), dt * 25.0f);
        checkbox::circle_inactive = ImLerp(checkbox::circle_inactive, dark_mode ? ImColor(140, 140, 152) : ImColor(120, 120, 134), dt * 25.0f);

        child::background = ImLerp(child::background, dark_mode ? ImColor(16, 16, 21) : ImColor(240, 240, 245), dt * 12.0f);
        child::cap = ImLerp(child::cap, dark_mode ? ImColor(22, 22, 28) : ImColor(230, 230, 236), dt * 12.0f);
        child::padding = 13.0f;
        child::spacing = 13.0f;

        page::text_hov = ImLerp(page::text_hov, dark_mode ? ImColor(238, 238, 244) : ImColor(24, 24, 30), dt * 12.0f);
        page::text = ImLerp(page::text, dark_mode ? ImColor(140, 140, 152) : ImColor(120, 120, 134), dt * 12.0f);
        page::background_active = ImLerp(page::background_active, dark_mode ? ImColor(32, 30, 42) : ImColor(222, 218, 236), dt * 25.0f);
        page::background = ImLerp(page::background, dark_mode ? ImColor(19, 19, 24) : ImColor(238, 238, 243), dt * 25.0f);

        text::text_active = ImLerp(text::text_active, dark_mode ? ImColor(244, 244, 248) : ImColor(18, 18, 24), dt * 12.0f);
        text::text_hov = ImLerp(text::text_hov, dark_mode ? ImColor(198, 198, 210) : ImColor(64, 64, 76), dt * 12.0f);
        text::text = ImLerp(text::text, dark_mode ? ImColor(140, 140, 152) : ImColor(108, 108, 122), dt * 12.0f);
    }

    inline void ApplyTheme()
    {
        accent = velocity_style::accents[0];
        separator = ImColor(52, 53, 61);
        bg::background = ImColor(34, 35, 40, 250);
        child::background = ImColor(26, 27, 31, 250);
        child::cap = ImColor(36, 37, 43);
        child::rounding = velocity_style::cardRounding;
        child::padding = 10.f;
        child::spacing = 5.f;
        page::background_active = accent;
        page::background = ImColor(28, 29, 34);
        page::text_hov = ImColor(235, 236, 242);
        page::text = ImColor(145, 147, 162);
        elements::background_hovered = ImColor(44, 45, 53);
        elements::background = ImColor(25, 26, 30);
        checkbox::mark = ImColor(29, 29, 36);
        checkbox::background_on = accent;
        checkbox::background_off = ImColor(43, 44, 51);
        checkbox::circle_inactive = ImColor(145, 147, 162);
        text::text_active = ImColor(235, 236, 242);
        text::text_hov = ImColor(200, 201, 212);
        text::text = ImColor(145, 147, 162);
        widget::background = ImColor(21, 22, 26);
        widget::outlinecolor = separator;
        button::background = ImColor(29, 30, 35);
        button::background_hovered = ImColor(44, 45, 53);
        button::background_active = ImColor(51, 52, 62);
        button::outline = separator;
        ImGuiStyle& style = ImGui::GetStyle();
        style.FrameRounding = 4.f;
        style.PopupRounding = 5.f;
        style.ScrollbarSize = 6.f;
        style.Colors[ImGuiCol_Text] = text::text_hov;
        style.Colors[ImGuiCol_TextDisabled] = text::text;
        style.Colors[ImGuiCol_Separator] = separator;
        style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
        style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(.72f, .73f, .96f, .45f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(.72f, .73f, .96f, .70f);
        style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(.72f, .73f, .96f, 1.f);
    }

    inline void DrawWindowShadow(const ImVec2& menuSize)
    {
        RectangleShadowSettings shadowSettings;
        shadowSettings.rectPos = ImVec2(0.0f, 0.0f);
        shadowSettings.rectSize = menuSize;
        shadowSettings.sigma = 14.0f;
        shadowSettings.padding = ImVec2(0.0f, 0.0f);
        shadowSettings.rings = 5;
        shadowSettings.spacingBetweenRings = 2;
        shadowSettings.samplesPerCornerSide = 2;
        // Warm dark shadow
        shadowSettings.shadowColor = ImGui::ColorConvertU32ToFloat4(IM_COL32(8, 12, 16, 200));
        shadowSettings.shadowSize = ImVec2(0.0f, 0.0f);
        drawRectangleShadowVerticesAdaptive(shadowSettings);
    }

    inline void DrawMenuBackdrop(ImDrawList* drawList, const ImVec2& min, const ImVec2& max, float rounding, ImTextureID backgroundTexture = nullptr)
    {
        if (drawList == nullptr) {
            return;
        }

        if (backgroundTexture != nullptr) {
            drawList->AddImageRounded(
                backgroundTexture,
                min,
                max,
                ImVec2(0.0f, 0.0f),
                ImVec2(1.0f, 1.0f),
                IM_COL32(255, 255, 255, 255),
                rounding
            );
        } else {
            // Warm slate background
            drawList->AddRectFilled(min, max, IM_COL32(15, 20, 24, 255), rounding);
        }

        // Subtle warm tint overlay
        drawList->AddRectFilled(min, max, IM_COL32(20, 14, 8, 40), rounding);
        // Warm amber border
        drawList->AddRect(min, max, IM_COL32(255, 255, 255, 40), rounding, 0, 1.0f);
    }
}

namespace main_runtime_theme
{
    inline float g_menuHue = .6280488f;
    inline float g_menuSaturation = .3215686f;
    inline float g_menuValue = 1.f;

    // ============================================================
    // THEME SYSTEM
    // ============================================================
    enum ThemeID {
        THEME_DARK_SLATE  = 0,  // default — deep slate + amber
        THEME_MIDNIGHT    = 1,  // near-black + cool blue
        THEME_FOREST      = 2,  // dark green tones
        THEME_BLOOD       = 3,  // crimson dark
        THEME_LIGHT       = 4,  // light warm grey
        THEME_COUNT       = 5
    };
    inline int g_activeTheme = THEME_DARK_SLATE;

    struct ThemePalette {
        const char* name;
        // Backgrounds
        ImU32 bgWindow;       // main menu bg
        ImU32 bgChild;        // child panel
        ImU32 bgCap;          // header/cap
        ImU32 bgContent;      // content host
        ImU32 bgTabBar;       // tab bar
        ImU32 bgStatusBar;    // bottom bar
        // Text
        ImU32 textActive;
        ImU32 textMuted;
        // Borders
        ImU32 border;
        // Accent hue (HSV hue 0-1)
        float accentHue;
        float accentSat;
        float accentVal;
    };

    inline ThemePalette g_themes[THEME_COUNT] = {
        {
            "SLATE",
            IM_COL32(34, 35, 40, 250),
            IM_COL32(26, 27, 31, 250),
            IM_COL32(36, 37, 43, 255),
            IM_COL32(29, 30, 35, 255),
            IM_COL32(25, 26, 30, 255),
            IM_COL32(25, 26, 30, 255),
            IM_COL32(235, 236, 242, 255),
            IM_COL32(145, 147, 162, 255),
            IM_COL32(52, 53, 61, 255),
            .6280488f, .3215686f, 1.f,
        },
        {
            "NIGHT",
            IM_COL32(5, 5, 9, 238),
            IM_COL32(12, 12, 18, 226),
            IM_COL32(16, 16, 24, 234),
            IM_COL32(8, 8, 13, 202),
            IM_COL32(9, 9, 14, 222),
            IM_COL32(9, 9, 14, 216),
            IM_COL32(238, 238, 246, 255),
            IM_COL32(126, 128, 148, 190),
            IM_COL32(34, 34, 46, 180),
            0.66f, 0.25f, 0.96f,
        },
        {
            "FOREST",
            IM_COL32(9, 11, 10, 236),
            IM_COL32(16, 19, 18, 226),
            IM_COL32(21, 25, 23, 234),
            IM_COL32(11, 14, 12, 202),
            IM_COL32(12, 15, 13, 222),
            IM_COL32(12, 15, 13, 216),
            IM_COL32(240, 244, 242, 255),
            IM_COL32(134, 144, 140, 190),
            IM_COL32(38, 46, 42, 180),
            0.66f, 0.25f, 0.96f,
        },
        {
            "BLOOD",
            IM_COL32(12, 8, 9, 236),
            IM_COL32(20, 14, 16, 226),
            IM_COL32(26, 18, 21, 234),
            IM_COL32(14, 10, 11, 202),
            IM_COL32(15, 11, 12, 222),
            IM_COL32(15, 11, 12, 216),
            IM_COL32(246, 240, 242, 255),
            IM_COL32(148, 132, 138, 190),
            IM_COL32(48, 38, 42, 180),
            0.66f, 0.25f, 0.96f,
        },
        {
            "LIGHT",
            IM_COL32(246, 246, 249, 238),
            IM_COL32(238, 238, 243, 228),
            IM_COL32(242, 242, 246, 238),
            IM_COL32(250, 250, 252, 206),
            IM_COL32(244, 244, 247, 222),
            IM_COL32(244, 244, 247, 216),
            IM_COL32(18, 18, 24, 255),
            IM_COL32(120, 120, 134, 190),
            IM_COL32(206, 206, 216, 180),
            0.66f, 0.25f, 0.96f,
        },
    };

    inline void ApplyThemePreset(int themeId)
    {
        if (themeId < 0 || themeId >= THEME_COUNT) return;
        g_activeTheme = themeId;
        const ThemePalette& t = g_themes[themeId];

        // Apply accent hue
        g_menuHue = t.accentHue;
        g_menuSaturation = t.accentSat;
        g_menuValue = t.accentVal;
        ImGui::ColorConvertHSVtoRGB(t.accentHue, t.accentSat, t.accentVal,
            menu[0], menu[1], menu[2]);
        menu[3] = 1.0f;
        c::accent = ImGui::ColorConvertU32ToFloat4(
            IM_COL32((int)(menu[0]*255),(int)(menu[1]*255),(int)(menu[2]*255),255));

        // Apply backgrounds
        c::bg::background   = ImGui::ColorConvertU32ToFloat4(t.bgWindow);
        c::child::background= ImGui::ColorConvertU32ToFloat4(t.bgChild);
        c::child::cap       = ImGui::ColorConvertU32ToFloat4(t.bgCap);

        // Apply text
        c::text::text_active= ImGui::ColorConvertU32ToFloat4(t.textActive);
        c::text::text       = ImGui::ColorConvertU32ToFloat4(t.textMuted);

        // Separator
        c::separator        = ImGui::ColorConvertU32ToFloat4(t.border);
    }
    // ============================================================

    inline ImVec4 GetAccentVec4(float alpha = 1.0f)
    {
        return ImVec4(menu[0], menu[1], menu[2], alpha);
    }

    inline ImU32 GetAccentU32(float alpha = 1.0f)
    {
        return ImGui::ColorConvertFloat4ToU32(GetAccentVec4(alpha));
    }

    inline ImVec4 GetAccentTint(float strength, float alpha = 1.0f)
    {
        return ImVec4(menu[0] * strength, menu[1] * strength, menu[2] * strength, alpha);
    }

    inline ImU32 GetAccentTintU32(float strength, float alpha = 1.0f)
    {
        return ImGui::ColorConvertFloat4ToU32(GetAccentTint(strength, alpha));
    }

    inline void ApplyAccentFromHue()
    {
        ImGui::ColorConvertHSVtoRGB(g_menuHue, g_menuSaturation, g_menuValue, menu[0], menu[1], menu[2]);
        menu[3] = 1.0f;
    }

    inline void ApplyAccentPreset(int preset)
    {
        if (preset < 0 || preset >= IM_ARRAYSIZE(velocity_style::accents)) return;
        const auto color = velocity_style::accents[preset];
        ImGui::ColorConvertRGBtoHSV(color.x, color.y, color.z,
            g_menuHue, g_menuSaturation, g_menuValue);
        ApplyAccentFromHue();
        c::accent = color;
    }

    inline float GetContentPadding()
    {
        return 10.0f;
    }

    inline float GetColumnGap()
    {
        return 10.0f;
    }

    inline float GetChildPadding()
    {
        return 10.0f;
    }

    inline ImVec4 GetSidebarShellBackgroundColor()
    {
        return ImColor(0, 0, 0, 130);
    }

    inline ImVec4 GetActiveTabBackgroundColor()
    {
        return ImColor(0, 0, 0, 150);
    }

    inline void ApplyThemeState()
    {
        c::ApplyTheme();
        c::scale = 1.f;
        c::widget_scale = 1.f;
        const auto& palette = g_themes[g_activeTheme];
        c::accent = GetAccentVec4();
        c::bg::background = ImGui::ColorConvertU32ToFloat4(palette.bgWindow);
        c::child::background = ImGui::ColorConvertU32ToFloat4(palette.bgChild);
        c::child::cap = ImGui::ColorConvertU32ToFloat4(palette.bgCap);
        c::separator = ImGui::ColorConvertU32ToFloat4(palette.border);
        c::widget::outlinecolor = c::separator;
        c::checkbox::background_on = c::accent;
        c::text::text_active = ImGui::ColorConvertU32ToFloat4(palette.textActive);
        c::text::text = ImGui::ColorConvertU32ToFloat4(palette.textMuted);
        c::page::background_active = c::accent;
        c::page::text = c::text::text;
        auto& style = ImGui::GetStyle();
        style.ItemSpacing = ImVec2(8.f, 5.f);
        style.Colors[ImGuiCol_Text] = c::text::text_hov;
        style.Colors[ImGuiCol_TextDisabled] = c::text::text;
        style.Colors[ImGuiCol_Separator] = c::separator;
    }

}

#endif // IMGUI_SETTINGS_H

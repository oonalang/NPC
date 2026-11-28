
// ================================================================================
// Community links:
// - @imguisource_bot
// - @ImGui_Source_FIXNEY (ImGui Source)
// - @il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/game_overlay.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/config.h"

#include "imgui_internal.h"

#include <ctime>

#include <cmath>
#include <cstdio>

namespace
{
    // Two-color wordmark: the part after `name_accent_from` is drawn in the accent.
    float wordmark(ImDrawList* dl, ImVec2 pos, float alpha)
    {
        const char* split = config::name + config::name_accent_from;
        draw::text(dl, fonts::heading(), pos, colors::with_alpha(colors::text, alpha), config::name, split);
        const float first = draw::measure(fonts::heading(), config::name, split).x;
        draw::text(dl, fonts::heading(), pos + ImVec2(first, 0.f), colors::accent(alpha), split);
        return draw::measure(fonts::heading(), config::name).x;
    }

    void draw_watermark(ImDrawList* dl, const rect& screen)
    {
        // The frame rate is sampled twice a second, so the number is readable.
        static float shown_fps = 0.f, sampled_at = -1.f;
        if (anim::now() - sampled_at > 0.5f)
        {
            shown_fps  = ImGui::GetIO().Framerate;
            sampled_at = anim::now();
        }
        const std::time_t now = std::time(nullptr);
        std::tm time{};
        if (const auto* local = std::localtime(&now)) time = *local;
        char fps[16], clock[16];
        snprintf(fps, sizeof(fps), "%d fps", (int)(shown_fps + 0.5f));
        snprintf(clock, sizeof(clock), "%02d:%02d", time.tm_hour, time.tm_min);
        const char* parts[] = { config::username, fps, clock };

        float width = draw::measure(fonts::heading(), config::name).x + 28.f;
        for (const char* part : parts)
            width += draw::measure(fonts::label(), part).x + 25.f;

        const rect pill = rect::from_size(screen.min + ImVec2(18.f, 18.f), ImVec2(width, 32.f));
        dl->AddRectFilled(pill.min, pill.max, colors::with_alpha(colors::background, 0.88f), 10.f);
        dl->AddRect(pill.min, pill.max, colors::line_hot, 10.f);

        float x = pill.min.x + 14.f;
        x += wordmark(dl, ImVec2(x, pill.center().y - draw::cap_center(fonts::heading())), 1.f);
        for (const char* part : parts)
        {
            x += 12.f;
            dl->AddLine(ImVec2(x, pill.min.y + 10.f), ImVec2(x, pill.max.y - 10.f), colors::line_hot);
            x += 13.f;
            draw::text(dl, fonts::label(), rect(ImVec2(x, pill.min.y), ImVec2(x + 200.f, pill.max.y)), colors::text_muted, part);
            x += draw::measure(fonts::label(), part).x;
        }
    }

    void draw_hint(ImDrawList* dl, const rect& screen, ImGuiKey key, float alpha)
    {
        const char* key_text = "Menu";
        (void)key;
        const char* label    = "to open the menu";
        const float key_w    = draw::measure(fonts::value(), key_text).x + 18.f;
        const float width    = key_w + draw::measure(fonts::label(), label).x + 36.f;
        const float rise     = (1.f - alpha) * 8.f;
        const rect pill = rect::from_size(ImVec2(screen.center().x - width * 0.5f, screen.max.y - 64.f + rise), ImVec2(width, 36.f));

        dl->AddRectFilled(pill.min, pill.max, colors::with_alpha(colors::background, 0.9f * alpha), 18.f);
        dl->AddRect(pill.min, pill.max, colors::with_alpha(colors::line_hot, alpha), 18.f);
        rect line = pill.inset(9.f, 0.f);
        const rect cap = line.cut_left(key_w, 9.f).align_center(ImVec2(key_w, 22.f));
        dl->AddRectFilled(cap.min, cap.max, colors::accent(alpha), 6.f);
        draw::text(dl, fonts::value(), cap, colors::with_alpha(colors::on_accent, alpha), key_text, 0.5f);
        draw::text(dl, fonts::label(), line, colors::with_alpha(colors::text, alpha), label);
    }
}

namespace game_overlay
{
    void draw(ImDrawList* dl, const rect& screen, const options& o)
    {
        const ImVec2 center = screen.center();
        if (o.fov_circle)
        {
            // Radius of the aim cone on screen, for a 90 degree game field of view.
            const float radius = std::tan(o.fov_degrees * 0.5f * IM_PI / 180.f) * screen.width() * 0.5f;
            dl->AddCircle(center, radius, colors::rgb(0x000000, 0.5f), 0, 3.f);
            dl->AddCircle(center, radius, o.fov_color, 0, 1.5f);
        }
        if (o.crosshair)
            draw_crosshair(dl, center, o.crosshair_color, o.crosshair_size, o.crosshair_gap);
        if (o.watermark)
            draw_watermark(dl, screen);
        if (o.menu_visible < 0.99f)
            draw_hint(dl, screen, o.menu_key, 1.f - o.menu_visible);
    }

    void draw_crosshair(ImDrawList* dl, ImVec2 c, ImU32 color, float length, float gap, float scale)
    {
        c = ImFloor(c) + ImVec2(0.5f, 0.5f);
        const float g = gap * scale, s = length * scale;
        const ImVec2 arms[4][2] = {
            { ImVec2(-g - s, 0.f), ImVec2(-g, 0.f) }, { ImVec2(g, 0.f), ImVec2(g + s, 0.f) },
            { ImVec2(0.f, -g - s), ImVec2(0.f, -g) }, { ImVec2(0.f, g), ImVec2(0.f, g + s) },
        };
        for (const auto& arm : arms)
            dl->AddLine(c + arm[0], c + arm[1], colors::rgb(0x000000, 0.7f), 2.f + 2.f * scale);
        for (const auto& arm : arms)
            dl->AddLine(c + arm[0], c + arm[1], color, 2.f * scale);
    }
}

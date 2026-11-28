
// ================================================================================
// Uploaded to @imguisource_bot
// Sub: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Sub: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "app/gui.h"
#include "app/config_service.h"
#include "core/model_renderer.h"
#include "core/texture.h"
#include "helpers/color_picker.h"
#include "helpers/draw.h"
#include "helpers/dropdown.h"
#include "helpers/fonts.h"
#include "helpers/game_overlay.h"
#include "helpers/icons.h"
#include "helpers/rail.h"
#include "helpers/text_field.h"
#include "helpers/toast.h"
#include "helpers/widgets.h"
#include "helpers/weapon_art.h"
#include "pages/configs_page.h"
#include "pages/settings_page.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/config.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cmath>
#include <cstdio>

namespace
{
    enum class page { aimbot, visuals, misc, skins, configs, settings, count };

    struct app_state
    {
        page                       current   = page::aimbot;
        bool                       menu_open = true;
        float                      menu_t    = 1.f;   // eased 0 hidden .. 1 open
        config_service::features   features;
        configs_page::state        configs;
        settings_page::state       settings;
        texture                    backdrop;
        ImVec2                     last_centered{};
        bool                       placed    = false;
        bool                       recenter  = false;
    } app;

    constexpr const char* window_name = "##kestrel-menu";

    float approach(float value, float target, float speed)
    {
        return value + (target - value) * (1.f - std::exp(-speed * ImGui::GetIO().DeltaTime));
    }

    void close_overlays()
    {
        dropdown::close();
        color_picker::close();
        text_field::unfocus();
    }

    void update_menu_key()
    {
        const ImGuiKey key = app.settings.menu_key;
        if (key == ImGuiKey_None || widgets::is_listening() || text_field::any_focused())
            return;
        if (ImGui::IsKeyPressed(key, false))
        {
            app.menu_open = !app.menu_open;
            if (!app.menu_open)
                close_overlays();
        }
    }

    void update_theme()
    {
        // The accent eases to a newly picked one.
        ImU32& accent = colors::accent_storage();
        const ImU32 target = colors::rgb(config::accents[app.settings.accent]);
        accent = colors::mix(accent, target, 1.f - std::exp(-10.f * ImGui::GetIO().DeltaTime));
        auto close_to = [](ImU32 a, ImU32 b)
        {
            for (int shift = 0; shift < 24; shift += 8)
                if (std::abs((int)((a >> shift) & 0xFF) - (int)((b >> shift) & 0xFF)) > 2)
                    return false;
            return true;
        };
        if (close_to(accent, target))
            accent = target;
    }

    void draw_game(const rect& screen)
    {
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        dl->AddRectFilled(screen.min, screen.max, colors::backdrop);
        draw::image_cover(dl, app.backdrop, screen);
        // The game darkens behind the open menu, by as much as Settings says.
        const float dim = 0.12f + app.settings.dim / 100.f * app.menu_t;
        dl->AddRectFilled(screen.min, screen.max, colors::rgb(0x000000, dim));

        const aimbot_page::legit_settings& legit = app.features.aimbot.legit;
        const visuals_page::screen_settings& overlay = app.features.visuals.screen;
        game_overlay::options o;
        o.watermark       = overlay.watermark;
        o.crosshair       = overlay.crosshair;
        o.crosshair_color = overlay.crosshair_color;
        o.crosshair_size  = overlay.crosshair_size;
        o.crosshair_gap   = overlay.crosshair_gap;
        o.fov_circle      = legit.enabled && legit.draw_fov;
        o.fov_degrees     = legit.fov;
        o.fov_color       = legit.fov_color;
        o.menu_visible    = app.menu_t;
        o.menu_key        = app.settings.menu_key;
        game_overlay::draw(dl, screen, o);
    }

    void draw_status_bar(ImDrawList* dl, const rect& bar)
    {
        rect line = bar.inset(layout::content_pad, 0.f);
        const float own = 1.f - toast::presence();   // the bar's own content gives way to messages

        // Right: the menu key.
        const char* key_text  = "Menu";
        const char* hide_text = "hides the menu";
        draw::text(dl, fonts::caption(), line, widgets::faded(colors::text_faint), hide_text, 1.f);
        line.cut_right(draw::measure(fonts::caption(), hide_text).x, 8.f);
        const float key_w = draw::measure(fonts::value(), key_text).x + 14.f;
        const rect  cap   = line.cut_right(key_w, 16.f).align_center(ImVec2(key_w, 20.f));
        dl->AddRectFilled(cap.min, cap.max, widgets::faded(colors::raised), 5.f);
        dl->AddRect(cap.min, cap.max, widgets::faded(colors::line_hot), 5.f);
        draw::text(dl, fonts::value(), cap, widgets::faded(colors::text_muted), key_text, 0.5f);

        // Left: account and version, or a notification.
        rect left = line;
        if (own > 0.01f)
        {
            rect content = left;
            icons::draw(dl, icons::icon::user, content.cut_left(16.f, 8.f).center(), widgets::faded(colors::with_alpha(colors::text_muted, own)));
            draw::text(dl, fonts::label(), content, widgets::faded(colors::with_alpha(colors::text, own)), config::username);
            content.cut_left(draw::measure(fonts::label(), config::username).x, 12.f);
            const rect divider = content.cut_left(1.f, 12.f).align_center(ImVec2(1.f, 14.f));
            dl->AddRectFilled(divider.min, divider.max, widgets::faded(colors::with_alpha(colors::line_hot, own)));
            char version[32];
            snprintf(version, sizeof(version), "Version %s", config::version);
            draw::text(dl, fonts::caption(), content, widgets::faded(colors::with_alpha(colors::text_faint, own)), version);
        }
        toast::render(dl, bar, left);
    }

    void draw_page(const rect& area)
    {
        const rect r = widgets::begin_fade_in("page-fade", (int)app.current, area);
        config_service::features& f = app.features;
        switch (app.current)
        {
        case page::aimbot:  aimbot_page::render(r, f.aimbot); break;
        case page::visuals: visuals_page::render(r, f.visuals); break;
        case page::misc:    misc_page::render(r, f.misc); break;
        case page::skins:   skins_page::render(r, f.skins); break;
        case page::configs:
            config_service::handle(configs_page::render(r, app.configs, config_service::entries(), config_service::active()), f);
            break;
        case page::settings:
        {
            switch (settings_page::render(r, app.settings))
            {
            case settings_page::request::center_menu:
                app.recenter = true;
                toast::show(toast::kind::info, "Menu moved back to the center");
                break;
            case settings_page::request::reset_all:
                app.settings = settings_page::state{};
                toast::show(toast::kind::info, "Menu settings reset");
                break;
            default:
                break;
            }
            break;
        }
        default:
            break;
        }
        widgets::end_fade_in();
    }

    void draw_menu(const rect& screen)
    {
        const ImVec2 size     = config::menu_size;
        const ImVec2 centered = ImFloor(screen.center() - size * 0.5f);

        // Keep the menu centered when the window is resized, plus wherever the user dragged it.
        ImVec2 offset(0.f, 0.f);
        if (ImGuiWindow* existing = ImGui::FindWindowByName(window_name); existing && app.placed && !app.recenter)
            offset = existing->Pos - app.last_centered;
        app.last_centered = centered;
        app.placed   = true;
        app.recenter = false;

        const bool overlay_open = dropdown::is_open() || color_picker::is_open();
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_NoScrollWithMouse;
        if (overlay_open)
            flags |= ImGuiWindowFlags_NoMove;
        if (!app.menu_open)
            flags |= ImGuiWindowFlags_NoInputs;

        ImGui::SetNextWindowPos(centered + offset);
        ImGui::SetNextWindowSize(size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::Begin(window_name, nullptr, flags);
        ImGui::PopStyleVar(2);

        ImDrawList* dl    = ImGui::GetWindowDrawList();
        const int   first = dl->VtxBuffer.Size;
        const rect  panel = rect::from_size(ImGui::GetWindowPos(), size);
        const float t     = anim::ease_out_cubic(app.menu_t);

        draw::shadow(ImGui::GetBackgroundDrawList(), panel, config::corner_radius, colors::with_alpha(colors::shadow, t), 40.f, ImVec2(0.f, 16.f));
        dl->AddRectFilled(panel.min, panel.max, colors::background, config::corner_radius);

        rect body = panel;
        const rect rail_area = body.cut_left(layout::rail_w);
        const rect status    = body.cut_bottom(layout::status_h);
        dl->AddRectFilled(rail_area.min, rail_area.max, colors::rail, config::corner_radius, ImDrawFlags_RoundCornersLeft);
        dl->AddRectFilled(status.min, status.max, colors::rail, config::corner_radius, ImDrawFlags_RoundCornersBottomRight);
        dl->AddLine(ImVec2(rail_area.max.x, panel.min.y), ImVec2(rail_area.max.x, panel.max.y), colors::line);
        dl->AddLine(status.min, ImVec2(status.max.x, status.min.y), colors::line);

        if (overlay_open)
            ImGui::BeginDisabled();
        dl->PushClipRect(body.min, body.max, true);
        draw_page(body);
        dl->PopClipRect();

        if (overlay_open)
            ImGui::EndDisabled();

        draw_status_bar(dl, status);

        // The rail comes last: when it opens it lies over the page.
        const rail::item items[] = {
            { icons::icon::aimbot,   "Aimbot" },
            { icons::icon::visuals,  "Visuals" },
            { icons::icon::misc,     "Misc" },
            { icons::icon::skins,    "Skins" },
            { icons::icon::configs,  "Configs" },
            { icons::icon::settings, "Settings" },
        };
        const int clicked = rail::render(rail_area, items, (int)page::count, (int)app.current, !overlay_open && app.menu_open);
        if (clicked >= 0 && clicked != (int)app.current)
        {
            app.current = (page)clicked;
            text_field::unfocus();
        }
        dl->AddRect(panel.min, panel.max, colors::line_hot, config::corner_radius);

        // Opening and closing: the whole menu fades and settles from 97 % to full size.
        if (t < 0.999f)
        {
            const float  scale  = 0.97f + 0.03f * t;
            const ImVec2 center = panel.center();
            for (int i = first; i < dl->VtxBuffer.Size; ++i)
            {
                ImDrawVert& v = dl->VtxBuffer[i];
                v.pos = center + (v.pos - center) * scale;
                v.col = colors::with_alpha(v.col, t);
            }
        }

        ImGui::End();
    }
}

namespace gui
{
    const wchar_t* title()
    {
        return config::window_title;
    }

    void initialize()
    {
        static bool configured = false;
        app.placed = false;
        app.recenter = true;
        textures::initialize();
        fonts::load();
        icons::load();
        weapon_art::load();
        model_renderer::initialize();

        ImGuiStyle& style = ImGui::GetStyle();
        style.DisabledAlpha = 1.f;   // dimming is done by the widgets themselves
        style.AntiAliasedLinesUseTex = false;

        if (!configured) {
            config_service::initialize(app.features);
            configured = true;
        }
    }

    bool visible()
    {
        return app.menu_open || app.menu_t > 0.f;
    }

    void toggle()
    {
        app.menu_open = !app.menu_open;
        if (!app.menu_open) close_overlays();
    }

    void cancel_touch()
    {
        widgets::cancel_touch();
    }

    void shutdown()
    {
        close_overlays();
        widgets::cancel_touch();
        model_renderer::shutdown();
        textures::release_all();
    }

    void render()
    {
        const rect screen = rect::from_size(ImVec2(0.f, 0.f), ImGui::GetIO().DisplaySize);

        update_menu_key();
        update_theme();
        app.menu_t = approach(app.menu_t, app.menu_open ? 1.f : 0.f, app.menu_open ? 12.f : 16.f);
        if (std::fabs(app.menu_t - (app.menu_open ? 1.f : 0.f)) < 0.002f)
            app.menu_t = app.menu_open ? 1.f : 0.f;

        draw_game(screen);
        if (app.menu_t > 0.f)
            draw_menu(screen);

        dropdown::render();
        color_picker::render();
        widgets::finish_touch_frame();
    }

}

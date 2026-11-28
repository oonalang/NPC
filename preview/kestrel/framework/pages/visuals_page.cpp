
// ================================================================================
// Телеграм экосистема:
// - Бот: t.me/imguisource_bot
// - Канал 1: t.me/ImGui_Source_FIXNEY (ImGui Source)
// - Канал 2: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "pages/visuals_page.h"
#include "helpers/draw.h"
#include "helpers/esp_preview.h"
#include "helpers/fonts.h"
#include "helpers/game_overlay.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

namespace visuals_page
{
    namespace
    {
        void draw_preview(const rect& r, const player_settings& p)
        {
            const rect body = widgets::begin_card("preview", "Preview", r);
            esp_preview::style style;
            style.box            = p.enabled && p.box;
            style.box_shape      = p.box_shape == 0 ? esp_preview::box_kind::full : esp_preview::box_kind::corners;
            style.box_color      = p.box_color;
            style.name           = p.enabled && p.name;
            style.health         = p.enabled && p.health;
            style.distance       = p.enabled && p.distance;
            style.weapon         = p.enabled && p.weapon;
            style.skeleton       = p.enabled && p.skeleton;
            style.skeleton_color = p.skeleton_color;
            style.chams          = p.enabled && p.chams;
            style.chams_color    = p.chams_color;
            esp_preview::draw("esp", ImGui::GetWindowDrawList(), rect(body.min, ImVec2(body.max.x, r.max.y - 1.f)), style);
            widgets::end_card();
        }

        void draw_players(rect left, rect right, player_settings& s)
        {
            const char* shapes[] = { "Full", "Corners" };

            rect body = widgets::begin_card("esp", "ESP", left.cut_top(layout::card_h(6), layout::card_gap), &s.enabled);
            widgets::toggle_color_row("box", "Bounding box", &s.box, &s.box_color, body.cut_top(layout::row_h));
            widgets::combo_row("box-shape", "Box style", &s.box_shape, shapes, 2, body.cut_top(layout::row_h));
            widgets::toggle_row("name", "Name", &s.name, body.cut_top(layout::row_h));
            widgets::toggle_row("health", "Health bar", &s.health, body.cut_top(layout::row_h));
            widgets::toggle_row("distance", "Distance", &s.distance, body.cut_top(layout::row_h));
            widgets::toggle_row("weapon", "Weapon", &s.weapon, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("model", "Model", left.cut_top(layout::card_h(3)));
            widgets::toggle_color_row("skeleton", "Skeleton", &s.skeleton, &s.skeleton_color, body.cut_top(layout::row_h));
            widgets::toggle_color_row("chams", "Chams", &s.chams, &s.chams_color, body.cut_top(layout::row_h));
            widgets::toggle_row("walls", "Through walls", &s.through_walls, body.cut_top(layout::row_h));
            widgets::end_card();

            draw_preview(right, s);
        }

        // The crosshair at twice its size on a dark scene, so length and gap can be judged.
        void draw_crosshair_preview(const rect& r, const screen_settings& s)
        {
            const rect body = widgets::begin_card("crosshair-preview", "Crosshair preview", r);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const rect scene(body.min, ImVec2(body.max.x, r.max.y - layout::card_pad));
            draw::gradient_rect(dl, scene, widgets::faded(colors::scene_top), widgets::faded(colors::scene_bottom),
                                layout::control_radius, draw::direction::vertical);
            const float on = anim::follow(widgets::key("crosshair-preview", "on"), s.crosshair ? 1.f : 0.f, 12.f);
            game_overlay::draw_crosshair(dl, scene.center(), widgets::faded(colors::with_alpha(s.crosshair_color, 0.25f + 0.75f * on)),
                                         s.crosshair_size, s.crosshair_gap, 2.f);
            draw::text(dl, fonts::caption(), scene.inset(12.f, 0.f).cut_bottom(28.f), widgets::faded(colors::text_faint), "2×", 1.f);
            widgets::end_card();
        }

        void draw_screen(rect left, rect right, screen_settings& s)
        {
            rect body = widgets::begin_card("crosshair", "Custom crosshair", left.cut_top(layout::card_h(1, 2), layout::card_gap), &s.crosshair);
            widgets::color_row("crosshair-color", "Color", &s.crosshair_color, body.cut_top(layout::row_h));
            widgets::slider_row("crosshair-size", "Length", &s.crosshair_size, 2.f, 16.f, "%.0f px", body.cut_top(layout::slider_row_h));
            widgets::slider_row("crosshair-gap", "Gap", &s.crosshair_gap, 0.f, 10.f, "%.0f px", body.cut_top(layout::slider_row_h));
            widgets::end_card();

            body = widgets::begin_card("overlay", "Overlay", left.cut_top(layout::card_h(3)));
            widgets::toggle_row("watermark", "Watermark", &s.watermark, body.cut_top(layout::row_h));
            widgets::toggle_color_row("hit-marker", "Hit marker", &s.hit_marker, &s.hit_marker_color, body.cut_top(layout::row_h));
            widgets::toggle_row("spectators", "Spectator list", &s.spectators, body.cut_top(layout::row_h));
            widgets::end_card();

            draw_crosshair_preview(right.cut_top(layout::card_h(1, 2) + layout::card_gap + layout::card_h(3)), s);
        }

        void draw_world(rect left, rect right, world_settings& s)
        {
            rect body = widgets::begin_card("world", "World", left.cut_top(layout::card_h(1, 1), layout::card_gap));
            widgets::slider_row("night", "Night mode", &s.night_mode, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::toggle_row("fog", "Remove fog", &s.no_fog, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("effects", "Effects", left.cut_top(layout::card_h(3, 1)));
            widgets::toggle_row("flash", "Remove flash", &s.no_flash, body.cut_top(layout::row_h));
            widgets::toggle_row("smoke", "Remove smoke", &s.no_smoke, body.cut_top(layout::row_h));
            widgets::toggle_row("view-recoil", "Remove view punch", &s.no_recoil_view, body.cut_top(layout::row_h));
            widgets::slider_row("view-fov", "Camera FOV", &s.view_fov, 60.f, 130.f, "%.0f°", body.cut_top(layout::slider_row_h));
            widgets::end_card();

            body = widgets::begin_card("items", "Items", right.cut_top(layout::card_h(3, 1), layout::card_gap), &s.items);
            widgets::toggle_color_row("guns", "Dropped weapons", &s.dropped_guns, &s.gun_color, body.cut_top(layout::row_h));
            widgets::toggle_color_row("grenades", "Grenades", &s.grenades, &s.grenade_color, body.cut_top(layout::row_h));
            widgets::toggle_row("objective", "Objective", &s.objective, body.cut_top(layout::row_h));
            widgets::slider_row("distance", "Max distance", &s.max_distance, 10.f, 200.f, "%.0f m", body.cut_top(layout::slider_row_h), 5.f);
            widgets::end_card();

            body = widgets::begin_card("radar", "Radar", right.cut_top(layout::card_h(2, 1)), &s.radar);
            widgets::toggle_row("radar-enemies", "Enemies", &s.radar_enemies, body.cut_top(layout::row_h));
            widgets::toggle_row("radar-items", "Items", &s.radar_items, body.cut_top(layout::row_h));
            widgets::slider_row("radar-range", "Range", &s.radar_range, 10.f, 150.f, "%.0f m", body.cut_top(layout::slider_row_h), 5.f);
            widgets::end_card();
        }
    }

    void render(const rect& area, state& s)
    {
        ImGui::PushID("visuals");
        rect page = area;
        rect header = page.cut_top(layout::header_h).inset(layout::content_pad, 0.f);
        header = widgets::page_header(header, "Visuals", "What you see through walls and on screen");

        const char* tabs[] = { "Players", "World", "Screen" };
        const float tabs_w = widgets::segment_width(tabs, 3);
        widgets::segment("tabs", tabs, 3, &s.tab, header.align_right(ImVec2(tabs_w, layout::segment_h)));

        rect content = widgets::begin_fade_in("tab-fade", s.tab, page.inset(layout::content_pad, 0.f));
        content.max.y -= layout::content_pad;
        const float column = s.tab == 0 ? layout::visuals_left_w : (content.width() - layout::column_gap) * 0.5f;
        rect left  = content.cut_left(column, layout::column_gap);
        rect right = content;

        ImGui::PushID(s.tab);
        if (s.tab == 0)      draw_players(left, right, s.players);
        else if (s.tab == 1) draw_world(left, right, s.world);
        else                 draw_screen(left, right, s.screen);
        ImGui::PopID();
        widgets::end_fade_in();
        ImGui::PopID();
    }
}

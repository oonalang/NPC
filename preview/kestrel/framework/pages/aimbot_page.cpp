
// ================================================================================
// Telegram bot: t.me/imguisource_bot
// Telegram channel (ImGui Source): t.me/ImGui_Source_FIXNEY
// Telegram channel (shit src 🧨): t.me/il2cpp_src
// ================================================================================

#include "pages/aimbot_page.h"
#include "helpers/widgets.h"
#include "theme/layout.h"

namespace aimbot_page
{
    namespace
    {
        void draw_legit(rect left, rect right, legit_settings& s)
        {
            const char* targets[] = { "Head", "Neck", "Chest", "Nearest" };

            rect body = widgets::begin_card("general", "General", left.cut_top(layout::card_h(4), layout::card_gap), &s.enabled);
            widgets::keybind_row("key", "Aim key", &s.key, body.cut_top(layout::row_h));
            widgets::combo_row("target", "Target", &s.target, targets, 4, body.cut_top(layout::row_h));
            widgets::toggle_row("visible", "Visible only", &s.visible_only, body.cut_top(layout::row_h));
            widgets::toggle_row("team", "Ignore teammates", &s.team_check, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("rcs", "Recoil control", left.cut_top(layout::card_h(1, 1)), &s.rcs);
            widgets::slider_row("strength", "Strength", &s.rcs_strength, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::toggle_row("standalone", "Also without aim", &s.rcs_standalone, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("precision", "Precision", right.cut_top(layout::card_h(1, 3), layout::card_gap));
            widgets::slider_row("fov", "Field of view", &s.fov, 1.f, 30.f, "%.1f°", body.cut_top(layout::slider_row_h), 0.5f);
            widgets::slider_row("smoothing", "Smoothing", &s.smoothing, 1.f, 20.f, "%.1f", body.cut_top(layout::slider_row_h), 0.5f);
            widgets::slider_row("reaction", "Reaction time", &s.reaction_ms, 0.f, 300.f, "%.0f ms", body.cut_top(layout::slider_row_h), 5.f);
            widgets::toggle_color_row("draw-fov", "Draw FOV circle", &s.draw_fov, &s.fov_color, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("humanize", "Humanizer", right.cut_top(layout::card_h(0, 2)), &s.humanize);
            widgets::slider_row("curve", "Curve", &s.curve, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::slider_row("jitter", "Jitter", &s.jitter, 0.f, 50.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::end_card();
        }

        void draw_rage(rect left, rect right, rage_settings& s)
        {
            const char* priorities[] = { "Head", "Body", "Adaptive" };

            rect body = widgets::begin_card("general", "General", left.cut_top(layout::card_h(4), layout::card_gap), &s.enabled);
            widgets::toggle_row("silent", "Silent aim", &s.silent, body.cut_top(layout::row_h));
            widgets::toggle_row("auto-fire", "Auto fire", &s.auto_fire, body.cut_top(layout::row_h));
            widgets::toggle_row("auto-wall", "Shoot through walls", &s.auto_wall, body.cut_top(layout::row_h));
            widgets::combo_row("priority", "Priority", &s.priority, priorities, 3, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("hitboxes", "Hitboxes", left.cut_top(layout::card_h(4)));
            widgets::toggle_row("head", "Head", &s.hit_head, body.cut_top(layout::row_h));
            widgets::toggle_row("chest", "Chest", &s.hit_chest, body.cut_top(layout::row_h));
            widgets::toggle_row("stomach", "Stomach", &s.hit_stomach, body.cut_top(layout::row_h));
            widgets::toggle_row("limbs", "Arms and legs", &s.hit_limbs, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("accuracy", "Accuracy", right.cut_top(layout::card_h(0, 3), layout::card_gap));
            widgets::slider_row("hit-chance", "Hit chance", &s.hit_chance, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::slider_row("min-damage", "Minimum damage", &s.min_damage, 1.f, 100.f, "%.0f", body.cut_top(layout::slider_row_h));
            widgets::slider_row("multipoint", "Multipoint", &s.multipoint, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::end_card();

            body = widgets::begin_card("automation", "Automation", right.cut_top(layout::card_h(2)));
            widgets::toggle_row("auto-scope", "Auto scope", &s.auto_scope, body.cut_top(layout::row_h));
            widgets::toggle_row("auto-stop", "Auto stop", &s.auto_stop, body.cut_top(layout::row_h));
            widgets::end_card();
        }

        void draw_trigger(rect left, rect right, trigger_settings& s)
        {
            rect body = widgets::begin_card("trigger", "Triggerbot", left.cut_top(layout::card_h(3, 1)), &s.enabled);
            widgets::keybind_row("key", "Trigger key", &s.key, body.cut_top(layout::row_h));
            widgets::slider_row("delay", "Delay", &s.delay_ms, 0.f, 250.f, "%.0f ms", body.cut_top(layout::slider_row_h), 5.f);
            widgets::toggle_row("burst", "Burst fire", &s.burst, body.cut_top(layout::row_h));
            widgets::toggle_row("head-only", "Head only", &s.head_only, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("filters", "Filters", right.cut_top(layout::card_h(3), layout::card_gap));
            widgets::toggle_row("smoke", "Not through smoke", &s.ignore_smoke, body.cut_top(layout::row_h));
            widgets::toggle_row("flash", "Not while flashed", &s.ignore_flash, body.cut_top(layout::row_h));
            widgets::toggle_row("scoped", "Scoped only", &s.scoped_only, body.cut_top(layout::row_h));
            widgets::end_card();

            body = widgets::begin_card("hitboxes", "Hitboxes", right.cut_top(layout::card_h(4)));
            widgets::toggle_row("head", "Head", &s.hit_head, body.cut_top(layout::row_h));
            widgets::toggle_row("chest", "Chest", &s.hit_chest, body.cut_top(layout::row_h));
            widgets::toggle_row("stomach", "Stomach", &s.hit_stomach, body.cut_top(layout::row_h));
            widgets::toggle_row("limbs", "Arms and legs", &s.hit_limbs, body.cut_top(layout::row_h));
            widgets::end_card();
        }
    }

    void render(const rect& area, state& s)
    {
        ImGui::PushID("aimbot");
        rect page = area;
        rect header = page.cut_top(layout::header_h).inset(layout::content_pad, 0.f);
        header = widgets::page_header(header, "Aimbot", "Target selection and aim assistance");

        const char* tabs[] = { "Legit", "Rage", "Trigger" };
        const float tabs_w = widgets::segment_width(tabs, 3);
        widgets::segment("tabs", tabs, 3, &s.tab, header.align_right(ImVec2(tabs_w, layout::segment_h)));

        rect content = widgets::begin_fade_in("tab-fade", s.tab, page.inset(layout::content_pad, 0.f));
        content.max.y -= layout::content_pad;
        const float column = (content.width() - layout::column_gap) * 0.5f;
        rect left  = content.cut_left(column, layout::column_gap);
        rect right = content;

        ImGui::PushID(s.tab);
        switch (s.tab)
        {
        case 0:  draw_legit(left, right, s.legit); break;
        case 1:  draw_rage(left, right, s.rage); break;
        default: draw_trigger(left, right, s.trigger); break;
        }
        ImGui::PopID();
        widgets::end_fade_in();
        ImGui::PopID();
    }
}

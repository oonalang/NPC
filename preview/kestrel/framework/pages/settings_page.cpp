
// ================================================================================
// Эксклюзив от @imguisource_bot
// Канал: @ImGui_Source_FIXNEY (ImGui Source)
// Резерв: @il2cpp_src (shit src 🧨)
// ================================================================================

#include "pages/settings_page.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

namespace settings_page
{
    namespace
    {
        const char* accent_names[] = { "Violet", "Lavender", "Orchid", "Rose", "Periwinkle" };
        constexpr int accent_count = IM_ARRAYSIZE(config::accents);

        void draw_menu(const rect& r, state& s)
        {
            rect body = widgets::begin_card("menu", "Menu", r);
            widgets::keybind_row("menu-key", "Open / close key", &s.menu_key, body.cut_top(layout::row_h));
            widgets::slider_row("dim", "Darken game behind menu", &s.dim, 0.f, 80.f, "%.0f%%", body.cut_top(layout::slider_row_h));
            widgets::end_card();
        }

        void draw_accent(const rect& r, state& s)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            rect body = widgets::begin_card("accent", "Accent", r);
            draw::text(dl, fonts::label(), body.cut_top(layout::row_h - 8.f), widgets::faded(colors::text_muted), accent_names[s.accent]);

            rect dots = body.cut_top(layout::accent_dot + 8.f);
            for (int i = 0; i < accent_count; ++i)
            {
                const rect dot = dots.cut_left(layout::accent_dot, 12.f).align_center(ImVec2(layout::accent_dot, layout::accent_dot));
                ImGui::PushID(i);
                bool hovered = false;
                if (widgets::pressable("accent", dot, &hovered))
                    s.accent = i;
                const float hover    = anim::follow(widgets::key("accent", "hover"), hovered ? 1.f : 0.f, 16.f);
                const float selected = anim::follow(widgets::key("accent", "selected"), s.accent == i ? 1.f : 0.f, 14.f);
                ImGui::PopID();

                const float radius = layout::accent_dot * 0.5f - 2.f + hover * 1.5f;
                dl->AddCircleFilled(dot.center(), radius, widgets::faded(colors::rgb(config::accents[i])));
                if (selected > 0.01f)
                {
                    dl->AddCircle(dot.center(), layout::accent_dot * 0.5f + 3.f, widgets::faded(colors::with_alpha(colors::text, selected)), 0, 1.5f);
                    icons::draw(dl, icons::icon::check, dot.center(), widgets::faded(colors::with_alpha(colors::on_accent, selected)));
                }
            }
            widgets::end_card();
        }

        request draw_actions(const rect& r)
        {
            request out = request::none;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            rect body = widgets::begin_card("actions", "Reset", r);
            draw::text(dl, fonts::body(), body.cut_top(30.f), widgets::faded(colors::text_muted), "Features, skins and configs stay as they are.");
            rect buttons = body.cut_top(layout::button_h);
            const float half = (buttons.width() - 8.f) * 0.5f;
            if (widgets::button("center", "Center the menu", icons::icon::count, buttons.cut_left(half, 8.f)))
                out = request::center_menu;
            if (widgets::button("reset", "Reset settings", icons::icon::reset, buttons, widgets::button_style::danger))
                out = request::reset_all;
            widgets::end_card();
            return out;
        }
    }

    request render(const rect& area, state& s)
    {
        ImGui::PushID("settings");
        rect page = area;
        widgets::page_header(page.cut_top(layout::header_h).inset(layout::content_pad, 0.f), "Settings",
                             "How the menu itself looks and behaves");

        rect content = page.inset(layout::content_pad, 0.f);
        content.max.y -= layout::content_pad;
        const float column = (content.width() - layout::column_gap) * 0.5f;
        rect left  = content.cut_left(column, layout::column_gap);
        rect right = content;

        draw_menu(left.cut_top(layout::card_h(1, 1), layout::card_gap), s);
        const request out = draw_actions(left.cut_top(layout::card_title_h + 6.f + 30.f + layout::button_h + layout::card_pad));
        draw_accent(right.cut_top(layout::card_title_h + 6.f + layout::row_h - 8.f + layout::accent_dot + 8.f + layout::card_pad), s);
        ImGui::PopID();
        return out;
    }
}


// ================================================================================
// /// ========================================= ///
// /// Bot: @imguisource_bot
// /// ImGui Source: @ImGui_Source_FIXNEY
// /// shit src 🧨: @il2cpp_src
// /// ========================================= ///
// ================================================================================

#include "pages/configs_page.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/toast.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cstdio>
#include <cstring>

namespace configs_page
{
    namespace
    {
        constexpr float confirm_timeout = 3.f;

        void saved_ago(char* out, size_t size, std::time_t saved_at)
        {
            const long long seconds = (long long)(std::time(nullptr) - saved_at);
            if (seconds < 60)         snprintf(out, size, "Saved just now");
            else if (seconds < 3600)  snprintf(out, size, "Saved %d min ago", (int)(seconds / 60));
            else if (seconds < 86400) snprintf(out, size, "Saved %d h ago", (int)(seconds / 3600));
            else                      snprintf(out, size, "Saved %d d ago", (int)(seconds / 86400));
        }

        void draw_create_row(rect row, state& s, const std::vector<entry>& configs, request& out)
        {
            const char* create = "Create";
            const rect  button = row.cut_right(widgets::button_width(create, true), 8.f);
            const bool  submitted = text_field::render("new-name", s.new_name, "New config name", row);
            if (!widgets::button("create", create, icons::icon::plus, button, widgets::button_style::primary) && !submitted)
                return;

            if (!s.new_name.text[0])
                toast::show(toast::kind::info, "Type a name for the config first");
            else if ((int)configs.size() >= max_configs)
                toast::show(toast::kind::danger, "Six configs at most - delete one first");
            else
            {
                for (const entry& e : configs)
                    if (e.name == s.new_name.text)
                    {
                        toast::show(toast::kind::info, "A config with that name already exists");
                        return;
                    }
                out = { action::create, -1, s.new_name.text };
                text_field::clear(s.new_name);
                text_field::unfocus();
            }
        }

        void draw_row(const rect& r, int index, const entry& e, bool active, state& s, request& out)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImGui::PushID(index);

            rect row = r;
            const bool  confirming = s.confirm_delete == index;
            const char* delete_text = "Delete?";
            const float delete_w = anim::follow(widgets::key("delete", "width"),
                                                confirming ? widgets::button_width(delete_text, true) : layout::button_h, 18.f);
            const rect delete_button = row.cut_right(delete_w, 6.f).align_center(ImVec2(delete_w, layout::button_h));
            const rect save_button   = row.cut_right(layout::button_h, 6.f).align_center(ImVec2(layout::button_h, layout::button_h));
            const char* load_text = "Load";
            const rect load_button   = row.cut_right(widgets::button_width(load_text, true), 14.f)
                                          .align_center(ImVec2(widgets::button_width(load_text, true), layout::button_h));

            if (widgets::button("load", load_text, icons::icon::load, load_button))
                out = { action::load, index, e.name };
            if (widgets::icon_button("save", icons::icon::save, save_button))
                out = { action::save, index, e.name };

            // Delete asks once: the trash icon widens into a "Delete?" button for a few seconds.
            if (confirming)
            {
                if (widgets::button("delete", delete_text, icons::icon::trash, delete_button, widgets::button_style::danger))
                {
                    out = { action::remove, index, e.name };
                    s.confirm_delete = -1;
                }
            }
            else if (delete_w < layout::button_h + 1.f)
            {
                if (widgets::icon_button("delete", icons::icon::trash, delete_button, true))
                {
                    s.confirm_delete = index;
                    s.confirm_since  = anim::now();
                }
            }

            // Name and age, with an "Active" tag on the config that was loaded last.
            const rect name_line = row.cut_top(row.height() * 0.5f);
            ImVec2 pos(name_line.min.x, name_line.max.y - 18.f);
            draw::text(dl, fonts::strong(), pos, widgets::faded(colors::text), e.name.c_str());
            const float tag = anim::follow(widgets::key("active", "tag"), active ? 1.f : 0.f, 14.f);
            if (tag > 0.01f)
            {
                const char* label = "Active";
                const float x = pos.x + draw::measure(fonts::strong(), e.name.c_str()).x + 10.f;
                const rect chip = rect::from_size(ImVec2(x, name_line.max.y - 19.f), ImVec2(draw::measure(fonts::caption(), label).x + 14.f, 18.f));
                dl->AddRectFilled(chip.min, chip.max, widgets::faded(colors::accent(0.16f * tag)), 9.f);
                draw::text(dl, fonts::caption(), chip, widgets::faded(colors::accent(tag)), label, 0.5f);
            }
            char age[48];
            saved_ago(age, sizeof(age), e.saved_at);
            draw::text(dl, fonts::caption(), ImVec2(row.min.x, row.min.y + 4.f), widgets::faded(colors::text_faint), age);

            ImGui::PopID();
        }

        void draw_list(const rect& r, state& s, const std::vector<entry>& configs, int active, request& out)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            rect body = widgets::begin_card("list", "Your configs", r);
            draw_create_row(body.cut_top(layout::field_h, 10.f), s, configs, out);

            if (configs.empty())
                draw::text(dl, fonts::body(), body.cut_top(80.f), widgets::faded(colors::text_muted), "No configs yet", 0.5f);
            for (int i = 0; i < (int)configs.size(); ++i)
            {
                const rect row = body.cut_top(layout::config_row_h);
                if (i > 0)
                    dl->AddLine(row.min, ImVec2(row.max.x, row.min.y), widgets::faded(colors::line));
                draw_row(row, i, configs[i], i == active, s, out);
            }
            widgets::end_card();
        }

        void draw_share(const rect& r, request& out)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            rect body = widgets::begin_card("share", "Share", r);
            const rect note = body.cut_top(44.f);
            draw::text(dl, fonts::body(), ImVec2(note.min.x, note.min.y + 6.f), widgets::faded(colors::text_muted),
                       "Settings travel as a short code");
            draw::text(dl, fonts::body(), ImVec2(note.min.x, note.min.y + 24.f), widgets::faded(colors::text_muted),
                       "you can paste anywhere.");

            if (widgets::button("copy", "Copy current", icons::icon::copy, body.cut_top(layout::button_h, 8.f)))
                out = { action::copy, -1, {} };
            if (widgets::button("import", "Import from clipboard", icons::icon::load, body.cut_top(layout::button_h)))
                out = { action::import, -1, {} };
            widgets::end_card();
        }

        void draw_startup(const rect& r, state& s, const std::vector<entry>& configs)
        {
            rect body = widgets::begin_card("startup", "Startup", r);
            std::vector<const char*> names = { "Nothing" };
            for (const entry& e : configs)
                names.push_back(e.name.c_str());
            s.startup = ImClamp(s.startup, 0, (int)names.size() - 1);
            widgets::combo_row("startup", "Load on start", &s.startup, names.data(), (int)names.size(), body.cut_top(layout::row_h));
            widgets::toggle_row("autosave", "Save on exit", &s.autosave, body.cut_top(layout::row_h));
            widgets::end_card();
        }
    }

    request render(const rect& area, state& s, const std::vector<entry>& configs, int active)
    {
        if (s.confirm_delete >= 0 && anim::now() - s.confirm_since > confirm_timeout)
            s.confirm_delete = -1;

        request out;
        ImGui::PushID("configs");
        rect page = area;
        widgets::page_header(page.cut_top(layout::header_h).inset(layout::content_pad, 0.f), "Configs",
                             "Save, load and share your setup");

        rect content = page.inset(layout::content_pad, 0.f);
        content.max.y -= layout::content_pad;
        const float list_w = ImFloor(content.width() * 0.6f);
        draw_list(content.cut_left(list_w, layout::column_gap), s, configs, active, out);

        const float share_h = layout::card_title_h + 6.f + 44.f + layout::button_h * 2.f + 8.f + layout::card_pad;
        draw_share(content.cut_top(share_h, layout::card_gap), out);
        draw_startup(content.cut_top(layout::card_h(2)), s, configs);
        ImGui::PopID();
        return out;
    }
}

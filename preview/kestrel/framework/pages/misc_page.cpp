
// ================================================================================
// Bot: @imguisource_bot | TG: @ImGui_Source_FIXNEY & @il2cpp_src
// ================================================================================

#include "pages/misc_page.h"
#include "helpers/widgets.h"
#include "theme/layout.h"

namespace misc_page
{
    void render(const rect& area, state& s)
    {
        ImGui::PushID("misc");
        rect page = area;
        widgets::page_header(page.cut_top(layout::header_h).inset(layout::content_pad, 0.f), "Misc",
                             "Movement, match helpers and anti-aim");

        rect content = page.inset(layout::content_pad, 0.f);
        content.max.y -= layout::content_pad;
        const float column = (content.width() - layout::column_gap) * 0.5f;
        rect left  = content.cut_left(column, layout::column_gap);
        rect right = content;

        rect body = widgets::begin_card("movement", "Movement", left.cut_top(layout::card_h(3, 1), layout::card_gap));
        widgets::toggle_row("bunnyhop", "Bunnyhop", &s.bunnyhop, body.cut_top(layout::row_h));
        widgets::toggle_row("auto-strafe", "Auto strafe", &s.auto_strafe, body.cut_top(layout::row_h));
        widgets::slider_row("strafe-speed", "Strafe speed", &s.strafe_speed, 0.f, 100.f, "%.0f%%", body.cut_top(layout::slider_row_h));
        widgets::keybind_row("edge-jump", "Edge jump", &s.edge_jump, body.cut_top(layout::row_h));
        widgets::end_card();

        const char* sounds[] = { "Off", "Click", "Ping", "Thud" };
        body = widgets::begin_card("match", "Match", left.cut_top(layout::card_h(3)));
        widgets::combo_row("hit-sound", "Hit sound", &s.hit_sound, sounds, 4, body.cut_top(layout::row_h));
        widgets::toggle_row("auto-accept", "Auto accept match", &s.auto_accept, body.cut_top(layout::row_h));
        widgets::toggle_row("ranks", "Reveal ranks", &s.reveal_ranks, body.cut_top(layout::row_h));
        widgets::end_card();

        const char* pitches[] = { "Down", "Up", "Zero" };
        body = widgets::begin_card("anti-aim", "Anti-aim", right.cut_top(layout::card_h(2, 1), layout::card_gap), &s.anti_aim);
        widgets::combo_row("pitch", "Pitch", &s.pitch, pitches, 3, body.cut_top(layout::row_h));
        widgets::slider_row("yaw", "Yaw offset", &s.yaw, 0.f, 180.f, "%.0f°", body.cut_top(layout::slider_row_h), 5.f);
        widgets::toggle_row("jitter", "Yaw jitter", &s.yaw_jitter, body.cut_top(layout::row_h));
        widgets::end_card();

        body = widgets::begin_card("fake-lag", "Fake lag", right.cut_top(layout::card_h(1, 1)), &s.fake_lag);
        widgets::slider_row("ticks", "Amount", &s.lag_ticks, 1.f, 14.f, "%.0f ticks", body.cut_top(layout::slider_row_h));
        widgets::toggle_row("moving", "Only while moving", &s.lag_moving_only, body.cut_top(layout::row_h));
        widgets::end_card();
        ImGui::PopID();
    }
}

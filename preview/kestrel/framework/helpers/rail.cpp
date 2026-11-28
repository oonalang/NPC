
// ================================================================================
// Uploaded to @imguisource_bot
// Sub: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Sub: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/rail.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/config.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cstdio>

namespace
{
    constexpr float open_delay = 0.08f;   // a mouse just passing over the rail doesn't open it

    // "kes" in the text color, "trel" in the accent, the second part placed right after the first.
    void draw_wordmark(ImDrawList* dl, ImVec2 pos, float alpha)
    {
        ImFont* font = fonts::wordmark();
        const char* split = config::name + config::name_accent_from;
        draw::text(dl, font, pos, widgets::faded(colors::with_alpha(colors::text, alpha)), config::name, split);
        draw::text(dl, font, pos + ImVec2(draw::measure(font, config::name, split).x, 0.f),
                   widgets::faded(colors::accent(alpha)), split);
    }
}

namespace rail
{
    int render(const rect& area, const item* items, int count, int active, bool interactive)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID("rail");

        // Open after the mouse rests on the rail for a moment, close as soon as it leaves.
        ImGuiStorage* storage = ImGui::GetStateStorage();
        const ImGuiID hover_key = widgets::key("rail", "hover-since");
        const ImGuiID expanded_key = widgets::key("rail", "touch-expanded");
        float hover_since = storage->GetFloat(hover_key, -1.f);
        const bool expanded = storage->GetBool(expanded_key, false);
        const bool hover_open = ImGui::GetIO().MouseSource != ImGuiMouseSource_TouchScreen &&
            hover_since >= 0.f && anim::now() - hover_since > open_delay;
        const float width = anim::follow("width", (expanded || hover_open) && interactive
                                                       ? layout::rail_open_w : layout::rail_w, 16.f);
        const float  open  = anim::clamp01((width - layout::rail_w) / (layout::rail_open_w - layout::rail_w));
        const rect   panel(area.min, ImVec2(area.min.x + width, area.max.y));

        // The open rail lies over the page: its own surface, an edge and a shadow on the right.
        if (open > 0.001f)
        {
            const rect edge(ImVec2(panel.max.x - 1.f, panel.min.y), panel.max);
            draw::shadow(dl, rect(ImVec2(panel.max.x - 24.f, panel.min.y + 12.f), ImVec2(panel.max.x, panel.max.y - 12.f)), 12.f,
                         colors::with_alpha(colors::shadow, 0.55f * open), 26.f, ImVec2(6.f, 0.f));
            dl->AddRectFilled(panel.min, panel.max, colors::rail, config::corner_radius, ImDrawFlags_RoundCornersLeft);
            dl->AddRectFilled(edge.min, edge.max, colors::with_alpha(colors::line_hot, open));
        }

        // A child window the size of the rail takes the mouse, so the page under the open rail
        // doesn't react to it.
        ImGui::SetCursorScreenPos(panel.min);
        ImGui::BeginChild("input", panel.size(), ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                          ImGuiWindowFlags_NoSavedSettings);
        const bool hovered_rail = interactive && ImGui::GetIO().MouseSource != ImGuiMouseSource_TouchScreen &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        if (!hovered_rail)
            hover_since = -1.f;
        else if (hover_since < 0.f)
            hover_since = anim::now();
        storage->SetFloat(hover_key, hover_since);
        if (widgets::tap_released() && !panel.contains(ImGui::GetIO().MousePos))
            storage->SetBool(expanded_key, false);

        // Logo, and the name sliding in next to it.
        const float column = layout::rail_w;
        rect top = rect(area.min, ImVec2(panel.max.x, area.min.y + column));
        if (interactive && widgets::pressable("rail-toggle", top))
            storage->SetBool(expanded_key, !expanded);
        icons::draw(dl, icons::icon::logo, ImVec2(area.min.x + column * 0.5f, top.center().y), widgets::faded(colors::accent()));
        if (open > 0.01f)
        {
            dl->PushClipRect(panel.min, panel.max, true);
            const float x = area.min.x + column - 8.f - (1.f - open) * 10.f;
            draw_wordmark(dl, ImVec2(x, top.center().y - draw::cap_center(fonts::wordmark())), open);
            dl->PopClipRect();
        }
        dl->AddLine(ImVec2(area.min.x + 18.f, top.max.y), ImVec2(panel.max.x - 18.f, top.max.y), widgets::faded(colors::line));

        rect list = rect(ImVec2(area.min.x, top.max.y + 14.f), area.max);
        const float pad = (column - layout::rail_button) * 0.5f;
        int   clicked = -1;
        float active_y = 0.f;
        rect  rows[16];
        for (int i = 0; i < count && i < 16; ++i)
        {
            rows[i] = list.cut_top(layout::rail_button, layout::rail_gap);
            rows[i] = rect(ImVec2(area.min.x + pad, rows[i].min.y), ImVec2(ImMax(area.min.x + pad + layout::rail_button, panel.max.x - pad), rows[i].max.y));
            if (i == active)
                active_y = rows[i].min.y - area.min.y;
        }

        // The pill and the edge marker slide in the rail's own space (no lag while dragging).
        const float y = anim::follow("pill-y", active_y, 15.f);
        const rect pill(ImVec2(area.min.x + pad, area.min.y + y), ImVec2(rows[0].max.x, area.min.y + y + layout::rail_button));
        dl->AddRectFilled(pill.min, pill.max, widgets::faded(colors::raised), 12.f);
        const rect marker(ImVec2(area.min.x, pill.min.y + 12.f), ImVec2(area.min.x + layout::rail_marker_w, pill.max.y - 12.f));
        dl->AddRectFilled(marker.min, marker.max, widgets::faded(colors::accent()), 2.f, ImDrawFlags_RoundCornersRight);

        for (int i = 0; i < count && i < 16; ++i)
        {
            char id[16];
            snprintf(id, sizeof(id), "item-%d", i);
            bool hovered = false;
            if (widgets::pressable(id, rows[i], &hovered)) {
                clicked = i;
                storage->SetBool(expanded_key, false);
            }
            const float hover = anim::follow(widgets::key(id, "hover"), hovered ? 1.f : 0.f, 16.f);
            const float on    = anim::follow(widgets::key(id, "active"), i == active ? 1.f : 0.f, 14.f);
            if (hover > 0.01f && i != active)
                dl->AddRectFilled(rows[i].min, rows[i].max, widgets::faded(colors::with_alpha(colors::raised, 0.55f * hover)), 12.f);

            const ImU32 idle  = colors::mix(colors::text_muted, colors::text, hover);
            const ImU32 color = colors::mix(idle, colors::accent(), on);
            icons::draw(dl, items[i].icon, ImVec2(area.min.x + column * 0.5f, rows[i].center().y), widgets::faded(color));

            if (open > 0.01f)
            {
                // Names fade in a little after the rail starts opening, and slide in from the icons.
                const float t = anim::clamp01(open * 1.4f - 0.3f);
                const rect  label(ImVec2(area.min.x + column - 6.f - (1.f - t) * 8.f, rows[i].min.y), rows[i].max);
                const ImU32 text_color = colors::mix(colors::mix(colors::text_muted, colors::text, hover), colors::text, on);
                dl->PushClipRect(panel.min, panel.max, true);
                draw::text(dl, fonts::label(), label, widgets::faded(colors::with_alpha(text_color, t)), items[i].label);
                dl->PopClipRect();
            }
        }

        ImGui::EndChild();
        ImGui::PopID();
        return clicked;
    }
}

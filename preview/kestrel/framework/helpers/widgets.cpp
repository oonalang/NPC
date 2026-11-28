
// ================================================================================
// Source Distribution:
//   Bot:     https://t.me/imguisource_bot
//   Primary: https://t.me/ImGui_Source_FIXNEY (ImGui Source)
//   Second:  https://t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/widgets.h"
#include "helpers/color_picker.h"
#include "helpers/draw.h"
#include "helpers/dropdown.h"
#include "helpers/fonts.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cmath>
#include <cstdio>

namespace
{
    bool touch_canceled = false;
    ImGuiID listening_key  = 0;     // the keybind waiting for a key press
    int     listening_from = 0;     // frame it started on (that frame's click must not count)

    struct card_scope
    {
        bool disabled;
        bool alpha_pushed;
    };
    ImVector<card_scope> cards;

    // A subtle highlight behind the whole row, so the label is part of the hit area.
    void row_hover(ImDrawList* dl, const char* id, const rect& row, bool hovered)
    {
        const float t = anim::follow(widgets::key(id, "row-hover"), hovered ? 1.f : 0.f, 16.f);
        if (t > 0.01f)
            dl->AddRectFilled(row.min - ImVec2(8.f, 0.f), row.max + ImVec2(8.f, 0.f),
                              widgets::faded(colors::with_alpha(colors::raised, 0.55f * t)), layout::control_radius);
    }

    void row_label(ImDrawList* dl, const rect& row, const char* label, float hover)
    {
        draw::text(dl, fonts::label(), row, widgets::faded(colors::mix(colors::text_muted, colors::text, 0.55f + 0.45f * hover)), label);
    }

    void draw_toggle(ImDrawList* dl, const char* id, const rect& track, bool on, bool hovered)
    {
        const float t     = anim::follow(widgets::key(id, "toggle"), on ? 1.f : 0.f, 13.f);
        const float hover = anim::follow(widgets::key(id, "toggle-hover"), hovered ? 1.f : 0.f, 16.f);
        const float r     = track.height() * 0.5f;

        const ImU32 off_fill = colors::mix(colors::raised, colors::raised_hot, hover);
        dl->AddRectFilled(track.min, track.max, widgets::faded(colors::mix(off_fill, colors::accent(), t)), r);
        if (t < 0.99f)
            dl->AddRect(track.min, track.max, widgets::faded(colors::with_alpha(colors::line_hot, 1.f - t)), r);

        // The knob stretches while it travels and settles back into a circle.
        const float knob_r  = r - 3.f;
        const float stretch = 5.f * std::sin(IM_PI * t);
        const float x       = ImLerp(track.min.x + r, track.max.x - r, t);
        const ImVec2 c(x, track.center().y);
        dl->AddRectFilled(c - ImVec2(knob_r + stretch * 0.5f, knob_r), c + ImVec2(knob_r + stretch * 0.5f, knob_r),
                          widgets::faded(colors::mix(colors::text_muted, colors::on_accent, t)), knob_r);
    }

    void draw_swatch(ImDrawList* dl, const rect& r, ImU32 color, float hover)
    {
        dl->AddRectFilled(r.min, r.max, widgets::faded(color | IM_COL32_A_MASK), 6.f);
        dl->AddRect(r.min, r.max, widgets::faded(colors::mix(colors::line_hot, colors::text_muted, hover)), 6.f);
    }

    // An embedded icon turned around its center (the combo chevron flips when the list opens).
    void draw_rotated_icon(ImDrawList* dl, icons::icon which, ImVec2 center, float angle, ImU32 color)
    {
        if (angle < 0.001f)
        {
            icons::draw(dl, which, center, color);
            return;
        }
        const float  half = icons::size(which) * 0.5f;
        const ImVec2 c    = ImFloor(center + ImVec2(0.5f, 0.5f));
        const float  s = std::sin(angle), k = std::cos(angle);
        auto corner = [&](float x, float y) { return c + ImVec2(x * k - y * s, x * s + y * k); };

        // Draw the icon, then rotate its four vertices; at 0 and 180 degrees it stays pixel exact.
        const int first = dl->VtxBuffer.Size;
        icons::draw(dl, which, c, color);
        if (dl->VtxBuffer.Size - first == 4)
        {
            dl->VtxBuffer[first + 0].pos = corner(-half, -half);
            dl->VtxBuffer[first + 1].pos = corner(half, -half);
            dl->VtxBuffer[first + 2].pos = corner(half, half);
            dl->VtxBuffer[first + 3].pos = corner(-half, half);
        }
    }
}

namespace widgets
{
    void cancel_touch() { touch_canceled = true; }
    void finish_touch_frame() {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) touch_canceled = false;
    }
    bool tap_released() {
        return !touch_canceled && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
            ImGui::GetIO().MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] <= 64.f;
    }

    bool pressable(const char* id, const rect& r, bool* hovered, bool* held)
    {
        const ImGuiID gid = ImGui::GetID(id);
        const ImRect  bb(r.min, r.max);
        bool h = false, d = false, pressed = false;
        if (ImGui::ItemAdd(bb, gid))
            pressed = ImGui::ButtonBehavior(bb, gid, &h, &d);
        if (hovered) *hovered = h;
        if (held)    *held = d;
        if (h)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        return pressed && !touch_canceled && ImGui::GetIO().MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] <= 64.f;
    }

    ImGuiID key(const char* id, const char* what)
    {
        return ImHashStr(what, 0, ImGui::GetID(id));
    }

    ImU32 faded(ImU32 color)
    {
        return colors::with_alpha(color, ImGui::GetStyle().Alpha);
    }

    rect page_header(const rect& r, const char* title, const char* subtitle)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        rect area = r;
        const rect text = area.cut_left(ImMax(draw::measure(fonts::title(), title).x, draw::measure(fonts::body(), subtitle).x), 24.f);
        const float top = text.center().y - 21.f;
        draw::text(dl, fonts::title(), ImVec2(text.min.x, top), faded(colors::text), title);
        draw::text(dl, fonts::body(), ImVec2(text.min.x, top + 30.f), faded(colors::text_muted), subtitle);
        return area;
    }

    rect begin_fade_in(const char* id, int value, const rect& r)
    {
        ImGuiStorage* storage = ImGui::GetStateStorage();
        const ImGuiID value_key = key(id, "fade-value");
        const ImGuiID time_key  = key(id, "fade-time");
        if (storage->GetInt(value_key, -1) != value)
        {
            // The very first frame shows the content directly; later changes animate.
            const bool first = storage->GetInt(value_key, -1) == -1;
            storage->SetInt(value_key, value);
            storage->SetFloat(time_key, first ? -10.f : anim::now());
        }
        const float t = anim::ease_out_cubic((anim::now() - storage->GetFloat(time_key, -10.f)) / 0.32f);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * t);
        return r.offset(ImVec2(0.f, ImFloor((1.f - t) * 10.f)));
    }

    void end_fade_in()
    {
        ImGui::PopStyleVar();
    }

    rect begin_card(const char* id, const char* title, const rect& r, bool* master)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(id);

        dl->AddRectFilled(r.min, r.max, faded(colors::surface), layout::card_radius);
        dl->AddRect(r.min, r.max, faded(colors::line), layout::card_radius);

        rect body  = r.inset(layout::card_pad, 0.f);
        rect title_row = body.cut_top(layout::card_title_h);
        draw::text(dl, fonts::heading(), title_row, faded(colors::text), title);

        card_scope scope{ false, false };
        if (master)
        {
            bool hovered = false;
            const rect track = title_row.align_right(layout::toggle_size);
            if (pressable("card-master", track.inset(-6.f), &hovered))
                *master = !*master;
            draw_toggle(dl, "card-master", track, *master, hovered);

            // The content fades to 40 % and stops taking input while the feature is off.
            const float on = anim::follow(key("card-master", "content"), *master ? 1.f : 0.f, 12.f);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * (0.4f + 0.6f * on));
            scope.alpha_pushed = true;
            if (!*master)
            {
                ImGui::BeginDisabled();
                scope.disabled = true;
            }
        }
        cards.push_back(scope);

        dl->AddLine(ImVec2(r.min.x, title_row.max.y), ImVec2(r.max.x, title_row.max.y), faded(colors::line));
        body.cut_top(6.f);
        return body;
    }

    void end_card()
    {
        const card_scope scope = cards.back();
        cards.pop_back();
        if (scope.disabled)     ImGui::EndDisabled();
        if (scope.alpha_pushed) ImGui::PopStyleVar();
        ImGui::PopID();
    }

    void toggle_row(const char* id, const char* label, bool* value, const rect& row)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        bool hovered = false;
        if (pressable(id, row, &hovered))
            *value = !*value;

        row_hover(dl, id, row, hovered);
        row_label(dl, row, label, hovered ? 1.f : 0.f);
        draw_toggle(dl, id, row.align_right(layout::toggle_size), *value, hovered);
    }

    void toggle_color_row(const char* id, const char* label, bool* value, ImU32* color, const rect& row)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        rect line = row;
        const rect track = line.cut_right(layout::toggle_size.x, 12.f).align_center(layout::toggle_size);
        const rect swatch = line.cut_right(layout::swatch).align_center(ImVec2(layout::swatch, layout::swatch));

        ImGui::PushID(id);
        bool swatch_hovered = false;
        if (pressable("swatch", swatch, &swatch_hovered))
            color_picker::open(ImGui::GetID("swatch"), swatch, color);
        const float swatch_hover = anim::follow(key("swatch", "hover"), swatch_hovered ? 1.f : 0.f, 16.f);
        ImGui::PopID();

        bool hovered = false;
        if (pressable(id, rect(row.min, ImVec2(swatch.min.x - 6.f, row.max.y)), &hovered))
            *value = !*value;
        bool track_hovered = false;
        ImGui::PushID(id);
        if (pressable("track", track.inset(-4.f), &track_hovered))
            *value = !*value;
        ImGui::PopID();
        hovered |= track_hovered;

        row_hover(dl, id, row, hovered || swatch_hovered);
        row_label(dl, row, label, hovered ? 1.f : 0.f);
        draw_swatch(dl, swatch, *color, swatch_hover);
        draw_toggle(dl, id, track, *value, hovered);
    }

    void color_row(const char* id, const char* label, ImU32* color, const rect& row)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        rect line = row;
        const rect swatch = line.cut_right(layout::swatch).align_center(ImVec2(layout::swatch, layout::swatch));

        // The whole row opens the picker, anchored on the swatch.
        ImGui::PushID(id);
        bool hovered = false;
        if (pressable("swatch", row, &hovered))
            color_picker::open(ImGui::GetID("swatch"), swatch, color);
        const float hover = anim::follow(key("swatch", "hover"), hovered ? 1.f : 0.f, 16.f);
        ImGui::PopID();

        row_hover(dl, id, row, hovered);
        row_label(dl, row, label, hover);
        draw_swatch(dl, swatch, *color, hover);
    }

    void slider_row(const char* id, const char* label, float* value, float min, float max,
                    const char* format, const rect& row, float step)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        rect area = row;
        area.cut_top(6.f);   // breathing room after a plain row above
        const rect top   = area.cut_top(24.f);
        const rect track = rect(ImVec2(row.min.x, area.center().y - layout::slider_track_h * 0.5f),
                                ImVec2(row.max.x, area.center().y + layout::slider_track_h * 0.5f));

        bool hovered = false, held = false;
        pressable(id, rect(ImVec2(row.min.x, top.max.y - 4.f), row.max).inset(-6.f, 0.f), &hovered, &held);
        const auto& io = ImGui::GetIO();
        const ImVec2 movement = io.MousePos - io.MouseClickedPos[ImGuiMouseButton_Left];
        const bool horizontal = std::fabs(movement.x) >= std::fabs(movement.y);
        if (held && !touch_canceled && (horizontal || tap_released()))
        {
            const float t   = ImSaturate((ImGui::GetIO().MousePos.x - track.min.x) / track.width());
            float       raw = min + (max - min) * t;
            if (step > 0.f)
                raw = std::round(raw / step) * step;
            *value = ImClamp(raw, min, max);
        }

        const float active = anim::follow(key(id, "active"), held ? 1.f : (hovered ? 0.5f : 0.f), 16.f);
        const float fill   = anim::follow(key(id, "fill"), (*value - min) / (max - min), 18.f);
        const float shown  = anim::follow(key(id, "shown"), *value, 16.f);

        row_hover(dl, id, row, false);
        draw::text(dl, fonts::label(), top, faded(colors::mix(colors::text_muted, colors::text, 0.55f + 0.45f * active)), label);
        char text[32];
        snprintf(text, sizeof(text), format, shown);
        draw::text(dl, fonts::value(), top, faded(colors::mix(colors::text_muted, colors::text, 0.4f + 0.6f * active)), text, 1.f);

        const float r = layout::slider_track_h * 0.5f;
        dl->AddRectFilled(track.min, track.max, faded(colors::raised), r);
        const float x = ImLerp(track.min.x, track.max.x, fill);
        if (x - track.min.x > 0.5f)
        {
            dl->PushClipRect(track.min - ImVec2(1.f, 1.f), ImVec2(x, track.max.y + 1.f), true);
            dl->AddRectFilled(track.min, track.max, faded(colors::accent()), r);
            dl->PopClipRect();
        }

        // The knob grows on hover and while dragging; the ring in the card color cuts it off the track.
        const float  knob = 5.f + 2.f * active;
        const ImVec2 c(ImClamp(x, track.min.x + knob, track.max.x - knob), track.center().y);
        dl->AddCircleFilled(c, knob + 2.5f, faded(colors::surface));
        dl->AddCircleFilled(c, knob, faded(colors::mix(colors::text, colors::accent(), 0.25f)));
    }

    void combo_row(const char* id, const char* label, int* index, const char* const* items, int count, const rect& row)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const rect chip = row.align_right(ImVec2(layout::combo_w, layout::chip_h + 2.f));
        bool hovered = false;
        const ImGuiID owner = ImGui::GetID(id);
        if (pressable(id, row, &hovered))
            dropdown::open(owner, chip, items, count, index);

        const bool  open  = dropdown::is_open_for(owner);
        const float hover = anim::follow(key(id, "hover"), hovered || open ? 1.f : 0.f, 16.f);
        const float flip  = anim::follow(key(id, "flip"), open ? 1.f : 0.f, 16.f);

        row_hover(dl, id, row, hovered);
        row_label(dl, row, label, hover);

        dl->AddRectFilled(chip.min, chip.max, faded(colors::mix(colors::raised, colors::raised_hot, hover)), layout::control_radius);
        dl->AddRect(chip.min, chip.max, faded(colors::mix(colors::line, colors::line_hot, hover)), layout::control_radius);

        rect inner = chip.inset(10.f, 0.f);
        const rect chevron = inner.cut_right(16.f);
        draw::text(dl, fonts::label(), inner, faded(colors::text), items[ImClamp(*index, 0, count - 1)]);
        draw_rotated_icon(dl, icons::icon::chevron_down, chevron.center(), IM_PI * flip, faded(colors::text_muted));
    }

    void keybind_row(const char* id, const char* label, ImGuiKey* bound, const rect& row)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImGuiID gid = ImGui::GetID(id);
        bool hovered = false;
        if (pressable(id, row, &hovered) && listening_key != gid)
        {
            listening_key  = gid;
            listening_from = ImGui::GetFrameCount();
        }

        const bool listening = listening_key == gid;
        if (listening && ImGui::GetFrameCount() > listening_from)
        {
            for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k)
            {
                const ImGuiKey candidate = (ImGuiKey)k;
                if (candidate == ImGuiKey_MouseLeft || candidate == ImGuiKey_MouseWheelX || candidate == ImGuiKey_MouseWheelY ||
                    (candidate >= ImGuiKey_ReservedForModCtrl && candidate <= ImGuiKey_ReservedForModSuper) ||
                    !ImGui::IsKeyPressed(candidate, false))
                    continue;
                if (candidate == ImGuiKey_Backspace || candidate == ImGuiKey_Delete)
                    *bound = ImGuiKey_None;
                else if (candidate != ImGuiKey_Escape)
                    *bound = candidate;
                listening_key = 0;
                break;
            }
            // A click anywhere else gives up without changing the key.
            if (listening_key == gid && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !row.contains(ImGui::GetIO().MousePos))
                listening_key = 0;
        }

        const float hover  = anim::follow(key(id, "hover"), hovered || listening ? 1.f : 0.f, 16.f);
        const float listen = anim::follow(key(id, "listen"), listening ? 1.f : 0.f, 14.f);

        const char* text  = listening ? "Press a key" : key_name(*bound);
        const float width = ImMax(layout::keybind_w, draw::measure(fonts::value(), text).x + 24.f);
        const float shown = anim::follow(key(id, "width"), width, 18.f);
        const rect  chip  = row.align_right(ImVec2(shown, layout::chip_h));

        row_hover(dl, id, row, hovered);
        row_label(dl, row, label, hover);

        dl->AddRectFilled(chip.min, chip.max, faded(colors::mix(colors::raised, colors::raised_hot, hover)), layout::control_radius);
        if (listen > 0.01f)
        {
            // A soft band of the accent sweeps across the chip while it waits.
            const float sweep = std::fmod(anim::now() * 1.1f, 1.f);
            const float band  = chip.width() * 0.45f;
            const float x     = ImLerp(chip.min.x - band, chip.max.x, sweep);
            dl->PushClipRect(chip.min, chip.max, true);
            draw::gradient_rect(dl, rect(ImVec2(x, chip.min.y), ImVec2(x + band * 0.5f, chip.max.y)),
                                colors::accent(0.f), colors::accent(0.16f * listen), 0.f);
            draw::gradient_rect(dl, rect(ImVec2(x + band * 0.5f, chip.min.y), ImVec2(x + band, chip.max.y)),
                                colors::accent(0.16f * listen), colors::accent(0.f), 0.f);
            dl->PopClipRect();
        }
        dl->AddRect(chip.min, chip.max, faded(colors::mix(colors::line, colors::accent(0.7f), listen)), layout::control_radius);

        const ImU32 text_color = *bound == ImGuiKey_None && !listening ? colors::text_faint : colors::text;
        draw::text(dl, fonts::value(), chip, faded(colors::mix(text_color, colors::accent(), listen)), text, 0.5f);
    }

    float segment_width(const char* const* items, int count)
    {
        float width = layout::segment_pad * 2.f;
        for (int i = 0; i < count; ++i)
            width += draw::measure(fonts::label(), items[i]).x + 28.f;
        return width;
    }

    bool segment(const char* id, const char* const* items, int count, int* index, const rect& r)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(id);
        dl->AddRectFilled(r.min, r.max, faded(colors::raised), r.height() * 0.5f);

        constexpr int max_items = 8;
        bool  hovered_items[max_items] = {};
        bool  changed = false;
        float x       = r.min.x + layout::segment_pad;
        float target_x = 0.f, target_w = 0.f;
        for (int i = 0; i < count; ++i)
        {
            const float w    = draw::measure(fonts::label(), items[i]).x + 28.f;
            const rect  item = rect(ImVec2(x, r.min.y + layout::segment_pad), ImVec2(x + w, r.max.y - layout::segment_pad));
            ImGui::PushID(i);
            bool hovered = false;
            if (pressable("item", item, &hovered) && *index != i)
            {
                *index  = i;
                changed = true;
            }
            ImGui::PopID();
            if (i < max_items)
                hovered_items[i] = hovered;
            if (i == *index)
            {
                target_x = item.min.x - r.min.x;
                target_w = w;
            }
            x += w;
        }

        // Animated in the control's own space, so it doesn't trail when the menu is dragged.
        const float ix = anim::follow(key("indicator", "x"), target_x, 16.f);
        const float iw = anim::follow(key("indicator", "w"), target_w, 16.f);
        const rect indicator(ImVec2(r.min.x + ix, r.min.y + layout::segment_pad),
                             ImVec2(r.min.x + ix + iw, r.max.y - layout::segment_pad));
        dl->AddRectFilled(indicator.min, indicator.max, faded(colors::accent()), indicator.height() * 0.5f);

        x = r.min.x + layout::segment_pad;
        for (int i = 0; i < count; ++i)
        {
            const float w    = draw::measure(fonts::label(), items[i]).x + 28.f;
            const rect  item = rect(ImVec2(x, r.min.y), ImVec2(x + w, r.max.y));
            // Text turns dark where the indicator covers it, so it reads while the pill slides past.
            const float overlap = ImMin(item.max.x, indicator.max.x) - ImMax(item.min.x, indicator.min.x);
            const float cover   = ImSaturate(overlap / ImMax(w, 1.f));
            ImGui::PushID(i);
            const float hover = anim::follow(key("item", "hover"), i < max_items && hovered_items[i] ? 1.f : 0.f, 16.f);
            ImGui::PopID();
            const ImU32 idle = colors::mix(colors::text_muted, colors::text, hover);
            draw::text(dl, fonts::label(), item, faded(colors::mix(idle, colors::on_accent, cover)), items[i], 0.5f);
            x += w;
        }
        ImGui::PopID();
        return changed;
    }

    float button_width(const char* label, bool with_icon)
    {
        return draw::measure(fonts::strong(), label).x + 32.f + (with_icon ? 24.f : 0.f);
    }

    bool button(const char* id, const char* label, icons::icon icon, const rect& r, button_style style)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        bool hovered = false, held = false;
        const bool pressed = pressable(id, r, &hovered, &held);

        const float hover = anim::follow(key(id, "hover"), hovered ? 1.f : 0.f, 16.f);
        const float press = anim::follow(key(id, "press"), held ? 1.f : 0.f, 24.f);
        const rect  body  = r.inset(press * 1.5f, press * 1.f);

        ImU32 fill = 0, border = 0, ink = 0;
        switch (style)
        {
        case button_style::primary:
            fill   = colors::mix(colors::accent(), colors::with_alpha(colors::text, 1.f), 0.18f * hover);
            border = colors::accent(0.f);
            ink    = colors::on_accent;
            break;
        case button_style::secondary:
            fill   = colors::mix(colors::raised, colors::raised_hot, hover);
            border = colors::mix(colors::line, colors::line_hot, hover);
            ink    = colors::text;
            break;
        case button_style::danger:
            fill   = colors::mix(colors::raised, colors::with_alpha(colors::danger, 0.18f), hover);
            border = colors::mix(colors::line, colors::with_alpha(colors::danger, 0.5f), hover);
            ink    = colors::mix(colors::text, colors::danger, 0.35f + 0.65f * hover);
            break;
        }
        dl->AddRectFilled(body.min, body.max, faded(fill), layout::control_radius);
        dl->AddRect(body.min, body.max, faded(border), layout::control_radius);

        const bool  has_icon = icon != icons::icon::count;
        const float text_w   = draw::measure(fonts::strong(), label).x;
        const float block    = text_w + (has_icon ? 24.f : 0.f);
        float x = body.center().x - block * 0.5f;
        if (has_icon)
        {
            icons::draw(dl, icon, ImVec2(x + 8.f, body.center().y), faded(ink));
            x += 24.f;
        }
        draw::text(dl, fonts::strong(), rect(ImVec2(x, body.min.y), ImVec2(x + text_w, body.max.y)), faded(ink), label);
        return pressed;
    }

    bool icon_button(const char* id, icons::icon icon, const rect& r, bool danger)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        bool hovered = false;
        const bool pressed = pressable(id, r, &hovered);
        const float hover = anim::follow(key(id, "hover"), hovered ? 1.f : 0.f, 16.f);

        const ImU32 hot = danger ? colors::with_alpha(colors::danger, 0.16f) : colors::raised_hot;
        dl->AddRectFilled(r.min, r.max, faded(colors::mix(colors::with_alpha(hot, 0.f), hot, hover)), layout::control_radius);
        const ImU32 ink = danger ? colors::mix(colors::text_muted, colors::danger, hover) : colors::mix(colors::text_muted, colors::text, hover);
        icons::draw(dl, icon, r.center(), faded(ink));
        return pressed;
    }

    bool is_listening()
    {
        return listening_key != 0;
    }

    const char* key_name(ImGuiKey k)
    {
        switch (k)
        {
        case ImGuiKey_None:          return "None";
        case ImGuiKey_MouseRight:    return "Mouse 2";
        case ImGuiKey_MouseMiddle:   return "Mouse 3";
        case ImGuiKey_MouseX1:       return "Mouse 4";
        case ImGuiKey_MouseX2:       return "Mouse 5";
        case ImGuiKey_LeftShift:     return "L Shift";
        case ImGuiKey_RightShift:    return "R Shift";
        case ImGuiKey_LeftCtrl:      return "L Ctrl";
        case ImGuiKey_RightCtrl:     return "R Ctrl";
        case ImGuiKey_LeftAlt:       return "L Alt";
        case ImGuiKey_RightAlt:      return "R Alt";
        case ImGuiKey_Insert:        return "Insert";
        case ImGuiKey_CapsLock:      return "Caps";
        default:                     return ImGui::GetKeyName(k);
        }
    }
}

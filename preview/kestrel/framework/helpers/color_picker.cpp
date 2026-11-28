
// ================================================================================
// Наш телеграм бот: t.me/imguisource_bot
// Наш канал ImGui Source: t.me/ImGui_Source_FIXNEY
// Второй канал shit src 🧨: t.me/il2cpp_src
// ================================================================================

#include "helpers/color_picker.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cmath>
#include <cstdio>

namespace
{
    enum class drag_part { none, square, hue };

    constexpr unsigned presets[] = { 0xF4F5EF, 0xD4F34A, 0x4ADE80, 0x5EEAD4, 0x60A5FA, 0xA78BFA, 0xF472B6, 0xF87171 };
    constexpr float    pad       = 14.f;
    constexpr float    square_h  = 132.f;
    constexpr float    preset    = 20.f;

    struct state
    {
        ImGuiID   owner = 0;
        bool      open  = false;
        rect      anchor;
        ImU32*    target = nullptr;
        float     h = 0.f, s = 0.f, v = 0.f;
        drag_part dragging = drag_part::none;
        float     reveal = 0.f;
        float     knob_x = 0.f, knob_y = 0.f, hue_x = 0.f;   // eased knob positions, 0..1
    } picker;

    float approach(float value, float target, float speed)
    {
        return value + (target - value) * (1.f - std::exp(-speed * ImGui::GetIO().DeltaTime));
    }

    void read_target()
    {
        const ImVec4 c = ImGui::ColorConvertU32ToFloat4(*picker.target);
        ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, picker.h, picker.s, picker.v);
    }

    void write_target()
    {
        float r, g, b;
        ImGui::ColorConvertHSVtoRGB(picker.h, picker.s, picker.v, r, g, b);
        const float a = ImGui::ColorConvertU32ToFloat4(*picker.target).w;
        *picker.target = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, a));
    }

    ImU32 hue_color(float h, float alpha)
    {
        float r, g, b;
        ImGui::ColorConvertHSVtoRGB(h, 1.f, 1.f, r, g, b);
        return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, alpha));
    }

    rect picker_rect()
    {
        const ImVec2 size    = layout::picker_size;
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        ImVec2 pos(picker.anchor.max.x - size.x, picker.anchor.max.y + 8.f);
        if (pos.y + size.y > display.y - 8.f)
            pos.y = picker.anchor.min.y - 8.f - size.y;
        pos.x = ImClamp(pos.x, 8.f, display.x - size.x - 8.f);
        return rect::from_size(pos, size);
    }

    // Saturation left to right, value top to bottom, drawn square and rounded with a corner mask.
    void draw_square(ImDrawList* dl, const rect& r, float alpha)
    {
        dl->AddRectFilled(r.min, r.max, hue_color(picker.h, alpha));
        draw::gradient_rect(dl, r, colors::rgb(0xFFFFFF, alpha), colors::rgb(0xFFFFFF, 0.f), 0.f);
        draw::gradient_rect(dl, r, colors::rgb(0x000000, 0.f), colors::rgb(0x000000, alpha), 0.f, draw::direction::vertical);
        draw::round_corners(dl, r, 8.f, colors::with_alpha(colors::popover, alpha));
    }

    void draw_hue(ImDrawList* dl, const rect& r, float alpha)
    {
        for (int i = 0; i < 6; ++i)
        {
            const float x0 = ImLerp(r.min.x, r.max.x, (float)i / 6.f);
            const float x1 = ImLerp(r.min.x, r.max.x, (float)(i + 1) / 6.f);
            draw::gradient_rect(dl, rect(ImVec2(x0, r.min.y), ImVec2(x1, r.max.y)),
                                hue_color((float)i / 6.f, alpha), hue_color((float)(i + 1) / 6.f, alpha), 0.f);
        }
        draw::round_corners(dl, r, r.height() * 0.5f, colors::with_alpha(colors::popover, alpha));
    }

    void draw_knob(ImDrawList* dl, ImVec2 center, ImU32 fill, float alpha)
    {
        dl->AddCircleFilled(center, 8.f, colors::rgb(0x000000, 0.35f * alpha));
        dl->AddCircleFilled(center, 7.f, colors::rgb(0xFFFFFF, alpha));
        dl->AddCircleFilled(center, 5.f, colors::with_alpha(fill, alpha));
    }
}

namespace color_picker
{
    void open(ImGuiID owner, const rect& anchor, ImU32* target)
    {
        picker.owner    = owner;
        picker.open     = true;
        picker.anchor   = anchor;
        picker.target   = target;
        picker.dragging = drag_part::none;
        picker.reveal   = 0.f;
        read_target();
        picker.knob_x = picker.s;
        picker.knob_y = 1.f - picker.v;
        picker.hue_x  = picker.h;
    }

    void close()
    {
        picker.open     = false;
        picker.dragging = drag_part::none;
    }

    bool is_open()                  { return picker.open; }
    bool is_open_for(ImGuiID owner) { return picker.open && picker.owner == owner; }

    void render()
    {
        picker.reveal = approach(picker.reveal, picker.open ? 1.f : 0.f, picker.open ? 16.f : 22.f);
        if (!picker.open && picker.reveal < 0.01f)
        {
            picker.owner = 0;
            return;
        }

        ImDrawList*  dl    = ImGui::GetForegroundDrawList();
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const rect   box   = picker_rect();
        const float  alpha = anim::ease_out_cubic(picker.reveal);

        rect body = box.inset(pad);
        const rect square = body.cut_top(square_h, 12.f);
        const rect hue    = body.cut_top(layout::picker_hue_h, 14.f);
        const rect info   = body.cut_top(24.f, 12.f);
        const rect swatch_row = body.cut_top(preset);
        const float preset_gap = (swatch_row.width() - preset * IM_ARRAYSIZE(presets)) / (float)(IM_ARRAYSIZE(presets) - 1);

        if (picker.open)
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                if (square.inset(-4.f).contains(mouse))   picker.dragging = drag_part::square;
                else if (hue.inset(-4.f).contains(mouse)) picker.dragging = drag_part::hue;
                else if (!box.contains(mouse))            close();

                for (int i = 0; i < IM_ARRAYSIZE(presets) && picker.open; ++i)
                {
                    const rect swatch = rect::from_size(swatch_row.min + ImVec2((preset + preset_gap) * (float)i, 0.f), ImVec2(preset, preset));
                    if (swatch.contains(mouse))
                    {
                        *picker.target = colors::rgb(presets[i]);
                        read_target();
                    }
                }
            }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
                picker.dragging = drag_part::none;

            if (picker.dragging == drag_part::square)
            {
                picker.s = ImSaturate((mouse.x - square.min.x) / square.width());
                picker.v = 1.f - ImSaturate((mouse.y - square.min.y) / square.height());
                write_target();
            }
            else if (picker.dragging == drag_part::hue)
            {
                picker.h = ImClamp((mouse.x - hue.min.x) / hue.width(), 0.f, 0.9999f);
                write_target();
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_Enter, false))
                close();
        }

        picker.knob_x = approach(picker.knob_x, picker.s, 30.f);
        picker.knob_y = approach(picker.knob_y, 1.f - picker.v, 30.f);
        picker.hue_x  = approach(picker.hue_x, picker.h, 30.f);

        // Pops out of the swatch: a slight scale-up from 96 % while fading in.
        const int first = dl->VtxBuffer.Size;

        draw::shadow(dl, box, layout::popover_radius, colors::with_alpha(colors::shadow, alpha), 20.f, ImVec2(0.f, 10.f));
        dl->AddRectFilled(box.min, box.max, colors::with_alpha(colors::popover, alpha), layout::popover_radius);
        dl->AddRect(box.min, box.max, colors::with_alpha(colors::line_hot, alpha), layout::popover_radius);

        draw_square(dl, square, alpha);
        draw_hue(dl, hue, alpha);
        draw_knob(dl, ImVec2(ImLerp(square.min.x, square.max.x, picker.knob_x), ImLerp(square.min.y, square.max.y, picker.knob_y)),
                  *picker.target, alpha);
        draw_knob(dl, ImVec2(ImLerp(hue.min.x, hue.max.x, picker.hue_x), hue.center().y), hue_color(picker.h, 1.f), alpha);

        rect line = info;
        const rect preview = line.cut_left(24.f, 10.f).align_center(ImVec2(24.f, 24.f));
        dl->AddRectFilled(preview.min, preview.max, colors::with_alpha(*picker.target, alpha), 7.f);
        dl->AddRect(preview.min, preview.max, colors::with_alpha(colors::line_hot, alpha), 7.f);
        const ImVec4 c = ImGui::ColorConvertU32ToFloat4(*picker.target);
        char hex[16];
        snprintf(hex, sizeof(hex), "#%02X%02X%02X", (int)(c.x * 255.f + 0.5f), (int)(c.y * 255.f + 0.5f), (int)(c.z * 255.f + 0.5f));
        draw::text(dl, fonts::value(), line, colors::with_alpha(colors::text, alpha), hex);
        draw::text(dl, fonts::caption(), line, colors::with_alpha(colors::text_faint, alpha), "HEX", 1.f);

        for (int i = 0; i < IM_ARRAYSIZE(presets); ++i)
        {
            const rect swatch = rect::from_size(swatch_row.min + ImVec2((preset + preset_gap) * (float)i, 0.f), ImVec2(preset, preset));
            const bool hovered = picker.open && swatch.contains(mouse);
            const bool current = (colors::rgb(presets[i]) | IM_COL32_A_MASK) == (*picker.target | IM_COL32_A_MASK);
            dl->AddRectFilled(swatch.min, swatch.max, colors::rgb(presets[i], alpha), 6.f);
            if (current || hovered)
                dl->AddRect(swatch.min - ImVec2(3.f, 3.f), swatch.max + ImVec2(3.f, 3.f),
                            colors::with_alpha(current ? colors::text : colors::text_muted, alpha), 8.f, 0, 1.5f);
        }

        const float  scale  = 0.96f + 0.04f * alpha;
        const ImVec2 origin = ImVec2(box.max.x, box.min.y);
        for (int i = first; i < dl->VtxBuffer.Size; ++i)
            dl->VtxBuffer[i].pos = origin + (dl->VtxBuffer[i].pos - origin) * scale;
    }
}

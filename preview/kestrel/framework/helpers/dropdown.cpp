
// ================================================================================
// [Telegram] Bot: @imguisource_bot | Channel: @ImGui_Source_FIXNEY (ImGui Source) | Second: @il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/dropdown.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/icons.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cmath>
#include <string>
#include <vector>

namespace
{
    struct state
    {
        ImGuiID                  owner = 0;
        bool                     open  = false;
        int                      opened_frame = -1;
        rect                     anchor;
        std::vector<std::string> items;
        int*                     index = nullptr;
        float                    reveal = 0.f;       // 0 closed .. 1 open
        float                    highlight_y = 0.f;  // hover bar, relative to the list
        float                    highlight_alpha = 0.f;
    } list;

    float approach(float value, float target, float speed)
    {
        return value + (target - value) * (1.f - std::exp(-speed * ImGui::GetIO().DeltaTime));
    }

    rect list_rect()
    {
        const float width  = ImMax(list.anchor.width(), 150.f);
        const float height = layout::dropdown_item_h * (float)list.items.size() + 8.f;
        ImVec2 pos(list.anchor.max.x - width, list.anchor.max.y + 6.f);
        if (pos.y + height > ImGui::GetIO().DisplaySize.y - 8.f)   // no room below: open upwards
            pos.y = list.anchor.min.y - 6.f - height;
        return rect::from_size(pos, ImVec2(width, height));
    }
}

namespace dropdown
{
    void open(ImGuiID owner, const rect& anchor, const char* const* items, int count, int* index)
    {
        list.owner  = owner;
        list.open   = true;
        list.opened_frame = ImGui::GetFrameCount();
        list.anchor = anchor;
        list.index  = index;
        list.items.assign(items, items + count);
        list.reveal = 0.f;
        list.highlight_y = layout::dropdown_item_h * (float)*index;
        list.highlight_alpha = 0.f;
    }

    void close()
    {
        list.open = false;
    }

    bool is_open()                   { return list.open; }
    bool is_open_for(ImGuiID owner)  { return list.open && list.owner == owner; }

    void render()
    {
        list.reveal = approach(list.reveal, list.open ? 1.f : 0.f, list.open ? 16.f : 22.f);
        if (!list.open && list.reveal < 0.01f)
        {
            list.owner = 0;
            return;
        }

        ImDrawList*  dl    = ImGui::GetForegroundDrawList();
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const rect   box   = list_rect();
        const float  t     = anim::ease_out_cubic(list.reveal);

        int hovered = -1;
        if (list.open)
        {
            const rect inner = box.inset(4.f);
            if (inner.contains(mouse))
                hovered = ImClamp((int)((mouse.y - inner.min.y) / layout::dropdown_item_h), 0, (int)list.items.size() - 1);

            if (widgets::tap_released() && ImGui::GetFrameCount() > list.opened_frame)
            {
                if (hovered >= 0 && box.contains(ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left]))
                    *list.index = hovered;
                list.open = false;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                list.open = false;
        }

        // Grows down from the chip: clip a growing part of the box and fade it in.
        const float alpha   = t;
        const rect  visible = rect(box.min, ImVec2(box.max.x, box.min.y + box.height() * (0.35f + 0.65f * t)));
        draw::shadow(dl, box, layout::popover_radius, colors::with_alpha(colors::shadow, alpha), 18.f, ImVec2(0.f, 8.f));
        dl->PushClipRect(visible.min - ImVec2(1.f, 1.f), visible.max + ImVec2(1.f, 1.f), true);
        dl->AddRectFilled(box.min, box.max, colors::with_alpha(colors::popover, alpha), layout::popover_radius);
        dl->AddRect(box.min, box.max, colors::with_alpha(colors::line_hot, alpha), layout::popover_radius);

        const rect inner = box.inset(4.f);
        const float target_y = hovered >= 0 ? layout::dropdown_item_h * (float)hovered : list.highlight_y;
        list.highlight_y     = approach(list.highlight_y, target_y, 22.f);
        list.highlight_alpha = approach(list.highlight_alpha, hovered >= 0 ? 1.f : 0.f, 18.f);
        if (list.highlight_alpha > 0.01f)
        {
            const rect bar = rect::from_size(inner.min + ImVec2(0.f, list.highlight_y), ImVec2(inner.width(), layout::dropdown_item_h));
            dl->AddRectFilled(bar.min, bar.max, colors::with_alpha(colors::raised_hot, alpha * list.highlight_alpha), 8.f);
        }

        for (int i = 0; i < (int)list.items.size(); ++i)
        {
            const float drop = (1.f - t) * 4.f * (float)(i + 1);   // items settle one after another
            rect item = rect::from_size(inner.min + ImVec2(0.f, layout::dropdown_item_h * (float)i - drop),
                                        ImVec2(inner.width(), layout::dropdown_item_h)).inset(10.f, 0.f);
            const bool  selected = i == *list.index;
            const ImU32 ink = selected ? colors::text : (i == hovered ? colors::text : colors::text_muted);
            if (selected)
                icons::draw(dl, icons::icon::check, item.cut_right(16.f).center(), colors::accent(alpha));
            draw::text(dl, fonts::label(), item, colors::with_alpha(ink, alpha), list.items[i].c_str());
        }
        dl->PopClipRect();
    }
}

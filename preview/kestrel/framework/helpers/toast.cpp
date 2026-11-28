
// ================================================================================
// Source archive verified by @imguisource_bot
// Channels:
// - ImGui Source (t.me/ImGui_Source_FIXNEY)
// - shit src 🧨 (t.me/il2cpp_src)
// ================================================================================

#include "helpers/toast.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/icons.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include <string>

namespace
{
    constexpr float enter_time = 0.35f;
    constexpr float hold_time  = 2.6f;
    constexpr float leave_time = 0.3f;

    struct message
    {
        toast::kind kind = toast::kind::info;
        std::string text;
        float       shown_at = -100.f;
    };

    message current;
    message next;
    bool    has_next = false;

    float age() { return anim::now() - current.shown_at; }
    bool  active() { return age() < enter_time + hold_time + leave_time; }

    icons::icon icon_for(toast::kind k)
    {
        switch (k)
        {
        case toast::kind::success: return icons::icon::success;
        case toast::kind::danger:  return icons::icon::trash;
        default:                   return icons::icon::info;
        }
    }

    ImU32 color_for(toast::kind k)
    {
        return k == toast::kind::danger ? colors::danger : (k == toast::kind::success ? colors::accent() : colors::text);
    }
}

namespace toast
{
    void show(kind k, const char* text)
    {
        // A new message cuts the current one short: it leaves first, then the new one rises in.
        if (active() && age() < enter_time + hold_time)
        {
            next     = { k, text, 0.f };
            has_next = true;
            current.shown_at = anim::now() - (enter_time + hold_time);
            return;
        }
        current = { k, text, anim::now() };
    }

    float presence()
    {
        const float a = age();
        if (a < enter_time)                         return anim::ease_out_cubic(a / enter_time);
        if (a < enter_time + hold_time)             return 1.f;
        if (a < enter_time + hold_time + leave_time) return 1.f - anim::ease_out_cubic((a - enter_time - hold_time) / leave_time);
        return 0.f;
    }

    void render(ImDrawList* dl, const rect& bar, const rect& slot)
    {
        if (!active() && has_next)
        {
            current  = next;
            current.shown_at = anim::now();
            has_next = false;
        }
        if (!active())
            return;

        const float a = age();
        const float p = presence();
        // Rises from below on the way in, keeps rising on the way out.
        const float rise = a < enter_time + hold_time ? (1.f - p) * layout::toast_rise : -(1.f - p) * layout::toast_rise;

        dl->PushClipRect(bar.min, bar.max, true);
        const rect  line  = slot.offset(ImVec2(0.f, rise));
        const ImU32 color = color_for(current.kind);
        rect content = line;
        icons::draw(dl, icon_for(current.kind), content.cut_left(16.f, 10.f).center(), colors::with_alpha(color, p));
        draw::text(dl, fonts::label(), content, colors::with_alpha(colors::text, p), current.text.c_str());
        dl->PopClipRect();

        // The timer: a line along the bar's top edge that shrinks toward the center.
        const float remaining = 1.f - anim::clamp01((a - enter_time) / hold_time);
        const float half      = bar.width() * 0.5f * remaining;
        if (half > 0.5f)
            dl->AddLine(ImVec2(bar.center().x - half, bar.min.y), ImVec2(bar.center().x + half, bar.min.y),
                        colors::with_alpha(color, 0.8f * p), 1.f);
    }
}

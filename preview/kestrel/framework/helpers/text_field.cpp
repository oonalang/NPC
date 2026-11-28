
// ================================================================================
// Source Distribution:
//   Bot:     https://t.me/imguisource_bot
//   Primary: https://t.me/ImGui_Source_FIXNEY (ImGui Source)
//   Second:  https://t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/text_field.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cmath>
#include <cstring>

namespace
{
    ImGuiID focused = 0;

    int previous_char(const char* text, int at)
    {
        while (at > 0 && (text[--at] & 0xC0) == 0x80) {}
        return at;
    }

    int next_char(const char* text, int at)
    {
        const int length = (int)strlen(text);
        if (at >= length) return length;
        ++at;
        while (at < length && (text[at] & 0xC0) == 0x80) ++at;
        return at;
    }

    void erase(text_field::state& s, int from, int to)
    {
        memmove(s.text + from, s.text + to, strlen(s.text + to) + 1);
        s.cursor = from;
    }

    void insert(text_field::state& s, const char* utf8, int bytes)
    {
        if (s.all_selected)
        {
            s.text[0] = 0;
            s.cursor = 0;
            s.all_selected = false;
        }
        const int length = (int)strlen(s.text);
        if (length + bytes >= (int)sizeof(s.text))
            return;
        memmove(s.text + s.cursor + bytes, s.text + s.cursor, length - s.cursor + 1);
        memcpy(s.text + s.cursor, utf8, bytes);
        s.typed_at   = s.cursor;
        s.typed_time = anim::now();
        s.cursor += bytes;
    }

    bool handle_keys(text_field::state& s)
    {
        ImGuiIO& io = ImGui::GetIO();
        const bool ctrl = io.KeyCtrl;
        bool submitted = false;

        for (ImWchar c : io.InputQueueCharacters)
        {
            if (c < 32 || c == 127 || ctrl)
                continue;
            char utf8[5] = {};
            ImTextCharToUtf8(utf8, c);
            const int bytes = (int)strlen(utf8);
            insert(s, utf8, bytes);
        }

        auto pressed = [](ImGuiKey k) { return ImGui::IsKeyPressed(k, true); };
        if (ctrl && pressed(ImGuiKey_A)) s.all_selected = s.text[0] != 0;
        if (ctrl && pressed(ImGuiKey_C) && s.all_selected) ImGui::SetClipboardText(s.text);
        if (ctrl && pressed(ImGuiKey_V))
            if (const char* clip = ImGui::GetClipboardText())
                for (const char* p = clip; *p && *p != '\n' && *p != '\r';)
                {
                    unsigned int c = 0;
                    const int bytes = ImTextCharFromUtf8(&c, p, nullptr);
                    insert(s, p, bytes);
                    p += bytes;
                }

        if (pressed(ImGuiKey_Backspace))
        {
            if (s.all_selected)          { s.text[0] = 0; s.cursor = 0; s.all_selected = false; }
            else if (s.cursor > 0)       erase(s, previous_char(s.text, s.cursor), s.cursor);
        }
        if (pressed(ImGuiKey_Delete))
        {
            if (s.all_selected)                    { s.text[0] = 0; s.cursor = 0; s.all_selected = false; }
            else if (s.cursor < (int)strlen(s.text)) erase(s, s.cursor, next_char(s.text, s.cursor));
        }
        if (pressed(ImGuiKey_LeftArrow))  { s.cursor = s.all_selected ? 0 : previous_char(s.text, s.cursor); s.all_selected = false; }
        if (pressed(ImGuiKey_RightArrow)) { s.cursor = s.all_selected ? (int)strlen(s.text) : next_char(s.text, s.cursor); s.all_selected = false; }
        if (pressed(ImGuiKey_Home))       { s.cursor = 0; s.all_selected = false; }
        if (pressed(ImGuiKey_End))        { s.cursor = (int)strlen(s.text); s.all_selected = false; }
        if (pressed(ImGuiKey_Enter) || pressed(ImGuiKey_KeypadEnter)) submitted = true;
        if (pressed(ImGuiKey_Escape))     focused = 0;
        return submitted;
    }
}

namespace text_field
{
    void clear(state& s)
    {
        s.text[0] = 0;
        s.cursor = 0;
        s.all_selected = false;
    }

    void unfocus()
    {
        focused = 0;
    }

    bool any_focused()
    {
        return focused != 0;
    }

    bool render(const char* id, state& s, const char* placeholder, const rect& r)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImGuiID gid = ImGui::GetID(id);
        bool hovered = false;
        if (widgets::pressable(id, r, &hovered))
        {
            focused = gid;
            s.cursor = (int)strlen(s.text);
            s.all_selected = false;
        }
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !r.contains(ImGui::GetIO().MousePos) && focused == gid)
            focused = 0;
        if (hovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);

        const bool has_focus = focused == gid;
        const bool submitted = has_focus && handle_keys(s);

        // Quiet focus: a lighter fill and border, the caret is the only accent.
        const float focus = anim::follow(widgets::key(id, "focus"), has_focus ? 1.f : (hovered ? 0.4f : 0.f), 14.f);
        dl->AddRectFilled(r.min, r.max, widgets::faded(colors::mix(colors::raised, colors::raised_hot, focus)), layout::control_radius);
        dl->AddRect(r.min, r.max, widgets::faded(colors::mix(colors::line, colors::line_hot, focus)), layout::control_radius);

        const rect  inner     = r.inset(12.f, 0.f);
        ImFont*     font      = fonts::body();
        const float caret_x   = draw::measure(font, s.text, s.text + s.cursor).x;
        // Scroll so the caret stays inside the field.
        const float scroll    = anim::follow(widgets::key(id, "scroll"), ImMax(0.f, caret_x - inner.width() + 4.f), 20.f);
        const float text_y    = inner.center().y - draw::cap_center(font);

        dl->PushClipRect(inner.min, inner.max, true);
        if (!s.text[0])
        {
            draw::text(dl, font, ImVec2(inner.min.x, text_y), widgets::faded(colors::text_faint), placeholder);
        }
        else
        {
            if (s.all_selected && has_focus)
            {
                const float w = draw::measure(font, s.text).x;
                dl->AddRectFilled(ImVec2(inner.min.x - scroll - 2.f, inner.center().y - 10.f),
                                  ImVec2(inner.min.x - scroll + w + 2.f, inner.center().y + 10.f), colors::accent(0.25f), 4.f);
            }
            // Everything but the newest character is drawn as is; that one eases in from a little lower.
            const float appear = anim::ease_out_cubic((anim::now() - s.typed_time) / 0.18f);
            const bool  fresh  = s.typed_at >= 0 && s.typed_at < (int)strlen(s.text) && appear < 1.f;
            const char* split  = fresh ? s.text + s.typed_at : s.text + strlen(s.text);
            draw::text(dl, font, ImVec2(inner.min.x - scroll, text_y), widgets::faded(colors::text), s.text, split);
            if (fresh)
            {
                const char* after = s.text + next_char(s.text, s.typed_at);
                const float x = inner.min.x - scroll + draw::measure(font, s.text, split).x;
                draw::text(dl, font, ImVec2(x, text_y + (1.f - appear) * 4.f), widgets::faded(colors::with_alpha(colors::text, appear)), split, after);
                draw::text(dl, font, ImVec2(x + draw::measure(font, split, after).x, text_y), widgets::faded(colors::text), after);
            }
        }

        if (has_focus && !s.all_selected)
        {
            // The caret glides to its new place (relative to the field) and breathes instead of blinking.
            const float x     = anim::follow(widgets::key(id, "caret"), caret_x - scroll, 26.f);
            const float since = anim::now() - s.typed_time;
            const float pulse = since < 0.5f ? 1.f : 0.55f + 0.45f * std::cos((since - 0.5f) * 4.f);
            dl->AddRectFilled(ImVec2(inner.min.x + x, inner.center().y - 8.f), ImVec2(inner.min.x + x + 1.5f, inner.center().y + 8.f),
                              colors::accent(pulse), 1.f);
        }
        dl->PopClipRect();
        return submitted;
    }
}

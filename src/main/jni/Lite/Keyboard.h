#pragma once

#include "Widgets.h"
#include <array>
#include <cctype>

namespace lite_keyboard {

inline constexpr int closeKey = 0, firstDigit = 1, firstLetter = 11, deleteKey = 39;
inline constexpr int symbolsKey = 40, clearKey = 41, spaceKey = 42, caseKey = 43, doneKey = 44, keyCount = 45;
inline constexpr float openingSeconds = .32f;
inline constexpr float pressSeconds = .26f;

struct Geometry {
    ImVec2 position, size;
    float scale, padding, gap, header, rowHeight;
    int columns;
    bool compact;

    ImRect KeyRect(int row, float first, float span = 1.f) const
    {
        const float unit = (size.x - 2.f * padding + gap) / columns;
        const ImVec2 pos = position + ImVec2(padding + first * unit, header + row * (rowHeight + gap));
        return {pos, pos + ImVec2(span * unit - gap, rowHeight)};
    }
};

inline Geometry Fit(ImVec2 display, float reveal = 1.f, bool digitsOnly = false)
{
    display.x = std::isfinite(display.x) ? ImMax(1.f, display.x) : 1.f;
    display.y = std::isfinite(display.y) ? ImMax(1.f, display.y) : 1.f;
    const bool compact = display.x < 620.f || display.x < display.y;
    const float margin = ImMin(compact ? 5.f : 16.f, display.x * .05f);
    const float width = ImMin(display.x - margin * 2.f, digitsOnly ? 440.f : compact ? 560.f : 1080.f);
    const float desiredHeight = digitsOnly ? 292.f : compact ? 346.f : 324.f;
    const float height = ImMin(desiredHeight, display.y * (compact ? .53f : .52f));
    const float scale = height / desiredHeight;
    const float padding = ImMin((compact ? 8.f : 17.f) * scale, width * .04f);
    const float gap = ImMin((compact ? 4.f : 7.f) * scale, width * .02f);
    const float header = (compact ? 47.f : 52.f) * scale;
    const int rows = digitsOnly ? 4 : 5;
    const float rowHeight = (height - header - padding - gap * (rows - 1)) / rows;
    const float bottom = (compact ? 5.f : 12.f) * scale;
    const float slide = (1.f - ImClamp(reveal, 0.f, 1.f)) * 75.f * scale;
    return {{(display.x - width) * .5f, display.y - height - bottom + slide}, {width, height},
            scale, padding, gap, header, rowHeight, digitsOnly ? 4 : 10, compact};
}

inline std::size_t Length(const char* text, std::size_t capacity)
{
    std::size_t length = 0;
    if (text)
        while (length < capacity && text[length]) ++length;
    return length;
}

inline bool Append(char* buffer, std::size_t capacity, char value)
{
    const auto length = Length(buffer, capacity);
    if (!buffer || !capacity || length >= capacity - 1)
        return false;
    buffer[length] = value;
    buffer[length + 1] = 0;
    return true;
}

inline bool Backspace(char* buffer, std::size_t capacity)
{
    auto length = Length(buffer, capacity);
    if (!buffer || !length)
        return false;
    --length;
    while (length && (static_cast<unsigned char>(buffer[length]) & 0xc0u) == 0x80u) --length;
    buffer[length] = 0;
    return true;
}

struct Key { ImRect bounds{}; };
struct State {
    bool dragging = false, moved = false;
    ImVec2 grab{}, position{};
    ImGuiID owner = 0;
    char* buffer = nullptr;
    std::array<Key, keyCount> keys{};
    double shownAt = 0.0, lastTime = 0.0, pressedAt = -1.0;
    int frame = -2, pressedKey = -1;
    bool visible = false, uppercase = false, symbols = false, digitsOnly = false;
};
inline State state;
inline bool effectsEnabled = true;

enum class Tone { Letter, Number, Action, Selected, Confirm };
enum class Glyph { Text, Shift, Backspace, Close };

inline void KeyGlyph(ImDrawList* draw, ImVec2 center, Glyph glyph, float scale, ImU32 color)
{
    const auto at = [&](float x, float y) { return center + ImVec2(x, y) * scale; };
    const float stroke = 1.65f * scale;
    if (glyph == Glyph::Shift) {
        const ImVec2 arrow[]{at(-7, 0), at(0, -7), at(7, 0), at(3, 0), at(3, 6), at(-3, 6), at(-3, 0)};
        draw->AddPolyline(arrow, IM_ARRAYSIZE(arrow), color, ImDrawFlags_Closed, stroke);
    } else if (glyph == Glyph::Backspace) {
        const ImVec2 outline[]{at(-10, 0), at(-4, -6), at(9, -6), at(9, 6), at(-4, 6)};
        draw->AddPolyline(outline, IM_ARRAYSIZE(outline), color, ImDrawFlags_Closed, stroke);
        draw->AddLine(at(-1, -2.5f), at(4, 2.5f), color, stroke);
        draw->AddLine(at(-1, 2.5f), at(4, -2.5f), color, stroke);
    } else {
        draw->AddLine(at(-4, -4), at(4, 4), color, stroke);
        draw->AddLine(at(-4, 4), at(4, -4), color, stroke);
    }
}

inline bool DrawKey(int index, const char* label, ImRect bounds, float scale, double now, bool enabled,
                    bool animate, Tone tone = Tone::Letter, Glyph glyph = Glyph::Text)
{
    state.keys[index].bounds = bounds;
    ImGui::SetCursorScreenPos(bounds.Min);
    ImGui::PushID(index);
    ImGui::BeginDisabled(!enabled);
    const bool clicked = lite_widgets::Tap(ImGui::InvisibleButton("##key", bounds.GetSize()));
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    if (animate && clicked) {
        state.pressedKey = index;
        state.pressedAt = now;
    }
    ImGui::EndDisabled();
    ImGui::PopID();

    const ImU32 accent = lite_colors::Accent;
    const bool selected = tone == Tone::Selected;
    const bool confirm = tone == Tone::Confirm;
    const float pulse = animate && state.pressedKey == index ? 1.f - ImClamp(float(now - state.pressedAt) / pressSeconds, 0.f, 1.f) : 0.f;
    const bool flash = pulse > .86f;
    const float hot = ImMax(held ? 1.f : hovered ? .58f : 0.f, pulse);
    const ImU32 base = confirm ? lite_colors::AccentDark : selected ? lite_colors::BindItemBg :
        tone == Tone::Number ? IM_COL32(21, 20, 24, 255) :
        tone == Tone::Action ? IM_COL32(37, 32, 40, 255) : IM_COL32(31, 29, 35, 255);
    const ImU32 fill = flash ? lite_colors::TextBright : hot > 0.f ? Comic::Detail::Mix(base, accent, hot * .56f) : base;
    const ImU32 border = confirm || selected || hot > 0.f ? accent : IM_COL32(73, 67, 79, 255);
    const float depth = ImMin(3.4f * scale, bounds.GetHeight() * .12f);
    const ImRect face(bounds.Min + ImVec2(0.f, held ? depth : 0.f),
                      bounds.Max - ImVec2(0.f, held ? 0.f : depth));
    auto* draw = ImGui::GetWindowDrawList();
    const float radius = 6.f * scale;
    draw->AddRectFilled(bounds.Min, bounds.Max, ImGui::GetColorU32(IM_COL32(6, 5, 8, 255)), radius);
    draw->AddRectFilled(face.Min, face.Max, ImGui::GetColorU32(fill), radius);
    draw->AddRect(face.Min, face.Max, ImGui::GetColorU32(border), radius, 0, ImMax(.75f, scale));
    if (pulse > 0.f) {
        auto tint = ImGui::ColorConvertU32ToFloat4(accent);
        tint.w = pulse * .55f;
        const ImRect outline(face.Min - ImVec2(2.f, 2.f) * scale, face.Max + ImVec2(2.f, 2.f) * scale);
        draw->AddRect(outline.Min, outline.Max, ImGui::GetColorU32(tint), radius + 2.f * scale, 0, 2.f * scale);
    }

    const ImU32 normalInk = tone == Tone::Number || glyph == Glyph::Close ? lite_colors::TextDim : lite_colors::TextBright;
    const ImU32 ink = flash ? lite_colors::Ink : enabled ? normalInk : IM_COL32(141, 136, 145, 255);
    if (glyph != Glyph::Text) {
        const float iconScale = ImMin(1.16f * scale, face.GetWidth() / 24.f);
        KeyGlyph(draw, face.GetCenter(), glyph, iconScale, ImGui::GetColorU32(ink));
    } else {
        const float normalSize = tone == Tone::Letter ? 25.f : tone == Tone::Number ? 22.f : 15.f;
        const float limit = ImMin(normalSize * scale, face.GetHeight() * .76f);
        const float labelWidth = ImGui::GetFont()->CalcTextSizeA(limit, FLT_MAX, 0.f, label).x;
        const float available = ImMax(1.f, face.GetWidth() - 6.f * scale);
        const float size = labelWidth > available ? limit * (available / labelWidth) : limit;
        lite_ultima::TextLine(draw, face, label, size, ink);
    }
    return clicked;
}

inline void DrawFrame(const Geometry& geom, const char* buffer, std::size_t capacity, float progress)
{
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 lo = geom.position, hi = lo + geom.size;
    const float s = geom.scale;
    const ImU32 base = ImGui::GetColorU32(IM_COL32(16, 14, 20, 255));
    const ImU32 border = ImGui::GetColorU32(IM_COL32(100, 86, 104, 255));
    draw->AddRectFilled(lo, hi, base, 11.f * s);
    draw->AddRect(lo + ImVec2(.5f, .5f), hi - ImVec2(.5f, .5f), border, 10.f * s, 0, ImMax(.75f, s));
    const float left = lo.x + geom.padding, right = hi.x - geom.padding;
    const float ruleY = lo.y + geom.header - 8.f * s;
    const ImU32 accent = ImGui::GetColorU32(lite_colors::Accent);
    draw->AddLine(ImVec2(left, ruleY), ImVec2(right, ruleY), border, s);
    draw->AddLine(ImVec2(left, ruleY), ImVec2(left + ImMin(geom.size.x * .19f, 114.f * s), ruleY), accent, 2.f * s);
    if (progress > 0.f && progress < 1.f) {
        const float head = ImLerp(left, right, progress);
        const float start = ImMax(left, head - geom.size.x * .38f);
        const float strength = lite_ultima::EffectStrength(progress);
        auto shade = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
        shade.w = strength * .75f;
        const ImU32 glow = ImGui::GetColorU32(shade);
        const ImU32 clear = glow & ~IM_COL32_A_MASK;
        draw->AddRectFilledMultiColor(ImVec2(start, ruleY - 6.f * s), ImVec2(head, ruleY + 6.f * s),
                                      clear, glow, glow, clear);
        draw->AddCircleFilled(ImVec2(head, ruleY), 3.1f * s,
                              ImGui::GetColorU32(ImVec4(1.f, .83f, .86f, strength)), 16);
    }
    const float closeSize = 29.f * s;
    const float barY = lo.y + (geom.header - closeSize - 7.f * s) * .5f;
    const ImRect counter({right - (geom.compact ? 103.f : 122.f) * s, barY},
                         {right - closeSize - 10.f * s, barY + closeSize});
    std::size_t characters = 0;
    for (std::size_t i = 0, length = Length(buffer, capacity); i < length; ++i)
        if ((static_cast<unsigned char>(buffer[i]) & 0xc0u) != 0x80u) ++characters;
    char count[32];
    std::snprintf(count, sizeof(count), "%zu CHARS", characters);
    lite_ultima::TextLine(draw, counter, count, (geom.compact ? 11.f : 12.f) * s, lite_colors::TextDim, 1.f);

    const float brandRight = ImMin(left + 255.f * s, counter.Min.x - 7.f * s);
    lite_ultima::Wordmark(draw, {{left + 4.f * s, barY}, {brandRight, barY + closeSize}},
                         (geom.compact ? 17.f : 22.f) * s, s * .81f);
    if (counter.Min.x - brandRight > 92.f * s) {
        const char* mode = state.digitsOnly ? "NUMBER PAD" : state.symbols ? "SYMBOLS" : "KEYBOARD";
        lite_ultima::TextLine(draw, {{brandRight, barY}, {counter.Min.x, barY + closeSize}},
                              mode, 12.f * s, lite_colors::TextDim);
    }
}

inline void Render(const char* id, char* buffer, std::size_t capacity, bool* show, bool digitsOnly = false)
{
    if (!id || !show || !*show || !buffer || capacity < 2)
        return;
    const auto owner = ImHashStr(id);
    const int frame = ImGui::GetFrameCount();
    const double now = ImGui::GetTime();
    if (!state.visible || state.owner != owner || state.buffer != buffer || frame - state.frame > 1 ||
        state.digitsOnly != digitsOnly || now < state.lastTime || now - state.lastTime > .25) {
        const bool upper = state.uppercase, symbols = state.symbols;
        state = {};
        state.uppercase = upper;
        state.symbols = symbols;
        state.visible = true;
        state.digitsOnly = digitsOnly;
        state.owner = owner;
        state.buffer = buffer;
        state.shownAt = now;
    }
    state.lastTime = now;
    state.frame = frame;
    const bool animate = effectsEnabled && Comic::GetTheme().animate;
    const float age = float(now - state.shownAt);
    const float progress = animate ? ImClamp(age / openingSeconds, 0.f, 1.f) : 1.f;
    const float remaining = 1.f - progress;
    const float reveal = 1.f - remaining * remaining * remaining * remaining;
    auto geom = Fit(ImGui::GetIO().DisplaySize, reveal, digitsOnly);
    if (geom.size.x < 92.f || geom.rowHeight < 8.f)
        return;
    const bool enabled = age > .10f && reveal >= .9f;
    const auto& io = ImGui::GetIO();
    if (state.dragging && ImGui::IsMouseDown(0) && ImGui::IsMousePosValid() &&
        ImGui::IsMouseDragging(0)) {
        state.position = io.MousePos - state.grab;
        state.moved = true;
    }
    if (state.moved) {
        const auto limit = io.DisplaySize - geom.size;
        state.position.x = ImClamp(state.position.x, 0.f, ImMax(0.f, limit.x));
        state.position.y = ImClamp(state.position.y, 0.f, ImMax(0.f, limit.y));
        geom.position = state.position;
    }
    ImGui::SetNextWindowPos(geom.position, ImGuiCond_Always);
    ImGui::SetNextWindowSize(geom.size, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * (.4f + .6f * reveal));
    ImGui::Begin(id, nullptr, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetWindowFontScale(1.f);
    geom.position = ImGui::GetWindowPos();
    geom.size = ImGui::GetWindowSize();
    DrawFrame(geom, buffer, capacity, progress);

    // Reserve the title strip only. Key swipes and the close button stay independent.
    ImGui::SetCursorScreenPos(geom.position);
    ImGui::InvisibleButton("##move_keyboard",
        {geom.size.x - geom.padding - 36.f * geom.scale, geom.header - 5.f * geom.scale});
    if (enabled && ImGui::IsItemActivated() && ImGui::IsMouseDown(0)) {
        state.grab = io.MousePos - geom.position;
        state.dragging = true;
    }
    if (!ImGui::IsItemActive() || !ImGui::IsMouseDown(0)) state.dragging = false;
    const auto center = geom.position + ImVec2(geom.size.x * .5f, 4.f * geom.scale);
    const ImVec2 half(20.f * geom.scale, 0.f);
    ImGui::GetWindowDrawList()->AddLine(center - half, center + half,
        IM_COL32(190,190,195,170), 2.f * geom.scale);

    const auto key = [&](int index, const char* label, ImRect rect, Tone tone = Tone::Letter, Glyph glyph = Glyph::Text) {
        return DrawKey(index, label, rect, geom.scale, now, enabled, animate, tone, glyph);
    };
    const float size = 29.f * geom.scale;
    const ImVec2 close = geom.position + ImVec2(geom.size.x - geom.padding - size, (geom.header - size - 7.f * geom.scale) * .5f);
    if (key(closeKey, "", {close, close + ImVec2(size, size)}, Tone::Action, Glyph::Close)) *show = false;

    if (digitsOnly) {
        for (int i = 0; i < 9; ++i) {
            const char number[]{char('1' + i), 0};
            if (key(firstDigit + i, number, geom.KeyRect(i / 3, float(i % 3))))
                Append(buffer, capacity, number[0]);
        }
        if (key(firstDigit + 9, "0", geom.KeyRect(3, 0.f, 3.f))) Append(buffer, capacity, '0');
        if (key(deleteKey, "", geom.KeyRect(0, 3.f), Tone::Action, Glyph::Backspace)) Backspace(buffer, capacity);
        if (key(clearKey, "CLEAR", geom.KeyRect(1, 3.f), Tone::Action)) buffer[0] = 0;
        ImRect done = geom.KeyRect(2, 3.f);
        done.Max.y = geom.KeyRect(3, 3.f).Max.y;
        if (key(doneKey, "DONE", done, Tone::Confirm)) *show = false;
    } else {
        state.keys[state.symbols ? caseKey : deleteKey - 1] = {};
        const char* rows[]{"1234567890", state.symbols ? "!@#$%^&*()" : "qwertyuiop",
            state.symbols ? "_-+=:;/?.": "asdfghjkl", state.symbols ? "[]{}<>~|\\" : "-zxcvbnm"};
        int index = firstDigit;
        for (int row = 0; row < 4; ++row) {
            const int count = static_cast<int>(std::strlen(rows[row]));
            const float start = row == 3 ? (state.symbols ? 0.f : 1.f) : (10.f - count) * .5f;
            for (int column = 0; column < count; ++column) {
                const unsigned char letter = rows[row][column];
                const char label[]{char(state.uppercase ? std::toupper(letter) : letter), 0};
                if (key(index++, label, geom.KeyRect(row, start + column), row == 0 ? Tone::Number : Tone::Letter))
                    Append(buffer, capacity, label[0]);
            }
        }
        if (!state.symbols && key(caseKey, "", geom.KeyRect(3, 0.f), state.uppercase ? Tone::Selected : Tone::Action, Glyph::Shift))
            state.uppercase = !state.uppercase;
        if (key(deleteKey, "", geom.KeyRect(3, 9.f), Tone::Action, Glyph::Backspace)) Backspace(buffer, capacity);
        if (key(symbolsKey, state.symbols ? "ABC" : "#+=", geom.KeyRect(4, 0.f, 1.4f),
                state.symbols ? Tone::Selected : Tone::Action))
            state.symbols = !state.symbols;
        if (key(clearKey, "CLEAR", geom.KeyRect(4, 1.4f, 1.6f), Tone::Action)) buffer[0] = 0;
        if (key(spaceKey, "SPACE", geom.KeyRect(4, 3.f, 4.6f))) Append(buffer, capacity, ' ');
        if (key(doneKey, "DONE", geom.KeyRect(4, 7.6f, 2.4f), Tone::Confirm)) *show = false;
    }
    if (animate && *show && state.pressedKey >= 0) {
        const float hitProgress = ImClamp(float(now - state.pressedAt) / pressSeconds, 0.f, 1.f);
        const ImRect key = state.keys[state.pressedKey].bounds;
        if (hitProgress < 1.f && key.GetWidth() > 0.f)
            lite_ultima::DrawImpact(ImGui::GetWindowDrawList(), {geom.position, geom.position + geom.size},
                                    key.GetCenter(), geom.scale, hitProgress, lite_ultima::ImpactKind::Key, false, nullptr);
    }
    if (!*show)
        state.visible = false;
    ImGui::End();
    ImGui::PopStyleVar(3);
}

}

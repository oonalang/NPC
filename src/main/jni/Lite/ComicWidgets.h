#pragma once
#if __has_include("imgui.h")
#include "imgui.h"
#include "imgui_internal.h"
#else
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#endif
#include <cmath>
#include <cstdint>

namespace Comic {

struct Theme {
    ImU32 bg_panel = IM_COL32(26, 24, 28, 255);
    ImU32 bg_control = IM_COL32(42, 39, 45, 255);
    ImU32 outline = IM_COL32(14, 12, 16, 255);
    ImU32 cream = IM_COL32(244, 239, 227, 255);
    ImU32 accent = IM_COL32(255, 61, 127, 255);
    ImU32 accent_dark = IM_COL32(184, 38, 90, 255);
    ImU32 accent_soft = IM_COL32(58, 26, 40, 255);
    ImU32 text = IM_COL32(244, 239, 227, 255);
    ImU32 text_dim = IM_COL32(154, 148, 158, 255);
    ImU32 swatches[5] = {
        IM_COL32(255, 61, 127, 255), IM_COL32(183, 154, 232, 255),
        IM_COL32(130, 196, 234, 255), IM_COL32(143, 227, 168, 255),
        IM_COL32(242, 208, 138, 255)
    };
    float scale = 1.f;
    float transition_seconds = .12f;
    bool animate = true;
    ImFont* body_font = nullptr;
    ImFont* bold_font = nullptr;
    ImFont* comic_font = nullptr;
    bool (*accept_tap)(bool) = nullptr;
    bool (*allow_slider)(ImGuiID, bool) = nullptr;
};

inline Theme& GetTheme() {
    static Theme theme;
    return theme;
}

namespace Detail {
inline float Clamp(float value, float low, float high) { return ImClamp(value, low, high); }
inline float Scale() {
    const float value = GetTheme().scale;
    return std::isfinite(value) ? Clamp(value, .25f, 4.f) : 1.f;
}
inline float Px(float value) { return value * Scale(); }
inline ImVec2 Add(ImVec2 a, ImVec2 b) { return {a.x + b.x, a.y + b.y}; }
inline ImRect Shift(ImRect rect, float x, float y) {
    rect.Min = Add(rect.Min, {x, y});
    rect.Max = Add(rect.Max, {x, y});
    return rect;
}
inline ImU32 Mix(ImU32 a, ImU32 b, float t) {
    const ImVec4 first = ImGui::ColorConvertU32ToFloat4(a);
    const ImVec4 second = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32({
        first.x + (second.x - first.x) * t, first.y + (second.y - first.y) * t,
        first.z + (second.z - first.z) * t, first.w + (second.w - first.w) * t});
}
inline ImU32 Color(ImU32 value, float alpha = 1.f) {
    const float opacity = ImGui::GetStyle().Alpha * alpha;
    const unsigned channel = static_cast<unsigned>(((value >> IM_COL32_A_SHIFT) & 255u) * Clamp(opacity, 0.f, 1.f));
    return (value & ~IM_COL32_A_MASK) | (channel << IM_COL32_A_SHIFT);
}
inline ImU32 Darken(ImU32 value, float amount) { return Mix(value, GetTheme().outline, amount); }
inline ImGuiID Key(ImGuiID id, unsigned channel) {
    return ImHashData(&channel, sizeof(channel), id);
}
inline ImGuiStorage& Storage() {
    static ImGuiStorage storage;
    static ImGuiContext* owner = nullptr;
    if (owner != ImGui::GetCurrentContext()) {
        storage.Clear();
        owner = ImGui::GetCurrentContext();
    }
    return storage;
}
inline float Ease(float t) {
    t = Clamp(t, 0.f, 1.f);
    return 1.f - (1.f - t) * (1.f - t) * (1.f - t);
}
inline float Animate(ImGuiID id, unsigned channel, float target, bool immediate = false) {
    auto& storage = Storage();
    const ImGuiID key = Key(id, channel);
    const ImGuiID fromKey = Key(key, 1), targetKey = Key(key, 2);
    const ImGuiID timeKey = Key(key, 3), seenKey = Key(key, 4);
    const float now = static_cast<float>(ImGui::GetTime());
    const float duration = ImMax(.001f, GetTheme().transition_seconds);
    if (!storage.GetInt(seenKey) || !GetTheme().animate || immediate) {
        storage.SetInt(seenKey, 1);
        storage.SetFloat(fromKey, target);
        storage.SetFloat(targetKey, target);
        storage.SetFloat(timeKey, now - duration);
        return target;
    }
    const float previousTarget = storage.GetFloat(targetKey);
    const float from = storage.GetFloat(fromKey);
    const float age = Clamp((now - storage.GetFloat(timeKey)) / duration, 0.f, 1.f);
    const float current = from + (previousTarget - from) * Ease(age);
    if (target != previousTarget) {
        storage.SetFloat(fromKey, current);
        storage.SetFloat(targetKey, target);
        storage.SetFloat(timeKey, now);
    }
    return current;
}
inline ImU32 AnimateColor(ImGuiID id, unsigned channel, ImU32 color) {
    const ImVec4 value = ImGui::ColorConvertU32ToFloat4(color);
    return ImGui::ColorConvertFloat4ToU32({
        Animate(id, channel, value.x), Animate(id, channel + 1, value.y),
        Animate(id, channel + 2, value.z), Animate(id, channel + 3, value.w)});
}
inline void ChamferPoints(ImRect rect, float cut, ImVec2 (&points)[8]) {
    cut = ImMin(cut, ImMin(rect.GetWidth(), rect.GetHeight()) * .45f);
    points[0] = {rect.Min.x + cut, rect.Min.y};
    points[1] = {rect.Max.x - cut, rect.Min.y};
    points[2] = {rect.Max.x, rect.Min.y + cut};
    points[3] = {rect.Max.x, rect.Max.y - cut};
    points[4] = {rect.Max.x - cut, rect.Max.y};
    points[5] = {rect.Min.x + cut, rect.Max.y};
    points[6] = {rect.Min.x, rect.Max.y - cut};
    points[7] = {rect.Min.x, rect.Min.y + cut};
}
inline void Polygon(ImDrawList* draw, ImRect rect, ImU32 fill, float cut, float outline = 0.f,
                    ImU32 border = 0) {
    ImVec2 points[8];
    ChamferPoints(rect, cut, points);
    draw->AddConvexPolyFilled(points, 8, Color(fill));
    if (outline > 0.f) draw->AddPolyline(points, 8, Color(border), ImDrawFlags_Closed, outline);
}
inline void Highlight(ImDrawList* draw, ImRect rect, float cut) {
    rect.Expand(-Px(2.f));
    ImVec2 points[8];
    ChamferPoints(rect, cut, points);
    const ImVec2 edge[] = {points[6], points[7], points[0], points[1]};
    draw->AddPolyline(edge, 4, Color(GetTheme().cream, .35f), 0, Px(1.f));
}
inline void Frame(ImDrawList* draw, ImRect rect, ImU32 fill, ImU32 border = 0,
                  float cut = 3.5f) {
    const auto& theme = GetTheme();
    Polygon(draw, Shift(rect, Px(2.f), Px(2.f)), IM_COL32(0, 0, 0, 153), Px(cut));
    Polygon(draw, rect, fill, Px(cut), Px(2.5f), theme.outline);
    if (border) {
        ImRect inner = rect;
        inner.Expand(-Px(2.f));
        ImVec2 points[8];
        ChamferPoints(inner, Px(cut * .7f), points);
        draw->AddPolyline(points, 8, Color(border), ImDrawFlags_Closed, Px(1.5f));
    }
    Highlight(draw, rect, Px(cut * .7f));
}
inline void ImpactStart(ImGuiID id) {
    if (!GetTheme().animate) return;
    Storage().SetFloat(Key(id, 1900), static_cast<float>(ImGui::GetTime()));
    Storage().SetInt(Key(id, 1901), 1);
}
inline float ImpactPhase(ImGuiID id) {
    if (!GetTheme().animate || !Storage().GetInt(Key(id, 1901))) return 1.f;
    return Clamp((static_cast<float>(ImGui::GetTime()) - Storage().GetFloat(Key(id, 1900))) / .36f, 0.f, 1.f);
}
inline ImRect PressPose(ImRect rect, ImGuiID id, bool held) {
    if (!GetTheme().animate) return rect;
    const float compression = Animate(id, 1800, held ? 1.f : 0.f);
    const float t = ImpactPhase(id);
    const float bounce = t < 1.f ? std::sin(t * IM_PI * 3.f) * (1.f - t) : 0.f;
    const ImVec2 center = rect.GetCenter();
    const float x = 1.f + compression * .025f + bounce * .025f;
    const float y = 1.f - compression * .17f + bounce * .09f;
    const ImVec2 half(rect.GetWidth() * .5f * x, rect.GetHeight() * .5f * y);
    return {{center.x - half.x, center.y - half.y}, {center.x + half.x, center.y + half.y}};
}
inline void Impact(ImDrawList* draw, ImRect rect, ImGuiID id, bool trigger = false) {
    if (trigger) ImpactStart(id);
    const float t = ImpactPhase(id);
    if (t >= 1.f || rect.GetWidth() < Px(8) || rect.GetHeight() < Px(8)) return;
    const float travel = Ease(t);
    const float alpha = (1.f - t) * (1.f - t);
    const auto& theme = GetTheme();
    ImRect bounds = rect;
    bounds.Expand(Px(12));
    draw->PushClipRect(bounds.Min, bounds.Max, true);
    const float h = rect.GetHeight();
    const float span = ImMin(Px(24), h * .46f);
    const ImVec2 center = rect.GetCenter();
    for (int side = 0; side < 2; ++side) {
        const float dir = side ? 1.f : -1.f;
        const float edge = side ? rect.Max.x : rect.Min.x;
        for (int i = 0; i < 4; ++i) {
            const float rise = (i - 1.5f) * h * .23f;
            const float x = edge + dir * (Px(2) + travel * Px(10));
            const float y = center.y + rise;
            const float length = span * (.58f + .12f * i);
            const ImVec2 tip(x + dir * length, y + rise * .42f);
            const ImVec2 p(x - dir * Px(6), y - Px(2.5f) * (1.f - t));
            const ImVec2 q(x - dir * Px(3), y + Px(2.5f) * (1.f - t));
            draw->AddTriangleFilled(p, tip, q, Color(theme.outline, alpha));
            draw->AddTriangleFilled({x - dir * Px(3), y - Px(1.3f)}, tip,
                {x, y + Px(1.3f)}, Color(i & 1 ? theme.accent : theme.cream, alpha));
        }
    }
    draw->PopClipRect();
    draw->PushClipRect(rect.Min, rect.Max, true);
    const float sweep = rect.Min.x - span + (rect.GetWidth() + span * 2.f) * travel;
    if (t < .78f) {
        const ImVec2 streak[] = {{sweep, rect.Min.y}, {sweep + span, rect.Min.y},
            {sweep - span * .35f, rect.Max.y}, {sweep - span * 1.35f, rect.Max.y}};
        draw->AddConvexPolyFilled(streak, 4, Color(theme.cream, alpha * .27f));
    }
    const float pitch = ImMin(Px(5), rect.GetWidth() * .055f);
    const float rowPitch = ImMin(Px(5), h * .18f);
    for (int row = 0; row < 3; ++row) for (int column = 0; column < 5; ++column) {
        if (column > row + 2) continue;
        const float x = rect.Max.x - Px(4) - (column + .35f * (row & 1)) * pitch - travel * Px(12);
        const float y = rect.Max.y - Px(4) - (2 - row) * rowPitch;
        const float strength = 1.f - column * .12f;
        draw->AddCircleFilled({x,y}, Px(.8f + strength * .9f) * (1.f + .5f * std::sin(IM_PI*t)),
            Color(theme.accent, alpha * strength), 8);
    }
    const float spark = ImMin(Px(7), h * .22f) * (1.f - t);
    const ImVec2 p(rect.Max.x - span * .7f, rect.Min.y + h * .25f);
    const ImVec2 star[] = {{p.x,p.y-spark},{p.x+spark*.23f,p.y-spark*.23f},
        {p.x+spark,p.y},{p.x+spark*.23f,p.y+spark*.23f},{p.x,p.y+spark},
        {p.x-spark*.23f,p.y+spark*.23f},{p.x-spark,p.y},{p.x-spark*.23f,p.y-spark*.23f}};
    draw->AddTriangleFilled(star[0], star[1], star[7], Color(theme.cream, alpha));
    draw->AddTriangleFilled(star[2], star[3], star[1], Color(theme.cream, alpha));
    draw->AddTriangleFilled(star[4], star[5], star[3], Color(theme.cream, alpha));
    draw->AddTriangleFilled(star[6], star[7], star[5], Color(theme.cream, alpha));
    const ImVec2 core[] = {star[1], star[3], star[5], star[7]};
    draw->AddConvexPolyFilled(core, 4, Color(theme.cream, alpha));
    draw->PopClipRect();
}
inline void Slanted(ImDrawList* draw, ImRect rect, ImU32 fill, bool shadow = true) {
    const float skew = ImMin(Px(10.f), rect.GetWidth() * .12f);
    ImVec2 points[] = {{rect.Min.x + skew, rect.Min.y}, {rect.Max.x, rect.Min.y},
        {rect.Max.x - skew, rect.Max.y}, {rect.Min.x, rect.Max.y}};
    if (shadow) {
        ImVec2 shifted[4];
        for (int i = 0; i < 4; ++i) shifted[i] = Add(points[i], {Px(2), Px(2)});
        draw->AddConvexPolyFilled(shifted, 4, Color(IM_COL32(0, 0, 0, 153)));
    }
    draw->AddConvexPolyFilled(points, 4, Color(fill));
    draw->AddPolyline(points, 4, Color(GetTheme().outline), ImDrawFlags_Closed, Px(2.5f));
    const ImVec2 highlight[] = {{rect.Min.x + Px(3), rect.Max.y - Px(3)},
        {rect.Min.x + skew + Px(1), rect.Min.y + Px(2)}, {rect.Max.x - Px(4), rect.Min.y + Px(2)}};
    draw->AddPolyline(highlight, 3, Color(GetTheme().cream, .35f), 0, Px(1));
}
inline ImFont* Body() { return GetTheme().body_font ? GetTheme().body_font : ImGui::GetFont(); }
inline ImFont* Bold() { return GetTheme().bold_font ? GetTheme().bold_font : Body(); }
inline const char* TextEnd(const char* label) { return ImGui::FindRenderedTextEnd(label); }
inline ImVec2 Measure(const char* text, float size, ImFont* font = nullptr) {
    return (font ? font : Body())->CalcTextSizeA(size, FLT_MAX, 0.f, text, TextEnd(text));
}
inline void Text(ImDrawList* draw, ImRect rect, const char* label, ImU32 color,
                 float size = 17.f, bool bold = false, bool center = false) {
    if (rect.GetWidth() <= 0.f || rect.GetHeight() <= 0.f) return;
    ImFont* font = bold ? Bold() : Body();
    const float fontSize = Px(size);
    const auto measured = Measure(label, fontSize, font);
    const ImVec2 pos(rect.Min.x + (center ? ImMax(0.f, (rect.GetWidth() - measured.x) * .5f) : 0.f),
        rect.Min.y + (rect.GetHeight() - measured.y) * .5f);
    const ImVec4 clip(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
    draw->AddText(font, fontSize, pos, Color(color), label, TextEnd(label), 0.f, &clip);
    if (bold && !GetTheme().bold_font)
        draw->AddText(font, fontSize, Add(pos, {Px(.4f), 0}), Color(color), label, TextEnd(label), 0.f, &clip);
}
inline float LetterWidth(const char* text, float size, ImFont* font, float spacing) {
    float width = 0;
    const char* end = TextEnd(text);
    while (text < end) {
        unsigned codepoint;
        const int count = ImTextCharFromUtf8(&codepoint, text, end);
        if (count <= 0) break;
        if (codepoint >= 'a' && codepoint <= 'z') codepoint -= 'a' - 'A';
        const ImFontGlyph* glyph = font->FindGlyph(static_cast<ImWchar>(codepoint));
        width += (glyph ? glyph->AdvanceX * size / font->FontSize : 0.f) + spacing;
        text += count;
    }
    return ImMax(0.f, width - spacing);
}
inline void Lettering(ImDrawList* draw, ImRect rect, const char* label, float size,
                      ImU32 color, bool italic = false) {
    if (rect.GetWidth() <= 0 || rect.GetHeight() <= 0) return;
    ImFont* font = italic && GetTheme().comic_font ? GetTheme().comic_font : Bold();
    float fontSize = Px(size), spacing = Px(.7f);
    float width = LetterWidth(label, fontSize, font, spacing);
    const float fit = ImMin(1.f, rect.GetWidth() / ImMax(1.f, width + (italic ? fontSize * .15f : 0.f)));
    fontSize *= fit;
    spacing *= fit;
    width = LetterWidth(label, fontSize, font, spacing);
    ImVec2 pos(rect.Min.x + (rect.GetWidth() - width) * .5f,
        rect.Min.y + (rect.GetHeight() - fontSize) * .5f);
    draw->PushClipRect(rect.Min, rect.Max, true);
    const char* text = label;
    const char* end = TextEnd(label);
    while (text < end) {
        unsigned codepoint;
        const int count = ImTextCharFromUtf8(&codepoint, text, end);
        if (count <= 0) break;
        char upper[2] = {0, 0};
        const char* glyphText = text;
        const char* glyphEnd = text + count;
        if (codepoint >= 'a' && codepoint <= 'z') {
            upper[0] = static_cast<char>(codepoint - ('a' - 'A'));
            codepoint = static_cast<unsigned>(upper[0]);
            glyphText = upper;
            glyphEnd = upper + 1;
        }
        const int first = draw->VtxBuffer.Size;
        draw->AddText(font, fontSize, pos, Color(color), glyphText, glyphEnd);
        if (!GetTheme().bold_font && !(italic && GetTheme().comic_font))
            draw->AddText(font, fontSize, Add(pos, {Px(.4f), 0}), Color(color), glyphText, glyphEnd);
        if (italic) for (int index = first; index < draw->VtxBuffer.Size; ++index)
            draw->VtxBuffer[index].pos.x += (pos.y + fontSize - draw->VtxBuffer[index].pos.y) * .16f;
        const ImFontGlyph* glyph = font->FindGlyph(static_cast<ImWchar>(codepoint));
        pos.x += (glyph ? glyph->AdvanceX * fontSize / font->FontSize : 0.f) + spacing;
        text += count;
    }
    draw->PopClipRect();
}
inline bool Tap(bool pressed) {
    if (GetTheme().accept_tap) return GetTheme().accept_tap(pressed);
    return pressed && (ImGui::GetIO().MouseSource != ImGuiMouseSource_TouchScreen ||
        ImGui::GetIO().MouseDragMaxDistanceSqr[0] < Px(10.f) * Px(10.f));
}
inline void Focus(ImDrawList* draw, ImRect rect, ImGuiID id) {
    if (GImGui->NavId == id && !GImGui->NavDisableHighlight) {
        rect.Expand(-Px(5.f));
        ImVec2 points[8];
        ChamferPoints(rect, Px(2), points);
        draw->AddPolyline(points, 8, Color(GetTheme().cream, .8f), ImDrawFlags_Closed, Px(1));
    }
}
inline void Edited(ImGuiID id) { ImGui::MarkItemEdited(id); }
inline void Caption(ImDrawList* draw, ImVec2 pos, const char* text, float width) {
    ImRect rect(pos, Add(pos, {width, Px(28)}));
    Slanted(draw, rect, GetTheme().cream);
    rect.Expand(ImVec2(-Px(12), -Px(2)));
    Lettering(draw, rect, text, 19, GetTheme().outline, true);
}
}

inline void ResetAnimations() { Detail::Storage().Clear(); }
inline void SetAccent(ImU32 color) {
    auto& theme = GetTheme();
    theme.accent = color;
    const auto value = ImGui::ColorConvertU32ToFloat4(color);
    theme.accent_dark = ImGui::ColorConvertFloat4ToU32({value.x * (184.f / 255.f),
        value.y * (38.f / 61.f), value.z * (90.f / 127.f), value.w});
    theme.accent_soft = Detail::Mix(theme.bg_panel, color, .14f);
}

inline bool RadioPill(const char* label, int* value, int choice, ImVec2 size = {150, 44}) {
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    ImGui::PushID(choice);
    const ImGuiID id = ImGui::GetID(label);
    ImGui::BeginDisabled(value == nullptr);
    const bool pressed = Tap(ImGui::InvisibleButton(label, {Px(size.x), Px(size.y)}));
    const bool held = ImGui::IsItemActive();
    const bool hovered = ImGui::IsItemHovered();
    bool changed = pressed && value && *value != choice;
    if (changed) { *value = choice; Edited(id); }
    const bool selected = value && *value == choice;
    if (!ImGui::IsItemVisible()) {
        ImGui::EndDisabled();
        ImGui::PopID();
        return changed;
    }
    const auto& theme = GetTheme();
    const ImRect rect = Shift(ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()), 0, held ? Px(1) : 0);
    auto* draw = ImGui::GetWindowDrawList();
    const ImU32 fill = AnimateColor(id, 10, selected ? theme.accent_soft : theme.bg_control);
    const ImU32 border = AnimateColor(id, 20, selected ? theme.accent : IM_COL32(74, 70, 78, 255));
    Frame(draw, rect, Darken(fill, held ? .25f : hovered ? .04f : 0.f), border);
    const ImVec2 center(rect.Min.x + Px(25), rect.GetCenter().y);
    draw->AddCircleFilled(Add(center, {Px(1), Px(1)}), Px(11), Color(IM_COL32(0, 0, 0, 153)), 32);
    draw->AddCircleFilled(center, Px(10), Color(theme.outline), 32);
    draw->AddCircle(center, Px(10), Color(border), 32, Px(2));
    const float selectedAmount = Animate(id, 30, selected ? 1.f : 0.f);
    if (selectedAmount > .001f) {
        draw->AddCircleFilled(center, Px(6.3f) * selectedAmount, Color(theme.accent), 32);
        draw->AddCircleFilled(center, Px(3) * selectedAmount, Color(theme.cream), 24);
    }
    ImRect textRect({rect.Min.x + Px(44), rect.Min.y}, {rect.Max.x - Px(9), rect.Max.y});
    Lettering(draw, textRect, label, 16, selected ? theme.text : theme.text_dim);
    Impact(draw, rect, id, changed);
    Focus(draw, rect, id);
    ImGui::EndDisabled();
    ImGui::PopID();
    return changed;
}

inline bool AccentSwatch(const char* label, ImU32 color, bool selected) {
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    const ImGuiID id = ImGui::GetID(label);
    const bool pressed = Tap(ImGui::InvisibleButton(label, {Px(56), Px(56)}));
    const bool held = ImGui::IsItemActive();
    const bool changed = pressed && !selected;
    if (changed) { SetAccent(color); selected = true; Edited(id); }
    if (!ImGui::IsItemVisible()) return changed;
    ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    rect.Expand(-Px(6));
    rect = Shift(rect, 0, held ? Px(1) : 0);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(Add(rect.Min, {Px(2), Px(2)}), Add(rect.Max, {Px(2), Px(2)}),
        Color(IM_COL32(0, 0, 0, 153)), Px(8));
    draw->AddRectFilled(rect.Min, rect.Max, Color(Darken(color, held ? .25f : 0.f)), Px(8));
    draw->AddRect(rect.Min, rect.Max, Color(GetTheme().outline), Px(8), 0, Px(2.5f));
    const float ring = Animate(id, 10, selected ? 1.f : 0.f);
    if (ring > .001f) {
        ImRect gap = rect;
        gap.Expand(Px(2.5f));
        draw->AddRect(gap.Min, gap.Max, Color(GetTheme().outline, ring), Px(10.5f), 0, Px(2));
        ImRect outer = rect;
        outer.Expand(Px(5));
        draw->AddRect(outer.Min, outer.Max, Color(GetTheme().cream, ring), Px(13), 0, Px(3));
    }
    draw->PathArcTo({rect.Min.x + Px(8), rect.Min.y + Px(8)}, Px(6), IM_PI, IM_PI * 1.5f, 10);
    draw->PathLineTo({rect.Max.x - Px(9), rect.Min.y + Px(2)});
    draw->PathStroke(Color(GetTheme().cream, .35f), 0, Px(1));
    draw->AddLine({rect.Min.x + Px(2), rect.Min.y + Px(9)},
        {rect.Min.x + Px(2), rect.Max.y - Px(9)}, Color(GetTheme().cream, .35f), Px(1));
    Impact(draw, rect, id, changed);
    Focus(draw, rect, id);
    return changed;
}
inline bool AccentSwatch(ImU32 color, bool selected) {
    ImGui::PushID(static_cast<int>(color));
    const bool changed = AccentSwatch("##accent", color, selected);
    ImGui::PopID();
    return changed;
}

inline bool FancySlider(const char* label, float* value, float minimum, float maximum,
                        const char* format = "%.2f", bool* editRequested = nullptr,
                        const char* tagOverride = nullptr, bool editing = false) {
    if (editRequested) *editRequested = false;
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    const ImGuiID id = ImGui::GetID(label);
    const bool valid = value && std::isfinite(minimum) && std::isfinite(maximum) && maximum > minimum &&
        std::isfinite(static_cast<double>(maximum) - minimum);
    const float width = ImMax(1.f, ImMin(ImGui::GetContentRegionAvail().x, ImGui::CalcItemWidth()));
    ImGui::BeginDisabled(!valid);
    const bool pressed = ImGui::InvisibleButton(label, {width, Px(68)});
    const bool active = ImGui::IsItemActive();
    const ImRect bounds(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float tagWidth = ImMin(Px(78), width * .29f);
    const ImRect tagHit({bounds.Max.x - tagWidth, bounds.Min.y + Px(32)},
                        {bounds.Max.x, bounds.Min.y + Px(62)});
    bool tagCapture = false;
    if (editRequested) {
        const auto captureKey = Key(id, 1950);
        if (ImGui::IsItemActivated())
            Storage().SetInt(captureKey, tagHit.Contains(ImGui::GetIO().MousePos) ? 1 : 0);
        tagCapture = Storage().GetInt(captureKey) != 0;
        if (valid && tagCapture && Tap(pressed) && tagHit.Contains(ImGui::GetIO().MousePos))
            *editRequested = true;
        if (ImGui::IsMouseReleased(0) || (!active && !ImGui::GetIO().MouseDown[0]))
            Storage().SetInt(captureKey, 0);
    }
    const bool adjusting = !tagCapture && !editing &&
        (GetTheme().allow_slider ? GetTheme().allow_slider(id, active) : active);
    const ImRect rect = Shift(bounds, 0, active ? Px(1) : 0);
    const float left = rect.Min.x + Px(16), right = rect.Max.x - tagWidth - Px(25);
    const float y = rect.Min.y + Px(47);
    bool changed = false;
    float amount = valid && std::isfinite(*value) ? Clamp(static_cast<float>((static_cast<double>(*value) - minimum) /
        (static_cast<double>(maximum) - minimum)), 0.f, 1.f) : 0.f;
    if (valid && adjusting) {
        if ((GImGui->ActiveIdSource == ImGuiInputSource_Mouse || ImGui::IsMouseReleased(0)) &&
            (ImGui::GetIO().MouseDown[0] || ImGui::IsMouseReleased(0)))
            amount = Clamp((ImGui::GetIO().MousePos.x - left) / ImMax(1.f, right - left), 0.f, 1.f);
        else if (GImGui->ActiveIdSource != ImGuiInputSource_Mouse) {
            const float step = ImGui::GetIO().KeyShift ? .1f : .01f;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) amount = Clamp(amount + step, 0.f, 1.f);
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) amount = Clamp(amount - step, 0.f, 1.f);
        }
        const float next = static_cast<float>(static_cast<double>(minimum) +
            (static_cast<double>(maximum) - minimum) * amount);
        if (*value != next) { *value = next; changed = true; Edited(id); }
    }
    if (!ImGui::IsItemVisible()) { ImGui::EndDisabled(); return changed; }
    auto* draw = ImGui::GetWindowDrawList();
    const auto& theme = GetTheme();
    Text(draw, {{rect.Min.x, rect.Min.y}, {rect.Max.x, rect.Min.y + Px(25)}}, label, theme.text, 17, true);
    const ImRect track({left - Px(7), y - Px(7)}, {right + Px(7), y + Px(7)});
    draw->AddRectFilled(Add(track.Min, {Px(2), Px(2)}), Add(track.Max, {Px(2), Px(2)}),
        Color(IM_COL32(0, 0, 0, 153)), Px(7));
    draw->AddRectFilled(track.Min, track.Max, Color(IM_COL32(63, 59, 66, 255)), Px(7));
    const float displayed = Animate(id, 10, amount, active);
    const float knobX = left + (right - left) * displayed;
    const ImU32 accent = AnimateColor(id, 20, theme.accent);
    draw->PushClipRect(track.Min, {knobX, track.Max.y}, true);
    draw->AddRectFilled(track.Min, track.Max, Color(Darken(accent, active ? .18f : 0.f)), Px(7));
    draw->PopClipRect();
    draw->AddRect(track.Min, track.Max, Color(theme.outline), Px(7), 0, Px(2));
    draw->AddLine({track.Min.x + Px(6), track.Min.y + Px(2)},
        {track.Max.x - Px(6), track.Min.y + Px(2)}, Color(theme.cream, .35f), Px(1));
    const float radius = Px(14) * Animate(id, 30, active ? 1.17f : 1.f);
    const ImVec2 center(knobX, y);
    if (theme.animate && active) {
        const float pulse = .5f + .5f * std::sin(static_cast<float>(ImGui::GetTime()) * 22.f);
        for (int i = 0; i < 3; ++i) {
            const float offset = Px(7.f + i * 5.f);
            const float startX = center.x - radius - offset;
            const float endX = center.x - radius - Px(3);
            const float lineY = center.y - Px(7.f) + i * Px(7.f);
            draw->AddLine({startX, lineY + Px(2)}, {endX, lineY}, Color(theme.cream, .26f + pulse * .35f), Px(1.5f));
        }
    }
    draw->AddCircleFilled(Add(center, {Px(2), Px(2)}), radius, Color(IM_COL32(0, 0, 0, 153)), 40);
    draw->AddCircleFilled(center, radius, Color(Darken(theme.cream, active ? .1f : 0.f)), 40);
    draw->AddCircle(center, radius, Color(theme.outline), 40, Px(3));
    draw->PathArcTo(center, radius - Px(2.5f), IM_PI, IM_PI * 1.5f, 12);
    draw->PathStroke(Color(theme.cream, .35f), 0, Px(1));
    char buffer[96];
    const float shown = valid && std::isfinite(*value) ? *value : minimum;
    ImFormatString(buffer, IM_ARRAYSIZE(buffer), format ? format : "%.2f", static_cast<double>(shown));
    const ImRect tag({rect.Max.x - tagWidth, y - Px(14)}, {rect.Max.x - Px(2), y + Px(14)});
    if (editing) {
        draw->AddRectFilled(tag.Min, tag.Max, Color(theme.bg_control), Px(2));
        draw->AddRect(tag.Min, tag.Max, Color(theme.accent), Px(2), 0, Px(2));
    } else Slanted(draw, tag, theme.bg_control);
    ImRect tagBorder = tag;
    tagBorder.Expand(-Px(2));
    const float skew = ImMin(Px(8), tagBorder.GetWidth() * .12f);
    const ImVec2 border[] = {{tagBorder.Min.x + skew, tagBorder.Min.y}, {tagBorder.Max.x, tagBorder.Min.y},
        {tagBorder.Max.x - skew, tagBorder.Max.y}, {tagBorder.Min.x, tagBorder.Max.y}};
    draw->AddPolyline(border, 4, Color(theme.cream, .55f), ImDrawFlags_Closed, Px(1));
    ImRect textRect = tag;
    textRect.Expand(ImVec2(-Px(6), 0));
    Text(draw, textRect, tagOverride ? tagOverride : buffer, theme.cream, 15, true, true);
    if (editing && std::fmod(ImGui::GetTime(), 1.0) < .5)
        draw->AddLine({tag.Max.x-Px(7), tag.Min.y+Px(6)},
                      {tag.Max.x-Px(7), tag.Max.y-Px(6)}, Color(theme.cream), Px(1));
    Impact(draw, bounds, id, ImGui::IsItemActivated() || ImGui::IsItemDeactivatedAfterEdit());
    Focus(draw, bounds, id);
    ImGui::EndDisabled();
    return changed;
}

inline bool ComicToggle(const char* label, bool* value) {
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    const ImGuiID id = ImGui::GetID(label);
    const float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
    ImGui::BeginDisabled(value == nullptr);
    const bool pressed = Tap(ImGui::InvisibleButton(label, {width, Px(44)}));
    const bool held = ImGui::IsItemActive();
    const bool changed = pressed && value;
    if (changed) { *value = !*value; Edited(id); }
    const bool on = value && *value;
    if (!ImGui::IsItemVisible()) { ImGui::EndDisabled(); return changed; }
    if (changed) ImpactStart(id);
    const float position = Animate(id, 10, on ? 1.f : 0.f);
    const float phase = ImpactPhase(id);
    const float rebound = phase < 1.f ? std::sin(phase * IM_PI * 3.f) * (1.f - phase) : 0.f;
    const float squash = ImMax(.8f, 1.f + .30f * std::sin(IM_PI * position) + rebound * .18f);
    const ImVec2 origin = Add(ImGui::GetItemRectMin(), {0, held ? Px(1) : 0});
    const ImRect track(Add(origin, {0, Px(8)}), Add(origin, {Px(58), Px(36)}));
    const auto& theme = GetTheme();
    const ImU32 fill = AnimateColor(id, 20, on ? theme.accent : theme.bg_control);
    auto* draw = ImGui::GetWindowDrawList();
    Frame(draw, track, Darken(fill, held ? .25f : 0.f), 0, 4);
    for (int line = 0; line < 4; ++line) {
        const float x = track.Min.x + Px(10 + line * 9.f);
        draw->AddLine({x, track.Min.y + Px(6)}, {x - Px(6), track.Max.y - Px(6)},
            Color(theme.cream, position * .2f), Px(1));
    }
    const ImVec2 center(track.Min.x + Px(14 + 30 * position), track.GetCenter().y);
    const ImVec2 half(Px(9) * squash, Px(9) / squash);
    const ImRect knob({center.x - half.x, center.y - half.y}, {center.x + half.x, center.y + half.y});
    const ImU32 knobFill = AnimateColor(id, 30, on ? theme.cream : theme.text_dim);
    Frame(draw, knob, Darken(knobFill, held ? .12f : 0.f), 0, 2.5f);
    if (position > .001f) {
        const ImVec2 check[] = {{center.x - Px(4), center.y}, {center.x - Px(1), center.y + Px(3)},
            {center.x + Px(4), center.y - Px(4)}};
        draw->AddPolyline(check, 3, Color(theme.outline, position), 0, Px(1.8f));
    }
    Text(draw, {Add(origin, {Px(72), 0}), Add(origin, {width, Px(44)})}, label, theme.text);
    Impact(draw, track, id);
    Focus(draw, track, id);
    ImGui::EndDisabled();
    return changed;
}

inline bool BeginCombo(const char* label, const char* preview, int visibleItems = 6,
                       bool enabled = true, ImGuiComboFlags flags = 0) {
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    const ImGuiID id = ImGui::GetID(label);
    const ImGuiID popupID = ImHashStr("##ComicPopup", 0, id);
    const float width = ImMax(1.f, ImMin(ImGui::GetContentRegionAvail().x, ImGui::CalcItemWidth()));
    const ImVec2 start = ImGui::GetCursorScreenPos();
    ImGui::BeginDisabled(!enabled);
    const bool pressed = Tap(ImGui::InvisibleButton(label, {width, Px(62)}));
    const bool held = ImGui::IsItemActive();
    const bool visible = ImGui::IsItemVisible();
    const ImGuiLastItemData itemData = GImGui->LastItemData;
    ImRect button(Add(start, {0, Px(18)}), Add(start, {width, Px(62)}));
    button = Shift(button, 0, held ? Px(1) : 0);
    const ImGuiID timeKey = Key(id, 70);
    if (pressed && !ImGui::IsPopupOpen(popupID, 0)) {
        Storage().SetFloat(timeKey, static_cast<float>(ImGui::GetTime()));
        ImGui::OpenPopupEx(popupID, 0);
    }
    bool open = ImGui::IsPopupOpen(popupID, 0);
    if ((!visible || !enabled) && open) {
        ImGui::ClosePopupToLevel(GImGui->BeginPopupStack.Size, true);
        open = false;
    }
    const float rotation = Animate(id, 10, open ? 1.f : 0.f);
    auto* draw = ImGui::GetWindowDrawList();
    const auto& theme = GetTheme();
    if (visible) {
        Frame(draw, button, Darken(theme.bg_control, held ? .25f : 0.f));
        draw->AddLine({button.Min.x + Px(4), button.Min.y + Px(7)},
            {button.Min.x + Px(4), button.Max.y - Px(7)}, Color(theme.accent), Px(3));
        for (int row = 0; row < 5; ++row) for (int column = 0; column < 11; ++column) {
            const float x = button.Min.x + width * .67f + Px(column * 5.f + (row & 1) * 2.5f);
            if (x < button.Max.x - Px(45))
                draw->AddCircleFilled({x, button.Min.y + Px(9 + row * 6.f)}, Px(.8f), Color(theme.accent, .15f), 6);
        }
        Text(draw, {{button.Min.x + Px(18), button.Min.y}, {button.Max.x - Px(49), button.Max.y}},
            preview ? preview : "", theme.text);
        const ImRect arrowBox({button.Max.x - Px(36), button.Min.y + Px(9)},
            {button.Max.x - Px(10), button.Max.y - Px(9)});
        Frame(draw, arrowBox, theme.outline, 0, 3);
        const ImVec2 center = arrowBox.GetCenter();
        const float angle = rotation * IM_PI, cosine = std::cos(angle), sine = std::sin(angle);
        ImVec2 triangle[] = {{-6, -3}, {6, -3}, {0, 4}};
        for (auto& point : triangle) {
            const ImVec2 rotated((point.x * cosine - point.y * sine) * Scale(),
                (point.x * sine + point.y * cosine) * Scale());
            point = Add(center, rotated);
        }
        draw->AddTriangleFilled(triangle[0], triangle[1], triangle[2], Color(theme.cream));
        if (TextEnd(label) > label) {
            const float labelWidth = ImMin(width - Px(12), ImMax(Px(90),
                LetterWidth(label, Px(17), Bold(), Px(.7f)) + Px(32)));
            Caption(draw, Add(button.Min, {Px(10), -Px(16)}), label, labelWidth);
        }
        Impact(draw, button, id, pressed);
        Focus(draw, button, id);
    }
    ImGui::EndDisabled();
    if (!open) return false;
    const float elapsed = static_cast<float>(ImGui::GetTime()) - Storage().GetFloat(timeKey);
    const float reveal = theme.animate ? Ease(elapsed / ImMax(.001f, theme.transition_seconds)) : 1.f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 workMin = Add(viewport->WorkPos, {Px(4), Px(4)});
    const ImVec2 workMax = Add(viewport->WorkPos, viewport->WorkSize);
    const float rowHeight = Px(42), padding = Px(8);
    const float below = workMax.y - button.Max.y - Px(8);
    const float above = button.Min.y - workMin.y - Px(8);
    const float desired = rowHeight * ImClamp(visibleItems, 1, 8) + padding * 2;
    const bool upward = below < ImMin(desired, Px(140)) && above > below;
    const float height = ImMax(Px(1), ImMin(desired, upward ? above : below));
    const float popupWidth = ImMin(width, ImMax(Px(1), workMax.x - workMin.x - Px(4)));
    const float preferredX = flags & ImGuiComboFlags_PopupAlignLeft ? button.Max.x - popupWidth : button.Min.x;
    const float x = Clamp(preferredX, workMin.x, ImMax(workMin.x, workMax.x - popupWidth - Px(4)));
    const float y = upward ? button.Min.y - Px(6) - height : button.Max.y + Px(6);
    const float slide = Px(6) * (1.f - reveal);
    ImGui::SetNextWindowPos({x, Clamp(y - slide, workMin.y, ImMax(workMin.y, workMax.y - height - Px(4)))});
    ImGui::SetNextWindowSize({popupWidth, height});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {padding, padding});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, Px(12));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * ImMax(.01f, reveal));
    ImGui::PushStyleColor(ImGuiCol_Header, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, 0);
    if (!ImGui::BeginPopupEx(popupID, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar(6);
        return false;
    }
    auto* popup = ImGui::GetCurrentWindow();
    ImGui::GetCurrentWindow()->StateStorage.SetInt(ImHashStr("##impact_owner"), static_cast<int>(id));
    auto* popupDraw = ImGui::GetWindowDrawList();
    const ImRect shell(popup->Pos, Add(popup->Pos, popup->Size));
    popupDraw->PushClipRect(viewport->WorkPos, workMax, false);
    ImRect inkFrame = shell;
    inkFrame.Expand(-Px(2));
    Frame(popupDraw, inkFrame, theme.bg_panel, theme.accent, 4);
    popupDraw->PopClipRect();
    GImGui->LastItemData = itemData;
    return true;
}
inline void EndCombo() {
    ImGui::EndPopup();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(6);
}

inline ImU32 SelectableFill(bool selected, bool hovered, bool focused) {
    const auto& theme = GetTheme();
    if (selected) return theme.accent;
    return hovered || focused ? Detail::Mix(theme.bg_control, theme.cream, .10f) : theme.bg_control;
}

inline bool Selectable(const char* label, bool selected, ImGuiSelectableFlags flags = 0,
                       ImVec2 size = {0, 0}, float textInset = 30.f) {
    using namespace Detail;
    const ImVec2 start = ImGui::GetCursorScreenPos();
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = Px(42);
    const bool close = !(flags & ImGuiSelectableFlags_DontClosePopups);
    if (ImGui::GetIO().MouseSource == ImGuiMouseSource_TouchScreen)
        flags &= ~(ImGuiSelectableFlags_SelectOnClick | ImGuiSelectableFlags_SelectOnRelease | ImGuiSelectableFlags_AllowDoubleClick);
    ImGui::PushStyleColor(ImGuiCol_Text, 0);
    ImGui::PushStyleColor(ImGuiCol_Header, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, 0);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, 0);
    const bool pressed = Tap(ImGui::Selectable(label, selected, flags | ImGuiSelectableFlags_DontClosePopups, size));
    ImGui::PopStyleColor(4);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    const bool down = ImGui::IsItemActive();
    if (ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        const ImGuiID id = GImGui->LastItemData.ID;
        const auto& theme = GetTheme();
        const ImU32 fill = AnimateColor(id, 10, SelectableFill(selected, hovered || down, focused));
        ImRect row(Add(start, {Px(2), Px(3)}), Add(start, {size.x - Px(2), size.y - Px(4)}));
        if (pressed) ImpactStart(id);
        row = PressPose(Shift(row, 0, down ? Px(1) : 0), id, down);
        Slanted(draw, row, Darken(fill, down ? .24f : 0.f));
        if (selected) draw->AddLine({row.Min.x + Px(11), row.Min.y + Px(7)},
            {row.Min.x + Px(7), row.Max.y - Px(7)}, Color(theme.cream), Px(3));
        if (hovered || down) for (int line = 0; line < 3; ++line)
            draw->AddLine({row.Min.x + Px(17 + line * 3.f), row.Min.y + Px(8)},
                {row.Min.x + Px(10 + line * 3.f), row.Max.y - Px(8)}, Color(theme.cream, .65f), Px(1));
        Text(draw, {{row.Min.x + Px(textInset), row.Min.y}, {row.Max.x - Px(12), row.Max.y}},
            label, theme.cream, 16, selected);
        Impact(draw, row, id);
    }
    if (pressed) {
        auto* window = ImGui::GetCurrentWindow();
        const ImGuiID owner = static_cast<ImGuiID>(window->StateStorage.GetInt(ImHashStr("##impact_owner")));
        if (owner) ImpactStart(owner);
    }
    if (pressed && close && (ImGui::GetCurrentWindow()->Flags & ImGuiWindowFlags_Popup)) ImGui::CloseCurrentPopup();
    return pressed;
}

inline bool ComicCombo(const char* label, int* current, const char* const* items, int count) {
    const bool valid = current && items && count > 0;
    const bool selected = valid && *current >= 0 && *current < count;
    const char* preview = selected ? (items[*current] ? items[*current] : "(unnamed)") : valid ? "Select..." : "No items";
    bool changed = false;
    const ImGuiID id = ImGui::GetID(label);
    if (BeginCombo(label, preview, ImMin(count, 6), valid)) {
        const ImGuiLastItemData itemData = GImGui->LastItemData;
        for (int index = 0; index < count; ++index) {
            ImGui::PushID(index);
            if (Selectable(items[index] ? items[index] : "(unnamed)", *current == index)) {
                changed = *current != index;
                *current = index;
            }
            if (*current == index) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        EndCombo();
        GImGui->LastItemData = itemData;
    }
    if (changed) Detail::Edited(id);
    return changed;
}

inline bool InputText(const char* label, char* buffer, std::size_t capacity,
                      ImVec2 size = {0,0}, ImGuiInputTextFlags flags = 0, const char* hint = "Type here...") {
    using namespace Detail;
    if (ImGui::GetCurrentWindow()->SkipItems) return false;
    if (size.x <= 0) size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0) size.y = Px(44);
    const ImGuiID id = ImGui::GetID(label);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImRect rect(pos, Add(pos, size));
    const auto oldHash = static_cast<ImGuiID>(Storage().GetInt(Key(id, 1910)));
    const bool seen = Storage().GetInt(Key(id, 1911)) != 0;
    std::size_t length = 0;
    if (buffer) while (length < capacity && buffer[length]) ++length;
    const auto hash = buffer ? ImHashData(buffer, length) : 0;
    Storage().SetInt(Key(id, 1910), static_cast<int>(hash));
    Storage().SetInt(Key(id, 1911), 1);
    auto* draw = ImGui::GetWindowDrawList();
    const bool focused = GImGui->ActiveId == id;
    Frame(draw, rect, GetTheme().bg_control, focused ? GetTheme().accent : 0);
    draw->AddLine(Add(rect.Min,{Px(5),Px(8)}),{rect.Min.x+Px(5),rect.Max.y-Px(8)},Color(GetTheme().accent),Px(3));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,0);
    ImGui::PushStyleColor(ImGuiCol_Border,0);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{Px(14),ImMax(Px(4),(size.y-ImGui::GetFontSize())*.5f)});
    ImGui::PushItemWidth(size.x);
    const bool changed = ImGui::InputTextWithHint(label,hint,buffer,capacity,flags);
    ImGui::PopItemWidth();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    if (ImGui::IsItemVisible()) {
        Impact(draw,rect,id,changed || (seen && oldHash!=hash) || ImGui::IsItemActivated());
        Focus(draw,rect,id);
    }
    return changed;
}

struct AppearanceState {
    int theme = 0;
    float ui_scale = 1.f;
    int motion = 0;
    bool floating_windows = true, show_fps = true, compact_layout = false;
    bool enable_vfx = true, blur_background = false;
};

inline void DemoAppearance(AppearanceState& state) {
    using namespace Detail;
    ImGui::PushID(&state);
    auto* draw = ImGui::GetWindowDrawList();
    const auto& theme = GetTheme();
    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float brandingWidth = ImMin(width, Px(450));
    ImRect branding(origin, Add(origin, {brandingWidth, Px(68)}));
    Slanted(draw, branding, theme.accent);
    const ImRect name(Add(origin, {Px(14), Px(2)}), Add(origin, {brandingWidth * .55f, Px(64)}));
    Lettering(draw, Shift(name, Px(2), Px(2)), "SHAI", 46, theme.outline, true);
    Lettering(draw, name, "SHAI", 46, theme.cream, true);
    ImRect subtitle({name.Max.x + Px(8), origin.y + Px(20)},
        {branding.Max.x - Px(12), origin.y + Px(50)});
    Slanted(draw, subtitle, theme.outline);
    Lettering(draw, subtitle, "SHAICOM", 20, theme.cream, true);
    ImGui::Dummy({brandingWidth, Px(88)});
    const bool columns = width >= Px(790);
    const float gap = Px(38), leftWidth = columns ? width * .57f : width;
    const float rightWidth = columns ? width - leftWidth - gap : width;
    const ImVec2 first = ImGui::GetCursorScreenPos();
    Caption(draw, first, "Theme", Px(126));
    ImGui::SetCursorScreenPos(Add(first, {Px(4), Px(42)}));
    const float radioWidth = ImMin(Px(150), (leftWidth - Px(24)) / 3.f);
    RadioPill("Dark", &state.theme, 0, {radioWidth / Scale(), 44});
    ImGui::SameLine(0, Px(10));
    RadioPill("Light", &state.theme, 1, {radioWidth / Scale(), 44});
    ImGui::SameLine(0, Px(10));
    RadioPill("Classic", &state.theme, 2, {radioWidth / Scale(), 44});
    const float secondY = first.y + Px(112);
    const ImVec2 sliderPos = columns ? Add(first, {leftWidth + gap, 0}) : ImVec2(first.x, secondY);
    ImGui::SetCursorScreenPos(sliderPos);
    ImGui::PushItemWidth(rightWidth);
    FancySlider("UI scaling", &state.ui_scale, .75f, 1.5f, "%.2fx");
    ImGui::PopItemWidth();
    const float accentsY = columns ? secondY : secondY + Px(100);
    const ImVec2 accents(first.x, accentsY);
    Caption(draw, accents, "Accent color", Px(186));
    ImGui::SetCursorScreenPos(Add(accents, {Px(4), Px(38)}));
    for (int index = 0; index < 5; ++index) {
        ImGui::PushID(index);
        AccentSwatch(theme.swatches[index], theme.accent == theme.swatches[index]);
        ImGui::PopID();
        if (index != 4) ImGui::SameLine(0, 0);
    }
    const ImVec2 motionPos = columns ? ImVec2(sliderPos.x, accentsY) : ImVec2(first.x, accentsY + Px(112));
    ImGui::SetCursorScreenPos(motionPos);
    ImGui::PushItemWidth(rightWidth);
    const char* motion[] = {"SHAICOM (Lite)", "SHAICOM (Full)", "Reduced motion"};
    ComicCombo("Motion", &state.motion, motion, IM_ARRAYSIZE(motion));
    ImGui::PopItemWidth();
    const float optionsY = motionPos.y + (columns ? Px(118) : Px(98));
    draw->AddLine({first.x, optionsY - Px(18)}, {first.x + width, optionsY - Px(18)}, Color(theme.cream, .6f), Px(1));
    Caption(draw, {first.x, optionsY}, "Options", Px(145));
    const ImVec2 options(first.x + Px(4), optionsY + Px(38));
    ImGui::SetCursorScreenPos(options);
    ComicToggle("Enable floating windows", &state.floating_windows);
    ComicToggle("Show FPS", &state.show_fps);
    ComicToggle("Compact layout", &state.compact_layout);
    if (columns) ImGui::SetCursorScreenPos({sliderPos.x, options.y});
    ComicToggle("Enable VFX", &state.enable_vfx);
    ComicToggle("Blur background", &state.blur_background);
    ImGui::SetCursorScreenPos({first.x, options.y + Px(columns ? 150.f : 300.f)});
    ImGui::Dummy({width, Px(4)});
    ImGui::PopID();
}
inline void DemoAppearance() {
    static AppearanceState state;
    DemoAppearance(state);
}
}

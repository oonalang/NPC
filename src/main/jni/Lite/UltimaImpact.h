#pragma once

#include "../ImGui/imgui_internal.h"
#include "Colors.h"

namespace lite_ultima {

enum class ImpactKind { Toggle, Button, Slider, Navigation, Key };

struct Impact {
    static constexpr float duration = .54f;
    ImGuiID item = 0;
    ImVec2 center{};
    float scale = 1.f;
    double started = -1.0;
    ImpactKind kind = ImpactKind::Button;
    bool reversed = false;

    float Progress(double now) const
    {
        return started >= 0.0 && now >= started ? ImMin(1.f, float(now - started) / duration) : 1.f;
    }
};

inline ImU32 ImpactInk(ImU32 color, float alpha)
{
    ImVec4 ink = ImGui::ColorConvertU32ToFloat4(color);
    ink.w *= ImClamp(alpha, 0.f, 1.f);
    return ImGui::GetColorU32(ink);
}

inline ImRect ImpactPose(ImRect rect, bool held, float progress, float scale)
{
    const float rebound = progress < .24f ? 1.f - progress / .24f : 0.f;
    const float squeeze = held ? -.14f : .1f * rebound;
    if (squeeze == 0.f)
        return rect;
    const ImVec2 center = rect.GetCenter() + ImVec2(0.f, (held ? 2.f : -1.5f * rebound) * scale);
    const ImVec2 half(rect.GetWidth() * .5f * (1.f - .22f * squeeze),
                      rect.GetHeight() * .5f * (1.f + squeeze));
    return {center - half, center + half};
}

inline void DrawImpactWord(ImDrawList* draw, const char* text, const ImRect& clip, ImVec2 center,
                           float scale, float progress, ImFont* font)
{
    if (!font)
        font = ImGui::GetFont();
    const float pop = ImMin(1.f, progress * 6.f);
    const float fade = ImMin(1.f, 3.f * (1.f - progress));
    float size = (34.f + 11.f * pop) * scale;
    ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, text);
    const float room = clip.GetWidth() - 14.f * scale;
    if (room <= 0.f || extent.x <= 0.f)
        return;
    if (extent.x > room * .85f) {
        size *= room * .85f / extent.x;
        extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, text);
    }
    const float left = clip.Min.x + 6.f * scale;
    const ImVec2 pos(
        ImClamp(center.x - extent.x * .46f, left, ImMax(left, clip.Max.x - extent.x - 10.f * scale)),
        ImClamp(center.y - (48.f + 22.f * progress) * scale, clip.Min.y + 8.f * scale,
                ImMax(clip.Min.y + 8.f * scale, clip.Max.y - extent.y - 6.f * scale)));
    const ImU32 shadow = ImpactInk(IM_COL32(7, 6, 9, 255), fade);
    const ImU32 accent = ImpactInk(lite_colors::Accent, fade);
    const ImU32 white = ImpactInk(IM_COL32(255, 239, 243, 255), fade);
    const int first = draw->VtxBuffer.Size;
    draw->AddText(font, size, pos + ImVec2(3.f, 3.f) * scale, accent, text);
    for (const ImVec2 offset : {ImVec2(-2.f, 0.f), ImVec2(2.f, 0.f), ImVec2(0.f, -2.f), ImVec2(0.f, 2.f)})
        draw->AddText(font, size, pos + offset * scale, shadow, text);
    draw->AddText(font, size, pos, white, text);
    for (int i = first; i < draw->VtxBuffer.Size; ++i) {
        auto& v = draw->VtxBuffer[i].pos;
        v.y -= (v.x - pos.x) * .15f;
    }
}

inline void DrawInkPuff(ImDrawList* draw, ImVec2 center, float radius, float alpha, float scale)
{
    const auto at = [&](float x, float y) { return center + ImVec2(x, y) * radius; };
    draw->PathLineTo(at(-.87f, .22f));
    draw->PathBezierCubicCurveTo(at(-1.25f, -.3f), at(-.82f, -.77f), at(-.44f, -.64f), 5);
    draw->PathBezierCubicCurveTo(at(-.41f, -1.22f), at(.39f, -1.24f), at(.48f, -.59f), 6);
    draw->PathBezierCubicCurveTo(at(1.11f, -.72f), at(1.27f, .03f), at(.82f, .29f), 6);
    draw->PathBezierCubicCurveTo(at(.52f, .84f), at(-.18f, .7f), at(-.16f, .38f), 6);
    draw->PathBezierCubicCurveTo(at(-.49f, .6f), at(-.8f, .51f), at(-.87f, .22f), 5);
    draw->PathStroke(ImpactInk(IM_COL32(214, 192, 202, 255), alpha), ImDrawFlags_Closed, 1.55f * scale);
    draw->AddBezierQuadratic(at(-.58f, .07f), at(-.5f, -.24f), at(-.16f, -.2f),
                             ImpactInk(lite_colors::Accent, alpha * .8f), scale, 7);
}

inline void DrawImpact(ImDrawList* draw, const ImRect& clip, ImVec2 center, float uiScale,
                       float progress, ImpactKind kind, bool reversed, ImFont* font)
{
    if (progress >= 1.f || uiScale <= 0.f)
        return;

    const bool key = kind == ImpactKind::Key;
    const bool small = key || kind == ImpactKind::Slider;
    const float scale = uiScale * (key ? .41f : small ? .7f : kind == ImpactKind::Toggle ? .87f : 1.f);
    const float rest = 1.f - progress;
    const float travel = 1.f - rest * rest * rest;
    const float fade = ImMin(1.f, 2.65f * rest);
    const float strike = ImMax(0.f, 1.f - progress * 3.6f);
    const float sign = reversed ? -1.f : 1.f;
    const ImU32 hot = ImpactInk(lite_colors::Accent, fade);
    const ImU32 silver = ImpactInk(IM_COL32(255, 232, 239, 255), fade);
    const ImVec2 directions[]{
        {1, 0}, {.86f, .5f}, {.5f, .86f}, {0, 1}, {-.5f, .86f}, {-.86f, .5f},
        {-1, 0}, {-.86f, -.5f}, {-.5f, -.86f}, {0, -1}, {.5f, -.86f}, {.86f, -.5f}
    };
    const int count = key ? 6 : IM_ARRAYSIZE(directions);
    draw->PushClipRect(clip.Min, clip.Max, true);
    if (strike > 0.f && !small) {
        ImVec2 shock[2 * IM_ARRAYSIZE(directions)];
        for (int i = 0; i < IM_ARRAYSIZE(directions); ++i) {
            const ImVec2 dir = directions[i];
            const ImVec2 between = (dir + directions[(i + 1) % IM_ARRAYSIZE(directions)]) * .5f;
            shock[2 * i] = center + dir * ((28.f + (i % 4) * 4.f + 32.f * travel) * scale);
            shock[2 * i + 1] = center + between * ((15.f + 22.f * travel) * scale);
        }
        draw->AddPolyline(shock, IM_ARRAYSIZE(shock), ImpactInk(lite_colors::Accent, strike * .55f),
                          ImDrawFlags_Closed, 5.f * scale);
        draw->AddPolyline(shock, IM_ARRAYSIZE(shock), ImpactInk(lite_colors::TextBright, strike * .9f),
                          ImDrawFlags_Closed, 1.8f * scale);
    }
    for (int i = 0; i < count; ++i) {
        const ImVec2 raw = directions[key ? i * 2 : i];
        const ImVec2 dir(raw.x * sign, raw.y * .82f);
        const ImVec2 normal(-dir.y, dir.x);
        const float length = (i % 3 == 0 ? 33.f : i % 3 == 1 ? 25.f : 39.f) * scale;
        const ImVec2 base = center + dir * ((17.f + (i & 1) * 7.f + travel * (52.f + i % 4 * 13.f)) * scale);
        const ImVec2 tip = base + dir * (length * (.3f + .7f * rest));
        const float width = (2.f + (i % 3) * 1.45f) * scale * (.6f + .4f * rest);
        draw->AddTriangleFilled(base - normal * width, tip, base + normal * width, i % 3 ? hot : silver);
        if (strike > 0.f) {
            const auto inner = center + dir * ((10.f + 13.f * travel) * scale);
            draw->AddTriangleFilled(inner - normal * 3.4f * scale, base, inner + normal * 3.4f * scale,
                                    ImpactInk(lite_colors::TextBright, strike * .93f));
        }
        if (!key && i % 2 == 0) {
            const ImVec2 chip = base - dir * (7.5f * scale) + normal * ((5.f + 12.f * travel) * scale);
            const ImVec2 diamond[]{chip + dir * 4.2f * scale, chip + normal * 2.5f * scale,
                                   chip - dir * 4.2f * scale, chip - normal * 2.5f * scale};
            draw->AddConvexPolyFilled(diamond, 4, silver);
        }
    }
    if (!key) {
        const float mist = ImMin(1.f, 8.f * progress) * fade;
        const ImVec2 offsets[]{{-1, -.32f}, {.77f, .37f}, {.66f, -.58f}};
        if (mist > 0.f)
            for (const ImVec2 offset : offsets) {
                const ImVec2 position = center + ImVec2(offset.x * sign, offset.y) * ((29.f + travel * 36.f) * scale);
                DrawInkPuff(draw, position, (8.f + 7.f * travel) * scale, mist * .74f, scale);
            }

        const char* text = kind == ImpactKind::Toggle ? "SNAP!" : kind == ImpactKind::Slider ? "ZIP!" :
                           kind == ImpactKind::Navigation ? "SHING!" : "THUNK!";
        DrawImpactWord(draw, text, clip, center + ImVec2(sign * 16.f, 0.f) * scale, scale, progress, font);
    }
    draw->PopClipRect();
}

} // namespace lite_ultima

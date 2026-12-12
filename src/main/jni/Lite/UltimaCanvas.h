#pragma once

#include "Ultima.h"
#include "UltimaArtwork.h"

namespace lite_ultima {

struct Canvas {
    ImRect bounds;
    float scale;
    bool compact;

    ImVec2 At(float x, float y) const { return bounds.Min + ImVec2(x, y) * scale; }
    float WorkLeft() const { return At(compact ? 76.f : 298.f, 0.f).x; }
    float WorkRight() const { return bounds.Max.x - 24.f * scale; }
    float FooterY() const { return bounds.Max.y - 43.f * scale; }
    ImRect Minimize() const {
        return {ImVec2(bounds.Max.x - 56.f * scale, At(0, 13).y),
                ImVec2(bounds.Max.x - 20.f * scale, At(0, 47).y)};
    }
};

struct Navigation {
    ImRect bounds;
    ImVec2 center;
    float inner = 0.f;
    float outer = 0.f;
    float start = -1.07f;
    float end = 1.07f;
    bool compact;
    int count;

    ImVec2 OnArc(float radius, float angle) const {
        return center + ImVec2(-std::cos(angle), std::sin(angle)) * radius;
    }

    ImRect Row(int index) const {
        const float height = bounds.GetHeight() / count;
        const ImVec2 pos = bounds.Min + ImVec2(0.f, index * height);
        return {pos, pos + ImVec2(bounds.GetWidth(), height)};
    }

    ImVec2 ItemCenter(int index) const {
        if (compact)
            return Row(index).GetCenter();
        const float angle = ImLerp(start, end, (index + .5f) / count);
        return OnArc((inner + outer) * .5f, angle);
    }

    int Hit(ImVec2 pos) const {
        if (!bounds.Contains(pos))
            return -1;
        if (compact)
            return ImClamp(int((pos.y - bounds.Min.y) / bounds.GetHeight() * count), 0, count - 1);
        const ImVec2 direction = pos - center;
        const float radiusSquared = ImLengthSqr(direction);
        if (radiusSquared < inner * inner || radiusSquared > outer * outer)
            return -1;
        const float angle = std::atan2(direction.y, -direction.x);
        if (angle < start || angle > end)
            return -1;
        return ImClamp(int((angle - start) / (end - start) * count), 0, count - 1);
    }
};

inline Navigation MakeNavigation(const Canvas &canvas, int count)
{
    Navigation geometry{};
    geometry.compact = canvas.compact;
    geometry.count = count;
    if (canvas.compact) {
        geometry.bounds = {canvas.At(12.f, 81.f), ImVec2(canvas.At(66.f, 0.f).x,
            ImMin(canvas.At(0.f, 81.f + count * 52.f).y, canvas.FooterY() - 10.f * canvas.scale))};
    } else {
        geometry.bounds = {canvas.At(107.f, 78.f), canvas.At(277.f, 485.f)};
        geometry.center = canvas.At(342.f, 285.f);
        geometry.inner = 173.f * canvas.scale;
        geometry.outer = 228.f * canvas.scale;
    }
    return geometry;
}

inline void StrokeArc(ImDrawList *draw, const Navigation &rail, float radius, float start,
                      float end, ImU32 ink, float width)
{
    constexpr int steps = 40;
    for (int i = 0; i <= steps; ++i)
        draw->PathLineTo(rail.OnArc(radius, ImLerp(start, end, float(i) / steps)));
    draw->PathStroke(ink, 0, width);
}

inline void DrawSector(ImDrawList *draw, const Navigation &rail, int index, ImU32 fill, ImU32 stroke, float scale)
{
    const float start = ImLerp(rail.start, rail.end, float(index) / rail.count);
    const float end = ImLerp(rail.start, rail.end, float(index + 1) / rail.count);
    constexpr int steps = 8;
    const auto flags = draw->Flags;
    draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int step = 0; step < steps; ++step) {
        const float a = ImLerp(start, end, float(step) / steps);
        const float b = ImLerp(start, end, float(step + 1) / steps);
        draw->AddQuadFilled(rail.OnArc(rail.outer, a), rail.OnArc(rail.inner, a),
                            rail.OnArc(rail.inner, b), rail.OnArc(rail.outer, b), fill);
    }
    draw->Flags = flags;
    StrokeArc(draw, rail, rail.inner, start, end, stroke, scale);
    StrokeArc(draw, rail, rail.outer, start, end, stroke, scale);
    draw->AddLine(rail.OnArc(rail.inner, start), rail.OnArc(rail.outer, start), stroke, scale);
    draw->AddLine(rail.OnArc(rail.inner, end), rail.OnArc(rail.outer, end), stroke, scale);
}

inline void DrawCanvas(ImDrawList *draw, const Canvas &canvas)
{
    const float s = canvas.scale;
    const ImVec2 lo = canvas.bounds.Min;
    const ImVec2 hi = canvas.bounds.Max;
    const ImU32 background = ImGui::GetColorU32(lite_colors::Bg);
    const ImU32 clear = background & ~IM_COL32_A_MASK;
    const ImU32 edge = ImGui::GetColorU32(lite_colors::CardBorder);
    const ImU32 trim = ImGui::GetColorU32(IM_COL32(145, 143, 147, 220));
    draw->AddRectFilled(lo, hi, background);
    if (!canvas.compact) {
        const ImRect art(canvas.At(0.f, 46.f), ImVec2(canvas.At(285.f, 0.f).x, hi.y));
        ultima_artwork::Draw(draw, art, ImGui::GetColorU32(IM_COL32(207, 207, 210, 245)));
        draw->AddRectFilledMultiColor(art.Min, ImVec2(art.Max.x, art.Min.y + 90.f * s),
                                      background, background, clear, clear);
        draw->AddRectFilledMultiColor(ImVec2(art.Min.x + 85.f * s, art.Min.y), art.Max,
                                      clear, background, background, clear);
        draw->AddRectFilledMultiColor(ImVec2(art.Min.x, hi.y - 130.f * s), art.Max,
                                      clear, clear, background, background);
    }

    const ImVec2 inset(14.f * s, 14.f * s);
    const float arm = 14.f * s;
    for (int x : {0, 1}) for (int y : {0, 1}) {
        const ImVec2 corner(x ? hi.x - inset.x : lo.x + inset.x, y ? hi.y - inset.y : lo.y + inset.y);
        draw->AddLine(corner, corner + ImVec2(x ? -arm : arm, 0), trim, s);
        draw->AddLine(corner, corner + ImVec2(0, y ? -arm : arm), trim, s);
    }

    const float guideY = canvas.At(0.f, 53.f).y;
    const float ruleLeft = canvas.compact ? lo.x + 22.f * s : canvas.WorkLeft() - 22.f * s;
    const ImVec2 headerLine[]{ImVec2(ruleLeft - (canvas.compact ? 0.f : 29.f * s), guideY + 30.f * s),
                             ImVec2(ruleLeft, guideY), ImVec2(hi.x - 20.f * s, guideY)};
    draw->AddPolyline(headerLine + (canvas.compact ? 1 : 0), canvas.compact ? 2 : 3, edge, 0, s);

    const float footer = canvas.FooterY();
    const float mid = (lo.x + hi.x) * .5f;
    const float notch = canvas.compact ? 25.f * s : 87.f * s;
    const float left = lo.x + 28.f * s, right = hi.x - 28.f * s;
    const ImVec2 footerLine[]{
        ImVec2(left, footer - 8.f * s), ImVec2(left + 8.f * s, footer),
        ImVec2(mid - notch, footer), ImVec2(mid - notch + 11.f * s, footer + 7.f * s),
        ImVec2(mid + notch - 11.f * s, footer + 7.f * s), ImVec2(mid + notch, footer),
        ImVec2(right - 8.f * s, footer), ImVec2(right, footer - 8.f * s)
    };
    draw->AddPolyline(footerLine, IM_ARRAYSIZE(footerLine), trim, 0, s);
    const ImVec2 flare(mid, footer + 7.f * s);
    draw->AddLine(flare - ImVec2(7.f, 0.f) * s, flare + ImVec2(7.f, 0.f) * s, trim, s);
    draw->AddLine(flare - ImVec2(0.f, 5.f) * s, flare + ImVec2(0.f, 5.f) * s, trim, s);
}

inline void SessionGraphic(ImDrawList *draw, ImRect rect, float scale)
{
    Surface(draw, rect, lite_colors::Bg, lite_colors::CardBorder, scale);
    const ImVec2 center = rect.GetCenter();
    const float radius = ImMin(rect.GetHeight(), rect.GetWidth()) * .33f;
    const ImU32 grid = ImGui::GetColorU32(IM_COL32(63, 61, 66, 154));
    const ImU32 ink = ImGui::GetColorU32(lite_colors::TextDim);
    const ImU32 accent = ImGui::GetColorU32(lite_colors::Accent);
    for (int i = -2; i <= 2; ++i) {
        for (int j = -4; j <= 4; ++j) {
            const ImVec2 dot = center + ImVec2(j * radius * .48f, i * radius * .48f);
            if (rect.Contains(dot))
                draw->AddCircleFilled(dot, .7f * scale, grid, 5);
        }
    }
    draw->AddLine(ImVec2(rect.Min.x + 10.f * scale, center.y), ImVec2(rect.Max.x - 10.f * scale, center.y), grid, scale);
    draw->AddLine(ImVec2(center.x, rect.Min.y + 10.f * scale), ImVec2(center.x, rect.Max.y - 10.f * scale), grid, scale);
    draw->AddCircle(center, radius, grid, 40, scale);
    draw->AddCircle(center, radius * .72f, grid, 36, scale);
    for (int x : {-1, 1}) for (int y : {-1, 1}) {
        const auto corner = center + ImVec2(x, y) * (radius * .62f);
        draw->AddLine(corner, corner - ImVec2(x * 9.f * scale, 0.f), ink, scale);
        draw->AddLine(corner, corner - ImVec2(0.f, y * 9.f * scale), ink, scale);
    }
    ultima_icons::DrawMark(draw, center, 1.15f * scale, ink, accent);
}

} // namespace lite_ultima

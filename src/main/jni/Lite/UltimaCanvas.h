#pragma once

#include "Ultima.h"
#include "UltimaArtwork.h"
#include "UltimaMotion.h"
#include <array>
#include <cmath>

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

inline constexpr int kNavigationSlots = 7;
inline constexpr int kSectorSegments = 6;
inline constexpr int kRailSegments = kNavigationSlots * kSectorSegments;

struct Navigation {
    static constexpr float start = -1.07f;
    static constexpr float end = 1.07f;
    static constexpr int count = kNavigationSlots;
    ImRect bounds;
    ImVec2 center;
    float inner = 0.f;
    float outer = 0.f;
    bool compact = false;

    ImVec2 OnArc(float radius, float angle) const {
        return center + ImVec2(-std::cos(angle), std::sin(angle)) * radius;
    }

    ImRect Row(int index) const {
        const float height = bounds.GetHeight() / count;
        const ImVec2 pos = bounds.Min + ImVec2(0.f, index * height);
        return {pos, pos + ImVec2(bounds.GetWidth(), height)};
    }

    ImVec2 ItemCenter(int index) const;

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

template<int segments>
inline std::array<ImVec2, segments + 1> ArcDirections(float start, float end)
{
    std::array<ImVec2, segments + 1> directions;
    for (int i = 0; i <= segments; ++i) {
        const float angle = ImLerp(start, end, float(i) / segments);
        directions[i] = ImVec2(-std::cos(angle), std::sin(angle));
    }
    return directions;
}

inline const auto &SectorDirections()
{
    static const auto directions = ArcDirections<kRailSegments>(Navigation::start, Navigation::end);
    return directions;
}

inline ImVec2 Navigation::ItemCenter(int index) const
{
    if (compact)
        return Row(index).GetCenter();
    const auto direction = SectorDirections()[index * kSectorSegments + kSectorSegments / 2];
    return center + direction * ((inner + outer) * .5f);
}

inline Navigation MakeNavigation(const Canvas &canvas)
{
    Navigation geometry{};
    geometry.compact = canvas.compact;
    if (canvas.compact) {
        geometry.bounds = {canvas.At(12.f, 81.f), ImVec2(canvas.At(66.f, 0.f).x,
            ImMin(canvas.At(0.f, 81.f + geometry.count * 52.f).y, canvas.FooterY() - 10.f * canvas.scale))};
    } else {
        geometry.bounds = {canvas.At(107.f, 78.f), canvas.At(277.f, 485.f)};
        geometry.center = canvas.At(342.f, 285.f);
        geometry.inner = 173.f * canvas.scale;
        geometry.outer = 228.f * canvas.scale;
    }
    return geometry;
}

inline void DrawRail(ImDrawList *draw, const Navigation &rail, int active, int hovered, float scale, ImU32 activeFill)
{
    constexpr int guideSegments = 36;
    static const auto guideDirections = ArcDirections<guideSegments>(Navigation::start - .24f, Navigation::end + .24f);
    const auto &directions = SectorDirections();
    ImVec2 guide[guideSegments + 1];
    for (int i = 0; i <= guideSegments; ++i)
        guide[i] = rail.center + guideDirections[i] * (rail.outer + 13.f * scale);
    draw->AddPolyline(guide, IM_ARRAYSIZE(guide), ImGui::GetColorU32(IM_COL32(115, 112, 118, 140)), 0, .8f * scale);
    for (int i = 0; i <= guideSegments; ++i)
        guide[i] = rail.center + guideDirections[i] * (rail.outer + 4.f * scale);
    draw->AddPolyline(guide, IM_ARRAYSIZE(guide), ImGui::GetColorU32(IM_COL32(224, 221, 225, 230)), 0, 1.1f * scale);
    for (int index : {0, kRailSegments}) {
        const ImVec2 point = rail.center + directions[index] * (rail.outer + 4.f * scale);
        draw->AddCircleFilled(point, 7.f * scale, ImGui::GetColorU32(IM_COL32(250, 248, 251, 36)), 16);
        draw->AddCircleFilled(point, 3.3f * scale, ImGui::GetColorU32(lite_colors::TextBright), 12);
    }

    ImVec2 inner[kRailSegments + 1], outer[kRailSegments + 1];
    for (int i = 0; i <= kRailSegments; ++i) {
        inner[i] = rail.center + directions[i] * rail.inner;
        outer[i] = rail.center + directions[i] * rail.outer;
    }

    const ImU32 baseFill = ImGui::GetColorU32(lite_colors::Rail);
    const ImU32 hoverFill = ImGui::GetColorU32(lite_colors::Card);
    const ImU32 selectedFill = ImGui::GetColorU32(activeFill);
    const auto flags = draw->Flags;
    draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int slot = 0; slot < rail.count; ++slot) {
        const ImU32 fill = slot == active ? selectedFill : slot == hovered ? hoverFill : baseFill;
        const int first = slot * kSectorSegments;
        for (int i = first; i < first + kSectorSegments; ++i)
            draw->AddQuadFilled(outer[i], inner[i], inner[i + 1], outer[i + 1], fill);
    }
    draw->Flags = flags;

    const ImU32 edge = ImGui::GetColorU32(lite_colors::CardBorder);
    draw->AddPolyline(inner, IM_ARRAYSIZE(inner), edge, 0, .8f * scale);
    draw->AddPolyline(outer, IM_ARRAYSIZE(outer), edge, 0, .8f * scale);
    for (int i = 0; i <= kRailSegments; i += kSectorSegments)
        draw->AddLine(inner[i], outer[i], edge, .8f * scale);

    const ImU32 accent = ImGui::GetColorU32(lite_colors::Accent);
    const int first = active * kSectorSegments, last = first + kSectorSegments;
    draw->AddPolyline(inner + first, kSectorSegments + 1, accent, 0, 1.15f * scale);
    draw->AddPolyline(outer + first, kSectorSegments + 1, accent, 0, 1.15f * scale);
    draw->AddLine(inner[first], outer[first], accent, 1.15f * scale);
    draw->AddLine(inner[last], outer[last], accent, 1.15f * scale);
}

inline void DrawRailTrace(ImDrawList *draw, const Navigation &rail, float slot, bool forward, float strength, float scale)
{
    const float offset = (slot + .5f) / rail.count;
    const float direction = forward ? -1.f : 1.f;
    const auto accent = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
    const ImU32 glow = ImGui::GetColorU32(ImVec4(accent.x, accent.y, accent.z, strength * .32f));
    const ImU32 trailColor = ImGui::GetColorU32(ImVec4(accent.x, accent.y, accent.z, strength * .94f));
    const ImU32 spark = ImGui::GetColorU32(ImVec4(1.f, .94f, .96f, strength));
    ImVec2 trail[10];
    for (int i = 0; i < IM_ARRAYSIZE(trail); ++i) {
        const float tail = float(i) / (IM_ARRAYSIZE(trail) - 1) * .22f * strength;
        const float at = ImClamp(offset + tail * direction, 0.f, 1.f);
        trail[i] = rail.compact ? ImVec2(rail.bounds.Min.x, ImLerp(rail.bounds.Min.y, rail.bounds.Max.y, at)) :
            rail.OnArc(rail.outer + 4.f * scale, ImLerp(Navigation::start, Navigation::end, at));
    }
    draw->AddPolyline(trail, IM_ARRAYSIZE(trail), glow, 0, 10.f * scale);
    draw->AddPolyline(trail, IM_ARRAYSIZE(trail), trailColor, 0, 3.6f * scale);
    draw->AddPolyline(trail, 4, spark, 0, 1.7f * scale);
    draw->AddCircleFilled(trail[0], 10.f * scale, glow, 20);
    draw->AddCircleFilled(trail[0], 4.5f * scale, spark, 16);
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

inline void SessionGraphic(ImDrawList *draw, ImRect rect, float scale, float progress)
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
                draw->AddRectFilled(dot - ImVec2(.55f, .55f) * scale, dot + ImVec2(.55f, .55f) * scale, grid);
        }
    }
    draw->AddLine(ImVec2(rect.Min.x + 10.f * scale, center.y), ImVec2(rect.Max.x - 10.f * scale, center.y), grid, scale);
    draw->AddLine(ImVec2(center.x, rect.Min.y + 10.f * scale), ImVec2(center.x, rect.Max.y - 10.f * scale), grid, scale);
    draw->AddCircle(center, radius, grid, 40, scale);
    draw->AddCircle(center, radius * .72f, grid, 36, scale);
    if (progress > 0.f && progress < 1.f) {
        const float strength = EffectStrength(progress);
        const float y = ImLerp(rect.Min.y + 6.f * scale, rect.Max.y - 8.f * scale, progress);
        const float left = rect.Min.x + 7.f * scale, right = rect.Max.x - 7.f * scale;
        const auto tint = ImGui::ColorConvertU32ToFloat4(lite_colors::Accent);
        const ImU32 band = ImGui::GetColorU32(ImVec4(tint.x, tint.y, tint.z, strength * .48f));
        const ImU32 clear = band & ~IM_COL32_A_MASK;
        draw->AddRectFilledMultiColor(ImVec2(left, ImMax(rect.Min.y + scale, y - 29.f * scale)),
                                      ImVec2(right, y), clear, clear, band, band);
        draw->AddLine(ImVec2(left, y), ImVec2(right, y), band, 5.f * scale);
        draw->AddLine(ImVec2(left, y), ImVec2(right, y), ImGui::GetColorU32(ImVec4(1.f, .7f, .75f, strength)), 1.65f * scale);
    }
    for (int x : {-1, 1}) for (int y : {-1, 1}) {
        const auto corner = center + ImVec2(x, y) * (radius * .62f);
        draw->AddLine(corner, corner - ImVec2(x * 9.f * scale, 0.f), ink, scale);
        draw->AddLine(corner, corner - ImVec2(0.f, y * 9.f * scale), ink, scale);
    }
    ultima_icons::DrawMark(draw, center, 1.15f * scale, ink, accent);
}

} // namespace lite_ultima

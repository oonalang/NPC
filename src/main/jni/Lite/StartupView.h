#pragma once
#include "Widgets.h"
#include "StartupMotion.h"
#include "ComicAssets.h"
#include "ComicDraw.h"

namespace lite_startup {
inline ImU32 Ink(int gray, float alpha = 1.f) {
    return IM_COL32(gray, gray, gray, int(255.f * ImClamp(alpha * ImGui::GetStyle().Alpha, 0.f, 1.f)));
}
inline void Centered(ImFont* font, float size, ImVec2 center, const char* text, ImU32 color) {
    if (!font) font = ImGui::GetFont();
    const auto measured = font->CalcTextSizeA(size, FLT_MAX, 0, text);
    ImGui::GetWindowDrawList()->AddText(font, size, {center.x - measured.x * .5f, center.y}, color, text);
}
inline void Shape(ImDrawList* draw, ImRect rect, ImU32 fill, ImU32 border, float thickness, float cut = 7.f) {
    ImVec2 points[8];
    Comic::Detail::ChamferPoints(rect, cut, points);
    draw->AddConvexPolyFilled(points, 8, lite_widgets::Fade(fill));
    if (thickness > 0) draw->AddPolyline(points, 8, lite_widgets::Fade(border), ImDrawFlags_Closed, thickness);
}
inline void Card(bool, bool login = false) {
    auto* window = ImGui::GetCurrentWindow();
    auto* draw = window->DrawList;
    const auto pos = window->Pos, size = window->Size;
    draw->PushClipRect(pos, pos + size, false);
    Shape(draw, {pos + ImVec2(3, 4), pos + size}, IM_COL32(0, 0, 0, 153), lite_colors::AccentInk, 0, 12);
    Shape(draw, {pos + ImVec2(1, 1), pos + size - ImVec2(4, 5)}, lite_colors::Section, lite_colors::AccentInk, 2.5f, 12);
    Shape(draw, {pos + ImVec2(6, 6), pos + size - ImVec2(9, 10)}, lite_colors::Bg, lite_colors::AccentInk, 2.5f, 8);
    const ImVec2 slash[]{pos + ImVec2(10, 11), pos + ImVec2(167, 11),
        pos + ImVec2(145, 18), pos + ImVec2(10, 23)};
    if (!login) draw->AddConvexPolyFilled(slash, 4, lite_widgets::Fade(lite_colors::Accent));
    const float width = ImMin(124.f, size.x * .31f);
    if (!login && size.x > 360.f)
        comic_assets::DrawEye(draw, {pos + ImVec2(size.x - width - 16, 23), pos + ImVec2(size.x - 16, 87)},
            lite_widgets::Fade(IM_COL32_WHITE));
    for (int row = 0; row < 3; ++row) for (int column = 0; column < 8; ++column)
        draw->AddCircleFilled(pos + ImVec2(size.x - 90.f + column * 9.f, size.y - 40.f + row * 9.f), 1.2f,
            lite_widgets::Fade((lite_colors::Accent & ~IM_COL32_A_MASK) | (65u << IM_COL32_A_SHIFT)), 6);
    draw->PopClipRect();
}
inline void Header(ImFont*, bool pending) {
    const auto pos = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
    auto* draw = ImGui::GetWindowDrawList();
    const ImRect band(pos+ImVec2(13,14),pos+ImVec2(size.x-16,79));
    const float width=band.GetWidth();
    if(width>24.f) {
        draw->PushClipRect(band.Min,band.Max,true);
        draw->AddRectFilled(band.Min,band.Max,lite_widgets::Fade(lite_colors::Accent));
        const float brandWidth=ImMin(235.f,width*.64f);
        const ImRect brand(band.Min,{band.Min.x+brandWidth,band.Max.y});
        const ImRect eye({brand.Max.x+5.f,band.Min.y},band.Max);
        if(eye.GetWidth()>20.f) {
            comic_assets::DrawEye(draw,eye,lite_widgets::Fade(IM_COL32_WHITE));
            lite_comic::Slash(draw,{eye.Min.x-10.f,eye.Max.y},{eye.Min.x+35.f,eye.Min.y},12.f,lite_colors::Ink);
        }
        lite_comic::HeaderHalftone(draw,brand,1.f,lite_colors::Ink,true);
        lite_comic::Slash(draw,{brand.Min.x+3.f,brand.Max.y-4.f},{brand.Max.x,brand.Min.y+3.f},9.f,lite_colors::Ink);
        const ImRect logo(brand.Min+ImVec2(5,4),{brand.Min.x+brandWidth*.60f,brand.Max.y-4});
        lite_comic::BrushBrand(draw,logo,1.f);
        const ImRect name({logo.Max.x+2.f,brand.Min.y+16.f},{brand.Max.x-5.f,brand.Max.y-16.f});
        if(name.GetWidth()>15.f) {
            Comic::Detail::HeaderSlanted(draw,name,lite_colors::Ink);
            ImRect label=name;label.Expand(ImVec2(-5,0));
            lite_comic::HeaderTitle(draw,label,"SHAISIM",19,lite_colors::Section);
        }
        draw->PopClipRect();
    }
    draw->AddText(ImGui::GetFont(),13,pos+ImVec2(24,91),lite_widgets::Fade(lite_colors::TextDim),
        pending ? "Checking your access" : "Sign in to continue");
}
inline bool Secondary(const char* label, ImVec2 size) {
    const auto lo = ImGui::GetCursorScreenPos();
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton(label, size));
    const bool held = ImGui::IsItemActive(), hovered = ImGui::IsItemHovered();
    const auto shift = held ? ImVec2(0, 1) : ImVec2(0, 0);
    auto* draw = ImGui::GetWindowDrawList();
    const ImRect plate(lo+shift,lo+size+shift);
    Comic::Detail::HeaderSlanted(draw,plate,held?lite_colors::AccentDark:hovered?lite_colors::Accent:lite_colors::Section);
    ImRect text=plate;text.Expand(ImVec2(-12,-2));
    lite_comic::HeaderTitle(draw,text,label,17,held||hovered?lite_colors::Section:lite_colors::Ink);
    return pressed;
}
inline bool Primary(const char* label, bool pending, bool, ImVec2 size) {
    const auto lo = ImGui::GetCursorScreenPos();
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton("Authenticate", size));
    const bool held = ImGui::IsItemActive();
    const auto shift = held ? ImVec2(0, 1) : ImVec2(0, 0);
    auto* draw = ImGui::GetWindowDrawList();
    const ImRect plate(lo+shift,lo+size+shift);
    Comic::Detail::HeaderSlanted(draw,plate,held?lite_colors::AccentDown:lite_colors::Accent);
    ImRect text=plate;text.Expand(ImVec2(-14,-3));
    lite_comic::OutlinedTitle(draw,text,pending?"Checking access...":label,22,lite_colors::Section,1.f);
    return pressed;
}
inline void Mark(ImVec2 center, const Frame& frame) {
    auto* draw = ImGui::GetWindowDrawList();
    const float reveal = frame.reducedMotion ? 1.f : Ease(static_cast<float>(frame.elapsed / minimumLoadingSeconds));
    const ImRect badge(center - ImVec2(37, 29), center + ImVec2(37, 29));
    Shape(draw, {badge.Min + ImVec2(3, 3), badge.Max + ImVec2(3, 3)}, IM_COL32(0, 0, 0, 153), 0, 0, 8);
    Shape(draw, badge, lite_colors::Accent, lite_colors::AccentInk, 3, 8);
    if (frame.finish > 0) {
        const float trace = Ease(ImClamp(frame.finish * 2.f, 0.f, 1.f));
        const ImVec2 a = center + ImVec2(-14, 0), b = center + ImVec2(-4, 10), c = center + ImVec2(16, -12);
        draw->AddLine(a, a + (b - a) * ImMin(trace * 2, 1.f), lite_widgets::Fade(lite_colors::Section), 4);
        if (trace > .5f) draw->AddLine(b, b + (c - b) * ((trace - .5f) * 2), lite_widgets::Fade(lite_colors::Section), 4);
    } else {
        const float offset = (1.f - reveal) * 24;
        const ImVec2 bolt[]{center + ImVec2(-8 + offset, -17), center + ImVec2(10 + offset, -17),
            center + ImVec2(-2 + offset, -1), center + ImVec2(11 + offset, -1),
            center + ImVec2(-9 + offset, 19), center + ImVec2(-3 + offset, 3), center + ImVec2(-15 + offset, 3)};
        draw->PushClipRect(badge.Min + ImVec2(3, 3), badge.Max - ImVec2(3, 3), true);
        for (int i = 1; i < 6; ++i) draw->AddTriangleFilled(bolt[0], bolt[i], bolt[i + 1], lite_widgets::Fade(lite_colors::Section));
        draw->PopClipRect();
    }
}
inline void Loading(ImFont* titleFont, float progress, const Frame& frame) {
    const auto pos = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
    const auto center = pos + size * .5f;
    Mark({center.x, center.y - 57.f}, frame);
    Centered(titleFont, 32, {center.x, center.y + 1.f}, "SHAI", lite_widgets::Fade(lite_colors::TextBright));
    Centered(nullptr, 13, {center.x, center.y + 43.f},
        frame.finish > 0 ? "You're all set" : "Preparing SHAISIM", lite_widgets::Fade(lite_colors::TextDim));
    auto* draw = ImGui::GetWindowDrawList();
    const float width = ImMin(168.f, size.x - 64.f);
    const ImVec2 lo(center.x - width * .5f, center.y + 94.f), hi = lo + ImVec2(width, 7.f);
    Shape(draw, {lo + ImVec2(2, 2), hi + ImVec2(2, 2)}, IM_COL32(0, 0, 0, 153), 0, 0, 2);
    Shape(draw, {lo, hi}, lite_colors::Card, lite_colors::AccentInk, 2, 2);
    if (frame.active && !frame.reducedMotion) progress = ImMin(progress, .9f * Ease(float(frame.elapsed / minimumLoadingSeconds)));
    const float amount = frame.finish > 0 ? progress + (1.f - progress) * Ease(frame.finish) : progress;
    if (amount > 0) Shape(draw, {lo, {lo.x + width * ImClamp(amount, 0.f, 1.f), hi.y}}, lite_colors::Accent, 0, 0, 2);
}
}

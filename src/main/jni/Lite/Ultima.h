#pragma once

#include "UltimaIcons.h"
#include "Colors.h"

namespace lite_ultima {

inline constexpr char kName[] = "SHAI";
inline constexpr char kEdition[] = "ULTIMA";
inline constexpr char kTitle[] = "SHAI / ULTIMA";

inline void Surface(ImDrawList *draw, ImRect rect, ImU32 fill, ImU32 border, float scale)
{
    if (rect.GetWidth() < 2.f * scale || rect.GetHeight() < 2.f * scale)
        return;
    rect.Expand(-.5f * scale);
    const float round = 7.f * scale;
    draw->AddRectFilled(rect.Min, rect.Max, ImGui::GetColorU32(fill), round);
    draw->AddRect(rect.Min, rect.Max, ImGui::GetColorU32(border), round, 0, scale);
}

inline void Frame(ImDrawList *draw, ImRect rect, ImU32 fill, float scale)
{
    Surface(draw, rect, fill, lite_colors::CardBorder, scale);
    if (rect.GetWidth() < 30.f * scale || rect.GetHeight() < 30.f * scale)
        return;
    const ImU32 trim = ImGui::GetColorU32(lite_colors::Divider);
    const ImVec2 top = rect.Min + ImVec2(8.f, 8.f) * scale;
    const ImVec2 bottom = rect.Max - ImVec2(8.f, 8.f) * scale;
    draw->AddLine(top, top + ImVec2(9.f, 0.f) * scale, trim, scale);
    draw->AddLine(top, top + ImVec2(0.f, 9.f) * scale, trim, scale);
    draw->AddLine(bottom, bottom - ImVec2(9.f, 0.f) * scale, trim, scale);
    draw->AddLine(bottom, bottom - ImVec2(0.f, 9.f) * scale, trim, scale);
}

inline void TextLine(ImDrawList *draw, ImRect rect, const char *text, float size, ImU32 color,
                     float alignment = .5f)
{
    if (!text || rect.GetWidth() <= 0.f || rect.GetHeight() <= 0.f)
        return;
    ImFont *font = ImGui::GetFont();
    const char *end = ImGui::FindRenderedTextEnd(text);
    const ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, text, end);
    const ImVec2 pos(rect.Min.x + ImMax(0.f, rect.GetWidth() - extent.x) * alignment,
                     rect.GetCenter().y - extent.y * .5f);
    const ImVec4 clip(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
    draw->AddText(font, size, pos, ImGui::GetColorU32(color), text, end, 0.f, &clip);
}

inline void Wordmark(ImDrawList *draw, ImRect rect, float size, float scale)
{
    if (rect.GetWidth() <= 1.f || rect.GetHeight() <= 1.f)
        return;
    ImFont *font = ImGui::GetFont();
    const ImVec2 name = font->CalcTextSizeA(size, FLT_MAX, 0.f, kName);
    const ImVec2 edition = font->CalcTextSizeA(size, FLT_MAX, 0.f, kEdition);
    const float markWidth = 33.f * scale;
    const float gap = 23.f * scale;
    const auto center = rect.GetCenter();
    const float width = markWidth + name.x + gap + edition.x;
    if (width > rect.GetWidth()) {
        const float fit = ImMax(0.f, rect.GetWidth() / width);
        size *= fit;
        scale *= fit;
    }
    const float x = rect.Min.x + 33.f * scale;
    const float nameWidth = font->CalcTextSizeA(size, FLT_MAX, 0.f, kName).x;
    const ImU32 ink = ImGui::GetColorU32(lite_colors::TextBright);
    const ImU32 accent = ImGui::GetColorU32(lite_colors::Accent);
    ultima_icons::DrawMark(draw, ImVec2(rect.Min.x + 11.f * scale, center.y), 1.12f * scale, ink, accent);
    draw->AddText(font, size, ImVec2(x, center.y - size * .5f), ink, kName);
    const float slashX = x + nameWidth + 5.f * scale;
    draw->AddLine(ImVec2(slashX, center.y + 6.f * scale),
                  ImVec2(slashX + 8.f * scale, center.y - 6.f * scale),
                  ImGui::GetColorU32(lite_colors::TextDim), 1.2f * scale);
    draw->AddText(font, size, ImVec2(x + nameWidth + 23.f * scale, center.y - size * .5f), accent, kEdition);
}

inline void PageTitle(ImDrawList *draw, ImVec2 pos, const char *label, float size, float opacity = 1.f)
{
    const int first = draw->VtxBuffer.Size;
    ImVec4 ink = ImGui::ColorConvertU32ToFloat4(lite_colors::TextBright);
    ink.w *= opacity;
    draw->AddText(ImGui::GetFont(), size, pos, ImGui::GetColorU32(ink), label);
    for (int i = first; i < draw->VtxBuffer.Size; ++i) {
        auto &vertex = draw->VtxBuffer[i];
        vertex.pos.x = pos.x + (vertex.pos.x - pos.x) * 1.12f + (pos.y + size * .55f - vertex.pos.y) * .33f;
    }
}

inline void HomeBanner(const char *plan, const char *expiry, float scale)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x, 115.f * scale);
    if (size.x < 64.f * scale)
        return;
    const ImVec2 end = pos + size;
    auto *draw = ImGui::GetWindowDrawList();
    Surface(draw, {pos, end}, lite_colors::Card, lite_colors::CardBorder, scale);
    const ImU32 ink = ImGui::GetColorU32(lite_colors::TextBright);
    const ImU32 accent = ImGui::GetColorU32(lite_colors::Accent);
    const ImU32 muted = ImGui::GetColorU32(lite_colors::TextDim);
    const float split = pos.x + size.x * .49f;
    const float inset = 14.f * scale;
    draw->AddLine(pos + ImVec2(2.f, 12.f) * scale, ImVec2(pos.x + 2.f * scale, end.y - 12.f * scale),
                  accent, 2.f * scale);
    draw->AddLine(ImVec2(split, pos.y + inset), ImVec2(split, end.y - inset),
                  ImGui::GetColorU32(lite_colors::CardBorder), scale);

    const ImVec2 left = pos + ImVec2(inset, 0.f);
    draw->PushClipRect(left + ImVec2(0.f, scale), ImVec2(split - inset, end.y - scale), true);
    const ImVec2 wordmarkAt = left + ImVec2(0.f, 14.f * scale);
    Wordmark(draw, {wordmarkAt, ImVec2(split - inset, wordmarkAt.y + 46.f * scale)}, 21.f * scale, .9f * scale);
    draw->AddText(ImGui::GetFont(), 13.f * scale, left + ImVec2(0.f, 68.f * scale), muted, "Session overview");
    draw->PopClipRect();

    const float x = split + inset;
    ImFont *font = ImGui::GetFont();
    const float right = end.x - inset;
    draw->PushClipRect(ImVec2(x, pos.y + 8.f * scale), ImVec2(right, end.y - 6.f * scale), true);
    ultima_icons::Draw(draw, ultima_icons::Icon::Lock, ImVec2(x + 6.f * scale, pos.y + 22.f * scale),
                       .67f * scale, accent);
    draw->AddText(font, 11.f * scale, ImVec2(x + 18.f * scale, pos.y + 16.f * scale), muted, "PLAN");
    draw->AddText(font, 18.f * scale, ImVec2(x, pos.y + 32.f * scale), ink, plan);
    draw->AddText(font, 11.f * scale, ImVec2(x, pos.y + 61.f * scale), muted, "EXPIRES");
    draw->AddText(font, 13.f * scale, ImVec2(x, pos.y + 78.f * scale), ink, expiry, nullptr, ImMax(1.f, right - x));
    draw->PopClipRect();
    ImGui::Dummy(size);
}

} // namespace lite_ultima

#pragma once

#include "StartupMotion.h"
#include "Widgets.h"

namespace lite_startup {

inline void Card()
{
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 end = pos + ImGui::GetWindowSize();
    auto *draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(pos, end, true);
    lite_ultima::Frame(draw, {pos, end}, lite_colors::Bg, 1.f);
    draw->PopClipRect();
}

inline void Header(bool pending)
{
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();
    auto *draw = ImGui::GetWindowDrawList();
    lite_ultima::Wordmark(draw, {pos + ImVec2(25.f, 15.f), pos + ImVec2(size.x - 25.f, 77.f)}, 26.f, 1.2f);
    draw->AddLine(pos + ImVec2(24.f, 78.f), pos + ImVec2(size.x - 24.f, 78.f),
                  lite_widgets::Fade(lite_colors::CardBorder));
    draw->AddText(ImGui::GetFont(), 13.f, pos + ImVec2(24.f, 91.f), lite_widgets::Fade(lite_colors::TextDim),
                  pending ? "Checking your access" : "Sign in to continue");
}

inline bool Button(const char *id, const char *label, ImVec2 size, bool primary)
{
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton(id, size));
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    auto *draw = ImGui::GetWindowDrawList();
    const ImU32 fill = primary || hovered ? Comic::GetTheme().accent_soft : lite_colors::Card;
    lite_ultima::Surface(draw, rect, held ? lite_colors::AccentDark : fill,
                         primary || hovered ? lite_colors::Accent : lite_colors::CardBorder, 1.f);
    lite_ultima::TextLine(draw, rect, label, primary ? 15.f : 13.f, lite_colors::TextBright);
    return pressed;
}

inline bool Secondary(const char *label, ImVec2 size)
{
    return Button(label, label, size, false);
}

inline bool Primary(const char *label, bool pending, ImVec2 size)
{
    return Button("Authenticate", pending ? "Checking access..." : label, size, true);
}

inline void Loading(float progress, const Frame& frame)
{
    const ImVec2 size = ImGui::GetWindowSize();
    const ImVec2 center = ImGui::GetWindowPos() + size * .5f;
    auto *draw = ImGui::GetWindowDrawList();

    const ImVec2 markCenter = center - ImVec2(0.f, 59.f);
    const ImRect badge(markCenter - ImVec2(29.f, 29.f), markCenter + ImVec2(29.f, 29.f));
    lite_ultima::Surface(draw, badge, Comic::GetTheme().accent_soft, lite_colors::CardBorder, 1.f);
    const float reveal = frame.reducedMotion ? 1.f : Ease(static_cast<float>(frame.elapsed / minimumLoadingSeconds));
    ultima_icons::DrawMark(draw, markCenter, 1.65f + reveal * .48f,
                           lite_widgets::Fade(lite_colors::TextBright), lite_widgets::Fade(lite_colors::Accent));
    lite_ultima::TextLine(draw, {center - ImVec2(size.x * .48f, 15.f), center + ImVec2(size.x * .48f, 26.f)},
                             lite_ultima::kTitle, 24.f, lite_colors::TextBright);
    lite_ultima::TextLine(draw, {center + ImVec2(-size.x * .48f, 30.f), center + ImVec2(size.x * .48f, 64.f)},
                             frame.finish > 0.f ? "You're all set" : "Preparing your session", 13.f, lite_colors::TextDim);

    const float width = ImMin(168.f, size.x - 64.f);
    if (width <= 0.f)
        return;
    const ImVec2 lo(center.x - width * .5f, center.y + 88.f);
    const ImVec2 hi = lo + ImVec2(width, 6.f);
    draw->AddRectFilled(lo, hi, lite_widgets::Fade(lite_colors::SliderTrack), 3.f);
    if (frame.active && !frame.reducedMotion)
        progress = ImMin(progress, .9f * Ease(static_cast<float>(frame.elapsed / minimumLoadingSeconds)));
    const float amount = frame.finish > 0.f ? progress + (1.f - progress) * Ease(frame.finish) : progress;
    if (amount > 0.f) {
        draw->AddRectFilled(lo, ImVec2(lo.x + width * ImClamp(amount, 0.f, 1.f), hi.y),
                            lite_widgets::Fade(lite_colors::Accent), 3.f);
    }
}

} // namespace lite_startup

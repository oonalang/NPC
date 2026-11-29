#pragma once
#include "../ImGui/imgui.h"

namespace comic_tokens {
inline constexpr ImU32 ink=IM_COL32(9,9,9,255);
inline constexpr ImU32 paper=IM_COL32(245,240,222,255);
inline constexpr ImU32 panel=IM_COL32(25,25,29,255);
inline constexpr ImU32 surface=IM_COL32(37,37,41,255);
inline constexpr ImU32 pink=IM_COL32(255,45,120,255);
inline constexpr ImU32 muted=IM_COL32(183,181,188,255);
inline constexpr ImU32 border=IM_COL32(119,119,128,255);
inline constexpr float outline=3.f, shadow=3.f, row=38.f, cut=16.f;
inline constexpr float gap=14.f, rail=82.f, header=70.f, caption=28.f;
inline constexpr float panelPadding=12.f, tab=40.f, tabBand=64.f;
inline constexpr float itemGap=5.f, scrollbar=8.f;
}

#pragma once
#include "imgui.h"

namespace velocity_style {
inline const ImVec4 accents[]{
    ImColor(173, 192, 255), ImColor(190, 164, 255), ImColor(122, 224, 181),
    ImColor(255, 171, 112), ImColor(210, 214, 224)
};
inline constexpr float railWidth = 42.f;
inline constexpr float headerHeight = 35.f;
inline constexpr float gap = 8.f;
inline constexpr float cardRounding = 10.f;
inline constexpr float tabRounding = 8.f;
inline constexpr float checkboxRounding = 4.f;
}

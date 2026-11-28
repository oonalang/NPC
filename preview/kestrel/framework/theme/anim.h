
// ================================================================================
// Shared via @imguisource_bot
// Follow ImGui Source: https://t.me/ImGui_Source_FIXNEY
// Follow shit src 🧨: https://t.me/il2cpp_src
// ================================================================================

#pragma once
#include "imgui.h"

#include <cmath>

namespace anim
{
    inline float now() { return (float)ImGui::GetTime(); }
    inline float clamp01(float t) { return t < 0.f ? 0.f : (t > 1.f ? 1.f : t); }

    // Smoothly moves a stored value toward `target`, frame-rate independent.
    // Only animate sizes, opacities and positions *relative to their container* with this -
    // an absolute screen position would trail behind when the menu is dragged.
    inline float follow(ImGuiID id, float target, float speed = 14.f)
    {
        float* value = ImGui::GetStateStorage()->GetFloatRef(id, target);
        *value += (target - *value) * (1.f - std::exp(-speed * ImGui::GetIO().DeltaTime));
        if (std::fabs(target - *value) < 0.0005f)
            *value = target;
        return *value;
    }

    inline float follow(const char* key, float target, float speed = 14.f)
    {
        return follow(ImGui::GetID(key), target, speed);
    }

    inline float ease_out_cubic(float t)
    {
        t = 1.f - clamp01(t);
        return 1.f - t * t * t;
    }
}

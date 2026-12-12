#pragma once

#include "../ImGui/imgui_internal.h"

namespace lite_ultima {

struct Transition {
    double started = -1.0;
    float from = 0.f;
    float to = 0.f;

    float Progress(double now, float duration) const
    {
        return started >= 0.0 && now >= started ? ImMin(1.f, float(now - started) / duration) : 1.f;
    }

    float Value(float progress) const
    {
        const float remaining = 1.f - progress;
        return ImLerp(from, to, 1.f - remaining * remaining * remaining);
    }
};

struct PageMotion {
    static constexpr float duration = .38f;
    int page = -1;
    Transition trace;

    void Select(int next, bool enabled, double now)
    {
        if (!enabled) {
            *this = {};
            return;
        }
        if (page == next)
            return;
        const float from = page < 0 ? float(next) : trace.Value(trace.Progress(now, duration));
        page = next;
        trace = {now, from, float(next)};
    }
};

struct SwitchMotion {
    static constexpr float duration = .18f;
    ImGuiID id = 0;
    Transition thumb;

    float Position(ImGuiID item, bool checked, bool changed, double now)
    {
        const float to = checked ? 1.f : 0.f;
        if (changed) {
            const float from = id == item ? thumb.Value(thumb.Progress(now, duration)) : 1.f - to;
            id = item;
            thumb = {now, from, to};
        }
        if (id == item) {
            const float progress = thumb.Progress(now, duration);
            if (thumb.to == to && progress < 1.f)
                return thumb.Value(progress);
            id = 0;
        }
        return to;
    }
};

} // namespace lite_ultima

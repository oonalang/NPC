#pragma once
#include <algorithm>
#include <cmath>

namespace lite_startup {
inline constexpr double introFadeSeconds = .16;
inline constexpr double authenticatePulseSeconds = 1.04;
inline constexpr double minimumLoadingSeconds = .90;
inline constexpr double finishSeconds = .44;
inline constexpr double revealSeconds = .18;
inline constexpr double orbitSeconds = 1.65;
inline constexpr double breatheSeconds = 2.4;

inline float Ease(float value) {
    value = std::clamp(value,0.f,1.f);
    return value*value*(3.f-2.f*value);
}
struct Frame {
    double elapsed = 0;
    float finish = 0, reveal = 1;
    bool showMenu = false, interactive = false, reducedMotion = false, active = false;
};
class Motion {
    double start_ = 0, finishAt_ = 0, menuAt_ = 0, previous_ = 0;
    bool started_ = false, finishing_ = false, menu_ = false;
public:
    Frame Update(double now, bool authorized, bool prepared, bool reduced = false) {
        Frame frame;
        frame.active=authorized;
        frame.reducedMotion=true;
        frame.showMenu=frame.interactive=authorized && prepared;
        frame.finish=frame.showMenu?1.f:0.f;
        return frame;
    }
};
}


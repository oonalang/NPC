#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

#include "Hacks/Feature/EnemyPrediction.h"

namespace {
bool Near(float a, float b, float tolerance = 0.001f) {
    return std::fabs(a - b) <= tolerance;
}
}

int main() {
    using namespace enemy_prediction;

    assert(ClampLeadSeconds(std::numeric_limits<float>::quiet_NaN()) == kDefaultLeadSeconds);
    assert(ClampLeadSeconds(0.0f) == kMinLeadSeconds);
    assert(ClampLeadSeconds(10.0f) == kMaxLeadSeconds);
    assert(ClampLeadSeconds(0.3f) == 0.3f);

    Tracker tracker;
    Vector3 velocity;
    assert(UpdateTracker(tracker, {0, 0, 0}, true, {5, 0, 0}, 1000, velocity));
    assert(Near(velocity.x, 5.0f));

    // A new raw velocity blends into the estimate.
    assert(UpdateTracker(tracker, {0.08f, 0, 0}, true, {10, 0, 0}, 1016, velocity));
    assert(Near(velocity.x, 7.0f));

    // Stationary enemies settle to zero and stop drawing the ghost.
    for (int i = 0; i < 20; ++i)
        UpdateTracker(tracker, {0.1f, 0, 0}, true, {0, 0, 0}, 1032 + i * 16, velocity);
    assert(!UpdateTracker(tracker, {0.1f, 0, 0}, true, {0, 0, 0}, 1400, velocity));

    // Position history is the fallback when the velocity read fails.
    Tracker history;
    assert(!UpdateTracker(history, {1, 0, 0}, false, {0, 0, 0}, 1000, velocity));
    assert(UpdateTracker(history, {1.5f, 0, 0}, false, {0, 0, 0}, 1100, velocity));
    assert(Near(velocity.x, 5.0f));

    // A teleport or respawn jump rejects history velocity.
    Tracker jump;
    assert(!UpdateTracker(jump, {0, 0, 0}, false, {0, 0, 0}, 1000, velocity));
    assert(!UpdateTracker(jump, {100, 0, 0}, false, {0, 0, 0}, 1050, velocity));

    // Raw velocity above the pawn speed limit is rejected.
    Tracker fast;
    assert(!UpdateTracker(fast, {0, 0, 0}, true, {80, 0, 0}, 1000, velocity));
    assert(UpdateTracker(fast, {0.5f, 0, 0}, false, {0, 0, 0}, 1100, velocity));
    assert(Near(velocity.x, 5.0f));

    Vector3 delta;
    assert(PredictDelta({5, 0, 0}, 0.25f, delta));
    assert(Near(delta.x, 1.25f) && Near(delta.y, 0.0f) && Near(delta.z, 0.0f));
    assert(PredictDelta({25, 0, 0}, 5.0f, delta));
    assert(Near(Length(delta), kMaxLeadDistance));
    assert(!PredictDelta({std::numeric_limits<float>::infinity(), 0, 0}, 0.25f, delta));

    Vector3 predicted;
    assert(PredictPosition({10, 2, -3}, {6, 0, -8}, 0.25f, predicted));
    assert(Near(predicted.x, 11.5f) && Near(predicted.y, 2.0f) && Near(predicted.z, -5.0f));
    assert(!PredictPosition({std::numeric_limits<float>::quiet_NaN(), 0, 0}, {1, 0, 0}, 0.25f, predicted));

    std::puts("Enemy prediction: velocity read, smoothing, history fallback, teleport reset, lead clamp and finite guards passed");
    return 0;
}

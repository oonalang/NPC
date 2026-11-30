#include "../src/main/jni/Lite/FrameMetrics.h"
#include <cassert>
#include <cmath>
#include <limits>

int main() {
    lite_metrics::Window<100> window;
    assert(window.Read().count == 0);
    window.Push(0.0);
    window.Push(-1.0);
    window.Push(std::numeric_limits<double>::quiet_NaN());
    window.Push(std::numeric_limits<double>::infinity());
    assert(window.Read().count == 0);
    for (int i = 1; i <= 100; ++i) window.Push(i);
    const auto first = window.Read();
    assert(first.count == 100 && first.mean == 50.5);
    assert(first.p95 == 95.0 && first.p99 == 99.0);
    window.Push(101.0);
    const auto wrapped = window.Read();
    assert(wrapped.count == 100 && wrapped.mean == 51.5);
    assert(wrapped.p95 == 96.0 && wrapped.p99 == 100.0);
    lite_metrics::Window<1> single;
    single.Push(12.5);
    assert(single.Read().p99 == 12.5);
    single.Push(8.5);
    const auto latest = single.Read();
    assert(latest.count == 1 && latest.mean == 8.5 && latest.p95 == 8.5);
}

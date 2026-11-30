#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace lite_metrics {
struct Summary {
    std::size_t count = 0;
    double mean = 0.0, p95 = 0.0, p99 = 0.0;
};

template<std::size_t Capacity = 240>
class Window {
    static_assert(Capacity > 0, "A sample window must not be empty");
    std::array<double, Capacity> samples_{};
    std::size_t count_ = 0, next_ = 0;
public:
    void Push(double ms) noexcept {
        if (!std::isfinite(ms) || ms <= 0.0) return;
        samples_[next_] = ms;
        next_ = (next_ + 1) % Capacity;
        if (count_ < Capacity) ++count_;
    }
    Summary Read() const noexcept {
        if (!count_) return {};
        auto sorted = samples_;
        std::sort(sorted.begin(), sorted.begin() + count_);
        double sum = 0.0;
        for (std::size_t i = 0; i < count_; ++i) sum += sorted[i];
        const auto nearestRank = [&](unsigned percentile) {
            const std::size_t rank = (count_ * percentile + 99) / 100;
            return sorted[rank - 1];
        };
        return {count_, sum / count_, nearestRank(95), nearestRank(99)};
    }
};
}

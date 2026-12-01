#pragma once

#include "BuildManifest.h"

#include <cstdint>
#include <vector>

namespace gamedev {

class GameBuild;

class PerformanceBudget {
public:
    struct Violation {
        BuildMetric metric;
        double measured;
        double limit;
    };

    struct Bottleneck {
        Violation violation;
        double relativeExcess;
    };

    PerformanceBudget(PlatformTarget target, double minFps, int maxLoadMs,
                      std::uint64_t maxMemoryBytes, int maxDrawCalls);

    const PlatformTarget& target() const noexcept;
    double minFps() const noexcept;
    int maxLoadMs() const noexcept;
    std::uint64_t maxMemoryBytes() const noexcept;
    int maxDrawCalls() const noexcept;

    std::vector<Violation> evaluatePerformance(const GameBuild& build, const BuildManifest::Metrics& metrics) const;
    std::vector<Bottleneck> rankBottlenecks(const GameBuild& build, const BuildManifest::Metrics& metrics) const;

private:
    PlatformTarget target_;
    double minFps_;
    int maxLoadMs_;
    std::uint64_t maxMemoryBytes_;
    int maxDrawCalls_;
};

} // namespace gamedev

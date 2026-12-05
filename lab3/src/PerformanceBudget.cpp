#include "PerformanceBudget.h"

#include "GameBuild.h"
#include "exceptions.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

namespace gamedev {
namespace {

double measurement(const BuildManifest::Metrics& metrics, BuildMetric key)
{
    const auto found = metrics.find(key);
    if (found == metrics.end() || !std::isfinite(found->second) || found->second < 0.0) {
        throw InvalidTestEvidenceError("The build is missing a valid measured performance metric");
    }
    return found->second;
}

} // namespace

PerformanceBudget::PerformanceBudget(
    PlatformTarget target, double minFps, int maxLoadMs, std::uint64_t maxMemoryBytes, int maxDrawCalls)
    : target_(std::move(target)),
      minFps_(minFps),
      maxLoadMs_(maxLoadMs),
      maxMemoryBytes_(maxMemoryBytes),
      maxDrawCalls_(maxDrawCalls)
{
    if (!std::isfinite(minFps_) || minFps_ < 0.0 || maxLoadMs_ < 0 || maxDrawCalls_ < 0) {
        throw InvalidTestEvidenceError("Performance limits must be finite and nonnegative");
    }
}

const PlatformTarget& PerformanceBudget::target() const noexcept { return target_; }

double PerformanceBudget::minFps() const noexcept { return minFps_; }

int PerformanceBudget::maxLoadMs() const noexcept { return maxLoadMs_; }

std::uint64_t PerformanceBudget::maxMemoryBytes() const noexcept { return maxMemoryBytes_; }

int PerformanceBudget::maxDrawCalls() const noexcept { return maxDrawCalls_; }

std::vector<PerformanceBudget::Violation> PerformanceBudget::evaluatePerformance(
    const GameBuild& build, const BuildManifest::Metrics& metrics) const
{
    if (build.manifest().profile().target() != target_) {
        throw InvalidTestEvidenceError("The performance budget targets a different platform than the build");
    }
    const std::array thresholds{
        std::pair{BuildMetric::FramesPerSecond, minFps_}, std::pair{BuildMetric::LoadTimeMs, static_cast<double>(maxLoadMs_)},
        std::pair{BuildMetric::MemoryBytes, static_cast<double>(maxMemoryBytes_)},
        std::pair{BuildMetric::DrawCalls, static_cast<double>(maxDrawCalls_)}};
    std::vector<Violation> result;
    for (const auto& [metric, limit] : thresholds) {
        const auto actual = measurement(metrics, metric);
        const bool exceedsLimit = metric == BuildMetric::FramesPerSecond ? actual < limit : actual > limit;
        if (exceedsLimit) {
            result.push_back({metric, actual, limit});
        }
    }
    return result;
}

std::vector<PerformanceBudget::Bottleneck> PerformanceBudget::rankBottlenecks(
    const GameBuild& build, const BuildManifest::Metrics& metrics) const
{
    std::vector<Bottleneck> result;
    for (const auto& violation : evaluatePerformance(build, metrics)) {
        const auto excess = std::abs(violation.measured - violation.limit);
        const auto share = violation.limit == 0.0 ? std::numeric_limits<double>::infinity() : excess / violation.limit;
        result.push_back({violation, share});
    }
    std::ranges::sort(result, [](const Bottleneck& left, const Bottleneck& right) {
        if (left.relativeExcess != right.relativeExcess) {
            return left.relativeExcess > right.relativeExcess;
        }
        return left.violation.metric < right.violation.metric;
    });
    return result;
}

} // namespace gamedev

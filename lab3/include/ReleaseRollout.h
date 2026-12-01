#pragma once

#include <memory>
#include <optional>

namespace gamedev {

class ReleaseCandidate;

enum class RolloutStatus { Active, Paused, Completed, Cancelled };

class ReleaseRollout {
public:
    ReleaseRollout(std::shared_ptr<const ReleaseCandidate> candidate, int initialPercent,
                   int stepPercent, double maxErrorRate, int minSampleSize);

    const std::shared_ptr<const ReleaseCandidate>& candidate() const noexcept;
    int exposurePercent() const noexcept;
    int sampleSize() const noexcept;
    std::optional<double> lastErrorRate() const noexcept;
    RolloutStatus status() const noexcept;

    RolloutStatus advanceRollout(int errorCount, int observationCount);
    bool pauseOnRegression(int errorCount, int observationCount);

private:
    friend class ReleaseChannel;

    void cancel() noexcept;

    std::shared_ptr<const ReleaseCandidate> candidate_;
    int exposurePercent_;
    int stepPercent_;
    double maxErrorRate_;
    int sampleSize_{};
    std::optional<double> lastErrorRate_;
    int minSampleSize_;
    RolloutStatus status_{RolloutStatus::Active};
};

} // namespace gamedev

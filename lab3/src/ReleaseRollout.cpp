#include "ReleaseRollout.h"

#include "ReleaseCandidate.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace gamedev {
namespace {

constexpr int fullExposure = 100;

} // namespace

ReleaseRollout::ReleaseRollout(
    std::shared_ptr<const ReleaseCandidate> candidate, int initialPercent, int stepPercent, double maxErrorRate, int minSampleSize)
    : candidate_(std::move(candidate)),
      exposurePercent_(initialPercent),
      stepPercent_(stepPercent),
      maxErrorRate_(maxErrorRate),
      minSampleSize_(minSampleSize)
{
    if (!candidate_ || !candidate_->passedReleaseGates()) {
        throw ReleaseBlockedError("A rollout requires an approved release candidate");
    }
    if (exposurePercent_ <= 0 || exposurePercent_ > fullExposure || stepPercent_ <= 0 || stepPercent_ > fullExposure ||
        !std::isfinite(maxErrorRate_) || maxErrorRate_ < 0.0 || maxErrorRate_ > 1.0 || minSampleSize_ <= 0) {
        throw RolloutSampleError("The rollout configuration contains invalid steps or observation limits");
    }
    if (exposurePercent_ == fullExposure) {
        status_ = RolloutStatus::Completed;
    }
}

const std::shared_ptr<const ReleaseCandidate>& ReleaseRollout::candidate() const noexcept { return candidate_; }

int ReleaseRollout::exposurePercent() const noexcept { return exposurePercent_; }

int ReleaseRollout::sampleSize() const noexcept { return sampleSize_; }

std::optional<double> ReleaseRollout::lastErrorRate() const noexcept { return lastErrorRate_; }

RolloutStatus ReleaseRollout::status() const noexcept { return status_; }

RolloutStatus ReleaseRollout::advanceRollout(int errorCount, int observationCount)
{
    if (!pauseOnRegression(errorCount, observationCount)) {
        exposurePercent_ = std::min(fullExposure, exposurePercent_ + stepPercent_);
        if (exposurePercent_ == fullExposure) {
            status_ = RolloutStatus::Completed;
        }
    }
    return status_;
}

bool ReleaseRollout::pauseOnRegression(int errorCount, int observationCount)
{
    if (status_ != RolloutStatus::Active) {
        throw ReleaseBlockedError("Only an active rollout can record an observation sample");
    }
    if (observationCount < minSampleSize_ || errorCount < 0 || errorCount > observationCount) {
        throw RolloutSampleError("A valid observation sample requires enough observations and a valid error count");
    }
    const auto rate = static_cast<double>(errorCount) / static_cast<double>(observationCount);
    sampleSize_ = observationCount;
    lastErrorRate_ = rate;
    if (rate > maxErrorRate_) {
        status_ = RolloutStatus::Paused;
    }
    return status_ == RolloutStatus::Paused;
}

void ReleaseRollout::cancel() noexcept
{
    exposurePercent_ = 0;
    status_ = RolloutStatus::Cancelled;
}

} // namespace gamedev
